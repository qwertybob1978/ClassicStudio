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
        platformId is "dos-x86" or "amiga" or "atari-st" or "mac" or AcornComputers.ArchimedesId or AcornComputers.RiscPcId;

    /// <summary>The Workbench and 640-wide editions have their own C sources; there is no C++ copy of those.</summary>
    private static bool Fits(string hardwareId) =>
        !AmigaWorkbench.IsWorkbench(hardwareId) && !HiResEditions.IsHiRes(hardwareId) &&
        !HiResEditions.IsHiResRiscOs(hardwareId) && hardwareId != HiResEditions.DosCompaq;

    public static bool Handles(string templateId) =>
        templateId.StartsWith(Prefix, StringComparison.Ordinal) &&
        Games.ContainsKey(PortableGameTemplate.BaseId(templateId[Prefix.Length..]));

    /// <summary>The template an edition is made from; any other template id is returned as it is.</summary>
    public static string BaseTemplate(string templateId) => Handles(templateId) ? templateId[Prefix.Length..] : templateId;

    /// <summary>The C++ editions of the games in <paramref name="offered"/>, for a platform and hardware profile.</summary>
    public static IEnumerable<RetroProjectTemplate> Variants(string platformId, string hardwareId, IEnumerable<RetroProjectTemplate> offered) =>
        !Supports(platformId) || !Fits(hardwareId)
            ? []
            : offered.Where(template => Games.ContainsKey(PortableGameTemplate.BaseId(template.Id)))
                .Select(template => new RetroProjectTemplate(
                    Prefix + template.Id,
                    template.DisplayName.Replace(" (graphics)", "", StringComparison.Ordinal) + ", C++" +
                    (PortableGameTemplate.IsGraphics(template.Id) ? " (graphics)" : ""),
                    "The same game written in C++98 with classes (no exceptions, RTTI or standard library). " + template.Description,
                    template.SoftwareType));

    /// <summary>Turns the files of the C game into the files of its C++ edition.</summary>
    public static Dictionary<string, string> Apply(IReadOnlyDictionary<string, string> gameFiles, string templateId, string platformId)
    {
        var files = gameFiles.ToDictionary(file => file.Key, file => file.Value);
        if (!files.Remove("main.c"))
        {
            throw new InvalidOperationException($"'{templateId}' has no main.c to replace with C++ sources.");
        }

        files.Remove(RidgefallProject.EngineFile); // Ridgefall's rules are a header of their own
        var acorn = AcornComputers.Includes(platformId);
        var folders = Games[PortableGameTemplate.BaseId(BaseTemplate(templateId))];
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

    private static string Read(Assembly assembly, string resource)
    {
        using var reader = new StreamReader(assembly.GetManifestResourceStream(resource)!);
        return reader.ReadToEnd();
    }
}
