using ClassicMacIde.Core.Designer;
using ClassicMacIde.Core.Profiles;


namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>
/// The windowed editions of the games and of the two desktop applications on the machines with a native desktop: GEM on
/// the Atari ST and STE, the Wimp on the Archimedes and Risc PC. A windowed template is the normal template with the
/// suffix <see cref="Suffix"/>: the game code, assets and editors are the same, only the backend differs. The C side is
/// <c>Platforms/Source/Desk</c>: <c>desk.h</c> with one implementation per desktop.
/// </summary>
public static class DesktopEditions
{
    public const string Suffix = "+win";

    internal static SourceDesktop? Find(string? platformId) =>
        SourceRetroPlatform.Find(platformId)?.Desktop ?? (AcornComputers.Includes(platformId) ? AcornComputers.Desktop : null);

    public static bool Supports(string platformId) => Find(platformId) is not null;

    public static bool IsWindowed(string templateId) => templateId.EndsWith(Suffix, StringComparison.Ordinal);

    /// <summary>The template a windowed edition is made from (the id itself for other templates).</summary>
    public static string BaseTemplate(string templateId) => IsWindowed(templateId) ? templateId[..^Suffix.Length] : templateId;

    /// <summary>The windowed entries that go with the templates a piece of hardware offers.</summary>
    internal static IEnumerable<RetroProjectTemplate> Variants(
        string platformId, string hardwareId, IReadOnlyList<RetroProjectTemplate> offered, RetroSoftwareType softwareType)
    {
        if (Find(platformId) is not { } target) return [];
        var desktop = target.Name;
        if (softwareType == RetroSoftwareType.Desktop)
        {
            return offered.Where(t => t.Id == WordProcessorTemplate.TemplateId || SpreadsheetApp.IsSpreadsheet(t.Id))
                .Select(t => new RetroProjectTemplate(t.Id + Suffix,
                    t.DisplayName + $" ({desktop} desktop)",
                    (t.Id == WordProcessorTemplate.TemplateId
                        ? "A word processor as a desktop application: a window with menus, a scroll bar, mouse selection, styles, find and replace"
                        : "A spreadsheet as a desktop application: a window with menus, a formula bar, mouse selection and a bar chart") +
                    target.ApplicationSuffix,
                    RetroSoftwareType.Desktop))
                .ToArray();
        }

        if (softwareType != RetroSoftwareType.Game) return [];
        var games = offered.Where(t => PortableGameTemplate.IsGame(t.Id)).ToList();
        var mono = target.IsMono?.Invoke(hardwareId) == true;
        if (mono && target.WindowProfile is { } colour)
        {
            games.AddRange(PortableGameTemplate.GraphicsTemplatesFor(platformId, colour(hardwareId))
                .Where(t => PortableGameTemplate.BaseId(t.Id) != PortableGameTemplate.MarsId && games.All(g => g.Id != t.Id)));
        }

        return games
            // Mars Conquest has native 640 x 400 art on the monochrome monitor, which fills the whole screen.
            .Where(t => !(mono && PortableGameTemplate.BaseId(t.Id) == PortableGameTemplate.MarsId))
            .Select(t => new RetroProjectTemplate(t.Id + Suffix,
                PortableGameTemplate.IsGraphics(t.Id)
                    ? t.DisplayName.Replace(" (graphics)", $" (graphics, {desktop} window)")
                    : t.DisplayName + $" ({desktop} window)",
                t.Description + $" This edition plays in a {desktop} window with a menu and shares the desktop.",
                RetroSoftwareType.Game))
            .ToArray();
    }

    /// <summary>Creates the windowed project of a platform: the normal project with its backend exchanged.</summary>
    internal static TemplateOutput Create(SourceRetroPlatform platform, string templateId, string projectName, TargetProfile profile)
    {
        var baseId = BaseTemplate(templateId);
        if (baseId == WordProcessorTemplate.TemplateId || SpreadsheetApp.IsSpreadsheet(baseId))
        {
            var framed = !profile.IsFullScreen; // a full-screen profile's form has no title bar or boxes
            var form = new MacFormProperties
            {
                Width = profile.ScreenWidth,
                Height = profile.ScreenHeight,
                ShowTitleBar = framed,
                Resizable = framed,
                HasCloseBox = framed,
                HasZoomBox = framed,
                Movable = framed,
            };
            var project = new StudioProject(projectName, profile.Id, projectName, [], "MainForm", null, form, null, platform.Id);
            return new TemplateOutput(project, Application(platform.Id, baseId));
        }

        var colour = Find(platform.Id)?.WindowProfile?.Invoke(profile.Id) ?? profile.Id;
        var source = platform.TargetProfiles.First(item => item.Id == colour);
        var output = platform.CreateProject(baseId, projectName, source);
        var files = new Dictionary<string, string>(output.SourceFiles);
        ExchangeBackend(platform.Id, files);
        var windowed = output.Project;
        if (colour != profile.Id)
        {
            windowed = new StudioProject(projectName, profile.Id, windowed.FormTitle, [], "MainForm", null, windowed.FormProperties, null, platform.Id);
        }

        return new TemplateOutput(windowed, files);
    }

