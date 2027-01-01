using System.Text;
using ClassicMacIde.Core.Designer;
using ClassicMacIde.Core.Platforms.Source;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Platforms.Dos;

/// <summary>
/// MS-DOS Panels, the DOS window system: a window manager on FreeRTOS and LVGL (<c>platforms/dos/desktop</c>) in which every program is a
/// task in its own window. A project holds <c>src/apps.cfg</c>, the list of its programs; games are compiled from their
/// ordinary sources with a window backend. See docs/dos-multitasking.md.
/// </summary>
public sealed class DosDesktopRetroPlatform : IDesignerPlatform, IDosCompilerChoices
{
    public const string PlatformId = "dos-desktop";
    public const string HerculesProfileId = "dos-desktop-8088-hercules";
    public const string CgaProfileId = "dos-desktop-8088-cga-640";
    /// <summary>The same 16-bit desktop on a VGA card: 640 x 480 in 16 colours.</summary>
    public const string Vga8088ProfileId = "dos-desktop-8088-vga";
    /// <summary>The 32-bit protected mode build for a 386 with VGA or SVGA (DOS/32A).</summary>
    public const string ProtectedProfileId = "dos-desktop-386-vga";
    /// <summary>The 16-bit desktop on a Compaq Portable III or 386: its 640 x 400 plasma panel, run in 86Box.</summary>
    public const string CompaqProfileId = "dos-desktop-compaq";
    public const string DesktopTemplateId = "desktop";
    public const string SuiteTemplateId = "desktop-suite";
    public const string LvglTemplateId = "desktop-lvgl";
    public const string GamesTemplateId = "desktop-games";
    public const string MusicTemplateId = "desktop-music";
    /// <summary>The C++ programs of PanelsPP (platforms/panelspp/examples), as sources of the project.</summary>
    public const string CppTemplateId = "desktop-cpp";
    public const string AppsFile = "apps.cfg";

    public string Id => PlatformId;
    public bool UsesSourceBuildPlan => true;
    SourceModuleBuild IDesignerPlatform.ModuleBuild => DosDesktopModule.Build;
    DiskSupport IRetroPlatform.ModuleDisk => DosDesktopModule.Disk;
    // The DOS desktop is plain C: no form, no flow chart. Its games are edited in their own DOS projects.
    PlatformEditorSet IRetroPlatform.ModuleEditors => new(Sprites: false, Tiles: false, Flow: false);
    string IRetroPlatform.BasicUnsupportedReason =>
        "RetroBASIC programs are not yet programs of the DOS desktop; build them for MS-DOS.";
    bool IRetroPlatform.HasWideInt => true;
    // DOSBox-X or PCem, as for the other DOS programs.
    string IRetroPlatform.SharedRunnerPlatformId => DosRetroPlatform.PlatformId;

    public PlatformSoundProfile? SoundProfile { get; } = new(PlatformId,
        ["pcspeaker", "opl2", "opl3", "sbpcm", "gus", "midi", "saa1099", "sn76496", "ay8910", "sid6581", "lptdac"], "", false)
    {
        // The songs its Tracker and Tune Deck play.
        ExportFormats = ["PcSpeaker", "AdLib", "OplStream", "GameSound"],
    };

    // The 386 build is a target profile of its own, not a processor choice.
    public bool OffersProcessor(TargetProfile? profile) => profile is { Architecture: MacArchitecture.Intel8088 };

    public bool OffersCoprocessor => false;

    public string DisplayName => "MS-DOS Panels (FreeRTOS multitasking)";

    public string Description =>
        "A multitasking desktop for 8088/V20 PCs: windows, a menu bar, a Start menu, a Task Manager and a Control Panel, " +
        "with every program a FreeRTOS task. Built with Open Watcom, run in DOSBox-X or PCem.";

    public string? KernelLayer => "FreeRTOS";

    public string SourceFolderName => "src";

    public IReadOnlyList<string> SupportedEditors { get; } = [];

    public IReadOnlyList<TargetProfile> TargetProfiles => Profiles;

