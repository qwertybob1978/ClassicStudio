using System.Reflection;

namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>
/// The C++ editions of the games (platforms/cpp). An edition is the ordinary project of the C game with <c>main.c</c>
/// taken out and the C++ sources put in: the data headers made from the assets, the platform backends and the C
/// libraries of the game stay as they are, so the editors work on it as on the C project.
/// </summary>
public static class CppEditions
{
    /// <summary>Put in front of the template id of the game, for example <c>cpp-pong-duel+gfx</c>.</summary>
    public const string Prefix = "cpp-";

    private const string ResourcePrefix = "CppGames/";

    /// <summary>
    /// An application with a C++ edition: its folder in platforms/cpp/apps, the C sources that folder replaces (the
    /// engine and the terminal stay C) and the platforms whose C program is the character-cell one that was copied.
    /// </summary>
    private sealed record App(string Folder, string[] Replaced, string[] Platforms);

    private static readonly Dictionary<string, App> AppEditions = new(StringComparer.Ordinal)
    {
        [SpreadsheetApp.TemplateId] = new("spreadsheet", ["main.c", "ss_text.c"], ["atari-st", AcornComputers.ArchimedesId]),
        [WordProcessorTemplate.TemplateId] = new("wordprocessor", ["main.c"], ["atari-st"]),
    };

    private const string AppResourcePrefix = "CppApps/";

    /// <summary>The folders of platforms/cpp/link: the main.cpp of each two-machine edition.</summary>
    private const string LinkResourcePrefix = "CppLink/";

    private static readonly string[] Linked = [PortableGameTemplate.PongDuelId, PortableGameTemplate.KilnId, PortableGameTemplate.FlipId, PortableGameTemplate.MarsId];

    private static readonly string[] Grid = ["expedition", "expedition-grid"];

    /// <summary>Base template id to the folders of platforms/cpp/games that hold its C++ sources.</summary>
    private static readonly Dictionary<string, string[]> Games = new(StringComparer.Ordinal)
    {
        [PortableGameTemplate.PuzzleId] = ["switchboard"],
        ["cellar-chase"] = ["cellar-chase"],
        ["depot-shift"] = ["depot-shift"],
        ["lucky-reels"] = ["lucky-reels"],
        ["flip-fields"] = ["flip-fields"],
        ["twentyone-table"] = ["twentyone-table"],
        ["harbor-management"] = ["harbor-management"],
        ["watershed-strategy"] = ["watershed-strategy"],
        ["touchline-football"] = ["touchline-football"],
        ["ember-ledges"] = ["ember-ledges"],
        ["starfall-guard"] = ["starfall-guard"],
        ["canyon-strike"] = ["canyon-strike"],
        ["torchlight-crypt"] = ["torchlight-crypt"],
        ["comet-courier"] = ["comet-courier"],
        ["orbit-pinball"] = ["orbit-pinball"],
        ["sunset-circuit"] = ["sunset-circuit"],
        ["vector-arena"] = ["vector-arena"],
        ["pong-duel"] = ["pong-duel"],
        ["crypt-delve"] = ["crypt-delve"],
        ["bellroot-caravan"] = ["bellroot-caravan", .. Grid],
        ["floodplain-signals"] = ["floodplain-signals", .. Grid],
        ["glass-archive"] = ["glass-archive", .. Grid],
        ["kiln-circuit"] = ["kiln-circuit", "expedition"],
        ["hcm"] = ["hcm"],
        ["thistle-raid"] = ["thistle-raid", "flight"],
        ["lantern-reach"] = ["lantern-reach", "flight"],
        ["metro-planner"] = ["metro-planner"],
        [PortableGameTemplate.MarsId] = ["mars-conquest"],
        [RidgefallProject.TemplateId] = ["ridgefall"],
    };

    /// <summary>The base ids of the games with a C++ edition.</summary>
    public static IReadOnlyCollection<string> GameIds => Games.Keys;

    /// <summary>The platforms with a C++ compiler.</summary>
    public static bool Supports(string platformId) =>
        SourceRetroPlatform.Find(platformId)?.SupportsCpp == true || platformId is "dos-x86" or "atari-st" or "mac" or AcornComputers.ArchimedesId or AcornComputers.RiscPcId;

    /// <summary>
    /// The game behind a template id: without the graphics suffix and the one of a windowed (GEM or Wimp) edition. The
    /// windowed, Workbench and high-resolution editions differ from the plain one in their backend and art only, so the
    /// same C++ program serves them.
    /// </summary>
    private static string GameId(string templateId) =>
        PortableGameTemplate.BaseId(DesktopEditions.BaseTemplate(LinkEditions.BaseTemplate(templateId)));

    private static bool Exists(string templateId) =>
        AppEditions.ContainsKey(templateId) ||
        Games.ContainsKey(GameId(templateId)) && (!LinkEditions.Handles(templateId) || Linked.Contains(GameId(templateId)));

    public static bool Handles(string templateId) =>
        templateId.StartsWith(Prefix, StringComparison.Ordinal) &&
        Exists(templateId[Prefix.Length..]);

    /// <summary>The template an edition is made from; any other template id is returned as it is.</summary>
    public static string BaseTemplate(string templateId) => Handles(templateId) ? templateId[Prefix.Length..] : templateId;