    private static void ExchangeBackend(string platformId, Dictionary<string, string> files)
    {
        var suffix = Find(platformId)!.BackendSuffix;
        var old = files.Keys.Single(name => name is "retro_gfx_atarist.c" or "retro_game_atarist.c" or "retro_gfx_riscos.c" or "retro_game_riscos.c");
        var backend = old.Replace(suffix, "_desk.c", StringComparison.Ordinal);
        // The switches the generator put on top of the full-screen backend (Mars Conquest, silent editions) stay.
        var switches = string.Concat(files[old].Split('\n')
            .TakeWhile(line => !line.StartsWith("#include", StringComparison.Ordinal))
            .Where(line => line.StartsWith("#define RETRO_", StringComparison.Ordinal))
            .Select(line => line.TrimEnd('\r') + "\n"));
        files.Remove(old);
        files.Remove("retro_gfx_dirty.h");
        files.Remove("retro_gfx_fps.h");
        files.Remove("st_system.h");
        files[backend] = switches + Read(backend);
        AddLibrary(platformId, files);
    }

    private static Dictionary<string, string> Application(string platformId, string templateId)
    {
        Dictionary<string, string> files;
        if (templateId == WordProcessorTemplate.TemplateId)
        {
            files = new Dictionary<string, string>
            {
                ["main.c"] = Read("wp_desk.c"),
                ["wp_core.c"] = ReadApplication("wp_core.c"),
                ["wp_core.h"] = ReadApplication("wp_core.h"),
                ["wp_config.h"] = "/* The document's size in bytes; each also has a style byte. */\r\n#define WP_CAPACITY " +
                    Find(platformId)!.WordProcessorCapacity.ToString(System.Globalization.CultureInfo.InvariantCulture) + "\r\n",
                ["welcome.wps"] = WordProcessorTemplate.SampleDocument,
            };
        }
        else
        {
            files = new Dictionary<string, string>
            {
                ["main.c"] = Read("ss_desk.c"),
                ["sheet.c"] = ReadApplication("sheet.c"),
                ["sheet.h"] = ReadApplication("sheet.h"),
            };
        }

        AddLibrary(platformId, files);
        return files;
    }

    /// <summary>
    /// The sources of a desktop application without a desktop library: <c>main.c</c>, the portable core and <c>desk.h</c>.
    /// The DOS desktop supplies its own implementation of <c>desk.h</c>.
    /// </summary>
    internal static Dictionary<string, string> ApplicationSources(string templateId, int capacity)
    {
        Dictionary<string, string> files = templateId == WordProcessorTemplate.TemplateId
            ? new()
            {
                ["main.c"] = Read("wp_desk.c"),
                ["wp_core.c"] = ReadApplication("wp_core.c"),
                ["wp_core.h"] = ReadApplication("wp_core.h"),
                ["wp_config.h"] = "/* The document's size in bytes; each also has a style byte. */\r\n#define WP_CAPACITY " +
                    capacity.ToString(System.Globalization.CultureInfo.InvariantCulture) + "\r\n",
            }
            : new()
            {
                ["main.c"] = Read("ss_desk.c"),
                ["sheet.c"] = ReadApplication("sheet.c"),
                ["sheet.h"] = ReadApplication("sheet.h"),
            };
        files["desk.h"] = Read("desk.h");
        return files;
    }

    /// <summary>desk.h, the implementation for the platform's desktop and what that needs.</summary>
    internal static void AddLibrary(string platformId, Dictionary<string, string> files)
    {
        files["desk.h"] = Read("desk.h");
        (Find(platformId) ?? AcornComputers.Desktop).AddLibrary(files);
    }

    internal static string Read(string name) => Embedded("ClassicMacIde.Desk." + name);

    private static string ReadApplication(string name) => Embedded("ClassicMacIde.Apps." + name);

    private static string Embedded(string resource)
    {
        using var stream = typeof(DesktopEditions).Assembly.GetManifestResourceStream(resource)
            ?? throw new InvalidOperationException($"The embedded source '{resource}' is missing.");
        using var reader = new StreamReader(stream);
        return reader.ReadToEnd();
    }
}