    public static IReadOnlyList<TargetProfile> Profiles { get; } = Array.AsReadOnly(new[]
    {
        new TargetProfile(HerculesProfileId, "DOS Panels: 8088/V20, Hercules 720 x 348", MacArchitecture.Intel8088, 720, 348,
            DisplayColorMode.Monochrome, 1, TargetVerificationState.Candidate, graphicsBackendId: "hercules", isFullScreen: true)
        { PlatformId = PlatformId },
        new TargetProfile(CgaProfileId, "DOS Panels: 8088/V20, CGA 640 x 200", MacArchitecture.Intel8088, 640, 200,
            DisplayColorMode.Monochrome, 1, TargetVerificationState.Candidate, graphicsBackendId: "cga", isFullScreen: true)
        { PlatformId = PlatformId },
        new TargetProfile(ProtectedProfileId, "DOS Panels: 386 protected mode, VGA 640 x 480", MacArchitecture.Intel80386, 640, 480,
            DisplayColorMode.Color, 4, TargetVerificationState.Candidate, graphicsBackendId: "vga", isFullScreen: true)
        { PlatformId = PlatformId },
        // Last, so that the positions of the other profiles stay as they were.
        new TargetProfile(Vga8088ProfileId, "DOS Panels: 8088/V20/286, VGA 640 x 480", MacArchitecture.Intel8088, 640, 480,
            DisplayColorMode.Color, 4, TargetVerificationState.Candidate, graphicsBackendId: "vga", isFullScreen: true)
        { PlatformId = PlatformId },
        new TargetProfile(CompaqProfileId, "DOS Panels: Compaq Portable III / 386, amber plasma 640 x 400", MacArchitecture.Intel80386, 640, 400,
            DisplayColorMode.Monochrome, 1, TargetVerificationState.Candidate, graphicsBackendId: "compaq", isFullScreen: true)
        { PlatformId = PlatformId },
    });

    public IReadOnlyList<RetroPlatformVersion> Versions { get; } =
    [
        new RetroPlatformVersion("dos-desktop-8088", "MS-DOS Panels on 8088/V20 (640 KB)",
        [
            Hardware(Profiles[0], "Hercules 720x348, 1-bit hercules"),
            Hardware(Profiles[1], "CGA 640x200, 1-bit cga"),
            new RetroHardwareSpec(Profiles[2].Id, Profiles[2].DisplayName, "Intel 80386 or later", 4096, "VGA or SVGA, 16 or 256 colours",
                new GraphicsProfile(640, 480, 4, PaletteModel.Fixed, HardwareSprites: false), CanBuildAndRun: true),
            new RetroHardwareSpec(Profiles[3].Id, Profiles[3].DisplayName, "Intel 8088, NEC V20 or 80286", 640, "VGA 640x480, 16 colours",
                new GraphicsProfile(640, 480, 4, PaletteModel.Fixed, HardwareSprites: false), CanBuildAndRun: true),
            new RetroHardwareSpec(Profiles[4].Id, Profiles[4].DisplayName, "Intel 80286 or 80386", 640, "Compaq plasma 640x400, 1-bit",
                new GraphicsProfile(640, 400, 1, PaletteModel.Fixed, HardwareSprites: false), CanBuildAndRun: true,
                Notes: "Runs in 86Box as a Compaq Portable 386 (your own ROMs and DOS boot disk)."),
        ]),
    ];

    private static RetroHardwareSpec Hardware(TargetProfile profile, string screen) =>
        new(profile.Id, profile.DisplayName, "Intel 8088 or NEC V20", 640, screen,
            new GraphicsProfile(profile.ScreenWidth, profile.ScreenHeight, 1, PaletteModel.Fixed, HardwareSprites: false),
            CanBuildAndRun: true);

    public IReadOnlyList<RetroSoftwareType> GetSoftwareTypes(RetroHardwareSpec hardware) => [RetroSoftwareType.Desktop];