    /// <summary>The C++ editions of the games (and the character-cell applications) in <paramref name="offered"/>, for a platform and hardware profile.</summary>
    public static IEnumerable<RetroProjectTemplate> Variants(string platformId, string hardwareId, IEnumerable<RetroProjectTemplate> offered) =>
        !Supports(platformId)
            ? []
            : offered.Where(template => Exists(template.Id) &&
                    (!AppEditions.TryGetValue(template.Id, out var app) || app.Platforms.Contains(platformId)))
                .Select(template => new RetroProjectTemplate(
                    Prefix + template.Id,
                    Name(template.DisplayName),
                    (AppEditions.ContainsKey(template.Id) ? "The same program" : "The same game") +
                    " written in C++98 with classes (no exceptions, RTTI or standard library). " + template.Description,
                    template.SoftwareType));

    /// <summary>The C template's name with the language in front of what it says in brackets.</summary>
    private static string Name(string cName)
    {
        var at = cName.IndexOf(" (", StringComparison.Ordinal);
        return at < 0 ? cName + ", C++" : cName[..at] + ", C++" + cName[at..];
    }

    /// <summary>Turns the files of the C game into the files of its C++ edition.</summary>
    public static Dictionary<string, string> Apply(IReadOnlyDictionary<string, string> gameFiles, string templateId, string platformId)
    {
        var files = gameFiles.ToDictionary(file => file.Key, file => file.Value);
        if (!files.Remove("main.c"))
        {
            throw new InvalidOperationException($"'{templateId}' has no main.c to replace with C++ sources.");
        }

        if (AppEditions.TryGetValue(BaseTemplate(templateId), out var app))
        {
            return ApplyApp(files, app, platformId);
        }

        files.Remove(RidgefallProject.EngineFile); // Ridgefall's rules are a header of their own
        // A two-machine edition keeps the C link library; its wrapper and the C game it wraps go.
        var linked = LinkEditions.Handles(BaseTemplate(templateId));
        files.Remove(LinkEditions.GameFile);
        files.Remove("mars_link.h");
        var acorn = AcornComputers.Includes(platformId);
        var folders = Games[GameId(BaseTemplate(templateId))];
        var assembly = typeof(CppEditions).Assembly;
        foreach (var resource in assembly.GetManifestResourceNames())
        {
            if (!resource.StartsWith(ResourcePrefix, StringComparison.Ordinal)) continue;
            var parts = resource[ResourcePrefix.Length..].Split('/', '\\');
            var (folder, name) = (parts[0], parts[^1]);
            // The start-up glue and the pure virtual handler are for the RISC OS compiler only.
            if (folders.Contains(folder)) files[name] = Read(assembly, resource);
            else if (folder == "common" && acorn && !name.EndsWith(".hpp", StringComparison.Ordinal)) files[name] = Read(assembly, resource);
        }

        if (linked)
        {
            files["main.cpp"] = Read(assembly, assembly.GetManifestResourceNames().Single(resource =>
                resource.StartsWith(LinkResourcePrefix + GameId(BaseTemplate(templateId)), StringComparison.Ordinal)));
        }

        // Of the shared headers only those the game includes: cms_mesh.hpp, say, needs a library most games lack.
        var headers = assembly.GetManifestResourceNames()
            .Where(resource => resource.StartsWith(ResourcePrefix + "common/", StringComparison.Ordinal) && resource.EndsWith(".hpp", StringComparison.Ordinal))
            .ToDictionary(resource => resource[(ResourcePrefix.Length + "common/".Length)..], resource => resource);
        for (var added = true; added;)
        {
            added = false;
            foreach (var (name, resource) in headers)
            {
                var include = $"#include \"{name}\"";
                if (files.ContainsKey(name) || !files.Values.Any(content => content.Contains(include, StringComparison.Ordinal))) continue;
                files[name] = Read(assembly, resource);
                added = true;
            }
        }

        return files;
    }

    private static Dictionary<string, string> ApplyApp(Dictionary<string, string> files, App app, string platformId)
    {
        foreach (var replaced in app.Replaced)
        {
            files.Remove(replaced);
        }

        var acorn = AcornComputers.Includes(platformId);
        var prefix = AppResourcePrefix + app.Folder + "/";
        var assembly = typeof(CppEditions).Assembly;
        foreach (var resource in assembly.GetManifestResourceNames())
        {
            // The names keep the folder separator of the machine that built the assembly.
            var path = resource.Replace('\\', '/');
            if (path.StartsWith(prefix, StringComparison.Ordinal))
            {
                files[path[prefix.Length..]] = Read(assembly, resource);
            }
            else if (acorn && resource.StartsWith(ResourcePrefix + "common/", StringComparison.Ordinal) && !resource.EndsWith(".hpp", StringComparison.Ordinal))
            {
                files[resource[(ResourcePrefix.Length + "common/".Length)..]] = Read(assembly, resource);
            }
        }

        return files;
    }

    private static string Read(Assembly assembly, string resource)
    {
        using var reader = new StreamReader(assembly.GetManifestResourceStream(resource)!);
        return reader.ReadToEnd();
    }
}