    public IReadOnlyList<RetroProjectTemplate> GetTemplates(
        RetroPlatformVersion version, RetroHardwareSpec hardware, RetroSoftwareType softwareType) =>
        softwareType != RetroSoftwareType.Desktop
            ? []
            :
            [
                new RetroProjectTemplate(DesktopTemplateId, "Multitasking desktop",
                    "The desktop with its own programs: Task Manager, Control Panel, Clock and Calculator. Add games to apps.cfg.",
                    RetroSoftwareType.Desktop),
                new RetroProjectTemplate(SuiteTemplateId, "Multitasking desktop with games and applications",
                    "The desktop plus Depot Shift, Cellar Chase, Twenty-One, Switchboard, a word processor and a spreadsheet, each " +
                    "in its own window and task.",
                    RetroSoftwareType.Desktop),
                new RetroProjectTemplate(LvglTemplateId, "Multitasking desktop with LVGL applications",
                    "The desktop plus the five LVGL examples (calculator, stopwatch, colour mixer, task list, temperature " +
                    "converter): forms with LVGL widgets, each in its own window and task.",
                    RetroSoftwareType.Desktop),
                new RetroProjectTemplate(GamesTemplateId, "Multitasking desktop with graphical games",
                    "The desktop plus graphical games, each in its own window and task. On an 8088 six run and eighteen more " +
                    "are in the project, switched on in apps.cfg; a 386 protected mode project runs all of them and HCM.",
                    RetroSoftwareType.Desktop),
                new RetroProjectTemplate(MusicTemplateId, "Multitasking desktop with Tracker and Tune Deck",
                    "The desktop plus a graphical Tracker and the Tune Deck music player on the sound card of the Control Panel, " +
                    "with the bundled songs as editable sound documents.",
                    RetroSoftwareType.Desktop),
                new RetroProjectTemplate(CppTemplateId, "Multitasking desktop with C++ applications",
                    "Calculator, clock, task manager, stopwatch and more, written in C++ on the PanelsPP classes, as " +
                    "editable sources. File manager, Control Panel, Tracker and Tune Deck are in the project, switched " +
                    "on in apps.cfg.",
                    RetroSoftwareType.Desktop),
            ];

    public DesignerWidgetRegistry CreateWidgetRegistry() => new([]);

    public DesignerNonVisualComponentRegistry CreateComponentRegistry() => new([]);

    /// <summary>The graphical games of the games template: each draws its own pictures in a window.</summary>
    private static readonly SuiteGame[] WindowGames =
    [
        new("depot", "Depot Shift", "gfx", Source.PortableGameTemplate.DepotId + Source.PortableGameTemplate.GraphicsSuffix),
        new("cellar", "Cellar Chase", "gfx", Source.PortableGameTemplate.MazeId),
        new("twentyone", "Twenty-One", "gfx", Source.PortableGameTemplate.TwentyOneId + Source.PortableGameTemplate.GraphicsSuffix),
        new("flipfields", "Flip Fields", "gfx", Source.PortableGameTemplate.FlipId + Source.PortableGameTemplate.GraphicsSuffix),
        new("reels", "Lucky Reels", "gfx", Source.PortableGameTemplate.ReelsId + Source.PortableGameTemplate.GraphicsSuffix),
        new("starfall", "Starfall Guard", "gfx", Source.PortableGameTemplate.ArcadeId),
        new("pinball", "Orbit Pinball", "gfx", Source.PortableGameTemplate.PinballId),
        new("ledges", "Ember Ledges", "gfx", Source.PortableGameTemplate.LedgeId),
        new("comet", "Comet Courier", "gfx", Source.PortableGameTemplate.CometId),
        new("canyon", "Canyon Strike", "gfx", Source.PortableGameTemplate.CanyonId),
        new("crypt", "Torchlight Crypt", "gfx", Source.PortableGameTemplate.CryptId),
        new("race", "Sunset Circuit", "gfx", Source.PortableGameTemplate.RaceId),
        new("harbor", "Harbor", "gfx", Source.PortableGameTemplate.HarborId + Source.PortableGameTemplate.GraphicsSuffix),
        new("watershed", "Watershed", "gfx", Source.PortableGameTemplate.WatershedId + Source.PortableGameTemplate.GraphicsSuffix),
        new("metro", "Metro Planner", "gfx", Source.PortableGameTemplate.MetroId + Source.PortableGameTemplate.GraphicsSuffix),
        new("touchline", "Touchline", "gfx", Source.PortableGameTemplate.TouchlineId + Source.PortableGameTemplate.GraphicsSuffix),
        new("arena", "Vector Arena", "gfx", Source.PortableGameTemplate.VectorArenaId + Source.PortableGameTemplate.GraphicsSuffix),
        new("delve", "Crypt Delve", "gfx", Source.PortableGameTemplate.CryptDelveId + Source.PortableGameTemplate.GraphicsSuffix),
        new("pong", "Pong Duel", "gfx", Source.PortableGameTemplate.PongDuelId + Source.PortableGameTemplate.GraphicsSuffix),
        new("bellroot", "Bellroot Caravan", "gfx", Source.PortableGameTemplate.BellrootId + Source.PortableGameTemplate.GraphicsSuffix),
        new("floodplain", "Floodplain Signals", "gfx", Source.PortableGameTemplate.FloodplainId + Source.PortableGameTemplate.GraphicsSuffix),
        new("kiln", "Kiln Circuit", "gfx", Source.PortableGameTemplate.KilnId + Source.PortableGameTemplate.GraphicsSuffix),
        new("glass", "Glass Archive", "gfx", Source.PortableGameTemplate.GlassId + Source.PortableGameTemplate.GraphicsSuffix),
        new("hcm", "HCM", "gfx", Source.PortableGameTemplate.HcmId + Source.PortableGameTemplate.GraphicsSuffix),
        new("mars", "Mars Conquest", "gfx", Source.PortableGameTemplate.MarsId + Source.PortableGameTemplate.GraphicsSuffix),
    ];

    /// <summary>
    /// The games of <see cref="WindowGames"/> that a new 8088 project runs; DOS memory does not hold all of them. A 386
    /// protected mode project runs every one, and is the only kind with HCM: its code does not fit one 64 KB segment.
    /// </summary>
    private static readonly string[] ActiveWindowGames = ["depot", "cellar", "twentyone", "flipfields", "reels", "starfall"];

    /// <summary>A program of the desktop suite that comes from an ordinary DOS game template.</summary>
    private sealed record SuiteGame(string Id, string Title, string Kind, string TemplateId);

    private static readonly SuiteGame[] SuiteGames =
    [
        new("depot", "Depot Shift", "gfx", Source.PortableGameTemplate.DepotId + Source.PortableGameTemplate.GraphicsSuffix),
        new("cellar", "Cellar Chase", "gfx", Source.PortableGameTemplate.MazeId),
        new("twentyone", "Twenty-One", "gfx", Source.PortableGameTemplate.TwentyOneId + Source.PortableGameTemplate.GraphicsSuffix),
        new("switch", "Switchboard", "text", Source.PortableGameTemplate.PuzzleId),
    ];

    /// <summary>The desktop applications of the suite: the desk.h editions, on this desktop's implementation.</summary>
    private static readonly (string Id, string Title, string TemplateId)[] SuiteApplications =
    [
        ("words", "Word Processor", Source.WordProcessorTemplate.TemplateId),
    ];

    public TemplateOutput CreateProject(string templateId, string projectName, TargetProfile profile)
    {
        ArgumentException.ThrowIfNullOrWhiteSpace(projectName);
        ArgumentNullException.ThrowIfNull(profile);
        if (profile.PlatformId != PlatformId)
        {
            throw new ArgumentException($"Profile '{profile.Id}' is not a DOS Panels profile.", nameof(profile));
        }

        if (templateId is not (DesktopTemplateId or SuiteTemplateId or LvglTemplateId or GamesTemplateId or MusicTemplateId or CppTemplateId))
        {
            throw new ArgumentException($"Unknown template '{templateId}'.", nameof(templateId));
        }

        var files = new Dictionary<string, string>();
        if (templateId == CppTemplateId)
        {
            return CreateCppProject(projectName, profile);
        }

        var apps = new StringBuilder()
            .AppendLine("# The programs of this desktop: id|title|kind|folder|stack words|flags (1: started with the desktop).")
            .AppendLine("# kind: builtin (part of the desktop), gfx or text (a game folder), desk (a desk.h application folder).")
            .AppendLine("# A gfx or text folder may be the src folder of a DOS game project of its own: edit the game there.")
            .AppendLine("# An lvgl folder may be the src folder of a DOS LVGL form project: edit the form in that project.")
            .AppendLine("taskman|Task Manager|builtin||1536|0")
            .AppendLine("control|Control Panel|builtin||1536|0")
            .AppendLine("clock|Clock|builtin||1024|0")
            .AppendLine("calc|Calculator|builtin||1024|0")
            .AppendLine("files|File Manager|builtin||2048|0")
            .AppendLine("retrolink|RetroLink|builtin||2048|0");
        if (templateId == SuiteTemplateId)
        {
            foreach (var game in SuiteGames)
            {
                foreach (var (name, content) in GameFiles(game.TemplateId))
                {
                    files[$"apps/{game.Id}/{name}"] = content;
                }

                apps.AppendLine($"{game.Id}|{game.Title}|{game.Kind}|apps/{game.Id}|2048|0");
            }

            foreach (var (id, title, applicationId) in SuiteApplications)
            {
                foreach (var (name, content) in Source.DesktopEditions.ApplicationSources(applicationId, 12000))
                {
                    files[$"apps/{id}/{name}"] = content;
                }

                apps.AppendLine($"{id}|{title}|desk|apps/{id}|3072|0");
            }

            // The spreadsheet is the desktop's own graphical one; the project holds its engine.
            var engine = Source.DesktopEditions.ApplicationSources(Source.SpreadsheetApp.TemplateId, 0);
            files["apps/sheet/sheet.c"] = engine["sheet.c"];
            files["apps/sheet/sheet.h"] = engine["sheet.h"];
            apps.AppendLine("sheet|Spreadsheet|grid|apps/sheet|3072|0");
        }

        if (templateId == GamesTemplateId)
        {
            var all = profile.Id == ProtectedProfileId;
            var games = WindowGames.Where(game => all || game.Id != "hcm").ToList();
            foreach (var game in games)
            {
                foreach (var (name, content) in GameFiles(game.TemplateId))
                {
                    files[$"apps/{game.Id}/{name}"] = content;
                }

                var active = all || ActiveWindowGames.Contains(game.Id);
                if (!active && game.Id == games.First(g => !ActiveWindowGames.Contains(g.Id)).Id)
                {
                    apps.AppendLine("# More games: DOS memory holds about six at once, so remove the # of one and add it to another.");
                }

                var comment = active ? "" : "#";
                apps.AppendLine($"{comment}{game.Id}|{game.Title}|{game.Kind}|apps/{game.Id}|2048|0");
            }
        }

        if (templateId == LvglTemplateId)
        {
            foreach (var exampleId in Source.LvglExamples.Ids)
            {
                var id = "lv_" + exampleId["lvgl-".Length..];
                if (id.Length > 11) id = id[..11];
                foreach (var (name2, content) in GameFiles(exampleId))
                {
                    files[$"apps/{id}/{name2}"] = content;
                }

                var title = Source.LvglExamples.Templates().First(item => item.Id == exampleId).DisplayName.Replace("LVGL example: ", "LVGL ");
                apps.AppendLine($"{id}|{title}|lvgl|apps/{id}|2048|0");
            }
        }

        if (templateId == MusicTemplateId)
        {
            foreach (var (name, content) in Sound.DosPanelsMusic.SourceFiles())
            {
                files[name] = content;
            }

            apps.AppendLine("tracker|Tracker|builtin||1536|0");
            apps.AppendLine("deck|Tune Deck|builtin||1536|0");
        }

        files[AppsFile] = apps.ToString();
        var project = new StudioProject(projectName, profile.Id, projectName, [], "MainForm", null,
            new MacFormProperties { ShowTitleBar = false }, null, PlatformId);
        return new TemplateOutput(project, files);
    }

    /// <summary>
    /// The C++ applications: folder under panelspp/examples, id, title and whether a new project runs it. DOS memory does
    /// not hold them all; a 386 protected mode project runs every one.
    /// </summary>
    private static readonly (string Folder, string Id, string Title, string Icon, bool Active)[] CppPrograms =
    [
        ("stopwatch", "stopwatch", "Stopwatch", "clock", true),
        ("temperature", "temperature", "Temperature", "app", true),
        ("calculator", "calc", "Calculator", "calculator", true),
        ("clock", "clock", "Clock", "clock", true),
        ("tasks", "tasks", "Task list", "app", true),
        ("mixer", "mixer", "Colour mixer", "app", true),
        ("taskman", "taskman", "Task Manager", "taskman", true),
        ("files", "files", "File Manager", "files", false),
        ("control", "control", "Control Panel", "control", false),
        ("tracker", "tracker", "Tracker", "tracker", false),
        ("deck", "deck", "Tune Deck", "deck", false),
    ];

    private const string CppExamplePrefix = "PanelsPPExamples/";

    private TemplateOutput CreateCppProject(string projectName, TargetProfile profile)
    {
        var assembly = typeof(DosDesktopRetroPlatform).Assembly;
        var resources = assembly.GetManifestResourceNames()
            .Where(name => name.StartsWith(CppExamplePrefix, StringComparison.Ordinal)).ToList();
        var files = new Dictionary<string, string>();
        var apps = new StringBuilder()
            .AppendLine("# The programs of this desktop: id|title|kind|folder|stack words|flags|icon.")
            .AppendLine("# A cpp folder holds main.cpp, which names a window class in PP_PROGRAM (see platforms/panelspp).");
        var commented = false;
        foreach (var program in CppPrograms)
        {
            var active = program.Active || profile.Id == ProtectedProfileId;
            foreach (var resource in resources)
            {
                var path = resource[CppExamplePrefix.Length..].Replace('\\', '/');
                if (!path.StartsWith(program.Folder + "/", StringComparison.Ordinal))
                {
                    continue;
                }

                using var reader = new StreamReader(assembly.GetManifestResourceStream(resource)!);
                files["apps/" + path] = reader.ReadToEnd();
            }

            if (!active && !commented)
            {
                apps.AppendLine("# More programs: DOS memory does not hold all of them, so remove one # and add another.");
                commented = true;
            }

            apps.AppendLine($"{(active ? "" : "#")}{program.Id}|{program.Title}|cpp|apps/{program.Folder}|||{program.Icon}");
        }

        files[AppsFile] = apps.ToString();
        var project = new StudioProject(projectName, profile.Id, projectName, [], "MainForm", null,
            new MacFormProperties { ShowTitleBar = false }, null, PlatformId);
        return new TemplateOutput(project, files);
    }

    /// <summary>
    /// The source folder of a DOS game project made from the template, with its generated headers: the same code, art and
    /// data as the full-screen game.
    /// </summary>
    private static IReadOnlyDictionary<string, string> GameFiles(string templateId)
    {
        var dos = new DosRetroPlatform();
        var hercules = dos.TargetProfiles.First(profile => profile.Id == "dos-8088-hercules");
        var scratch = Directory.CreateTempSubdirectory("cms-desktop-").FullName;
        try
        {
            GameWorkspace.CreateProject(dos, templateId, hercules, Path.Combine(scratch, "game.cmideproj"));
            return Directory.GetFiles(Path.Combine(scratch, GameWorkspace.SourceFolder))
                .ToDictionary(path => Path.GetFileName(path), File.ReadAllText);
        }
        finally
        {
            Directory.Delete(scratch, recursive: true);
        }
    }

    /// <summary>
    /// The desktop's sources are the runtime's and the programs' are in the project; only the song files of a project with
    /// the Tracker and Tune Deck are made from its sound documents.
    /// </summary>
    public IReadOnlyList<string> WriteGeneratedSources(StudioProject project, string projectDirectory)
    {
        ArgumentNullException.ThrowIfNull(project);
        return Sound.DosPanelsMusic.Refresh(projectDirectory, SourceFolderName);
    }
}
