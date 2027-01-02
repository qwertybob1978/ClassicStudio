using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Profiles;
using ClassicMacIde.Core.Sound;

using ClassicMacIde.Core.Generation;

namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>
/// The Acorn platforms: the Archimedes (ARM2 and ARM3, RISC OS 3, 26-bit APCS) and the Risc PC and A7000 (RISC OS 5,
/// 32-bit APCS). One runtime (<c>Platforms/Source/RiscOs</c>) serves both: a small C library on RISC OS SWIs, a
/// full-screen 256-colour canvas for the games and a Wimp toolkit with a console window for desktop applications.
/// </summary>
public static class AcornComputers
{
    public const string ArchimedesId = PlatformFamily.ArchimedesId;
    public const string RiscPcId = PlatformFamily.RiscPcId;

    public const string A3000 = "arc-a3000";
    public const string A440 = "arc-a440";
    /// <summary>The Archimedes profile whose games draw native art in mode 28 on a VGA monitor.</summary>
    public const string A440Vga = "arc-a440-vga";

    public const string RiscPc610 = "riscpc-610";
    public const string RiscPcStrongArm = "riscpc-sa";
    public const string A7000 = "a7000";

    public const string HelloWindowTemplateId = "hello-window";
    public const string TextTemplateId = "text-screen";

    /// <summary>True for the platforms of this module.</summary>
    public static bool Includes(string? platformId) => platformId is ArchimedesId or RiscPcId;

    /// <summary>True when the platform's programs use the 26-bit procedure call standard.</summary>
    public static bool Is26Bit(string platformId) => platformId == ArchimedesId;

    internal static SourceDesktop Desktop { get; } = new("Wimp", " and an icon on the icon bar.", "_riscos.c", "cs_gui_riscos.c", 30000,
        static _ => (320, 256), AddDesktopLibrary, static files => AddRuntime(files, wimp: false))
    {
        ExtraDriver = "cs_gui_arm.c",
        WeakHandlers = false,
        SupportsLvgl = static profile => profile != A3000,
        AddWindowLvgl = static files => AddRuntime(files, wimp: true),
    };

    private static void AddDesktopLibrary(Dictionary<string, string> files)
    {
        files["desk_wimp.c"] = DesktopEditions.Read("desk_wimp.c");
        AddRuntime(files, wimp: true);
    }

    private static void AddRuntime(Dictionary<string, string> files, bool wimp)
    {
        foreach (var (name, content) in RuntimeFiles(screen: true, wimp: wimp))
        {
            files[name] = content;
        }
    }

    public static SourceRetroPlatform CreateArchimedes() => Create(
        ArchimedesId, "Acorn Archimedes",
        "RISC OS 3 applications and games for the ARM2 and ARM3 machines (26-bit ARM). Built with the GCCSDK APCS-26 compiler " +
        "in WSL; runs in ArcEm with a ROM you install (the free ArcLibre ROM or your own RISC OS 3).",
        new RetroPlatformVersion("riscos-3", "RISC OS 3", [
            Hardware(A3000, "Archimedes A3000 (ARM2 8 MHz, 1 MB)", "ARM2 8 MHz", 1024,
                "VIDC1a, 256 colours from a 4096-colour palette, 8 sound channels"),
            Hardware(A440, "Archimedes A440/1 (ARM3 25 MHz, 4 MB)", "ARM3 25 MHz", 4096,
                "VIDC1a, 256 colours from a 4096-colour palette, 8 sound channels"),
            new(A440Vga, "Archimedes A440/1 with VGA monitor (640 x 480)", "ARM3 25 MHz", 4096,
                "VIDC1a, mode 28: 640 x 480, 256 colours (needs a VGA or multisync monitor)",
                new GraphicsProfile(640, 480, 8, PaletteModel.Fixed), CanBuildAndRun: true,
                Notes: "Games with native 16 x 16 art on a 640 x 480 screen."),
        ]),
        MacArchitecture.Arm26);

    public static SourceRetroPlatform CreateRiscPc() => Create(
        RiscPcId, "Acorn Risc PC and A7000",
        "RISC OS 5 applications and games for the Risc PC (ARM610, StrongARM) and A7000 (32-bit ARM). Built with the same " +
        "compiler with the 32-bit calling standard; runs in RPCEmu with a RISC OS 5 ROM you install.",
        new RetroPlatformVersion("riscos-5", "RISC OS 5", [
            Hardware(RiscPc610, "Risc PC 600 (ARM610 33 MHz)", "ARM610 33 MHz", 8192, "VIDC20, up to 24-bit colour"),
            Hardware(RiscPcStrongArm, "Risc PC StrongARM (233 MHz)", "StrongARM SA-110 233 MHz", 32768, "VIDC20, up to 24-bit colour"),
            Hardware(A7000, "Acorn A7000 (ARM7500 32 MHz)", "ARM7500 32 MHz", 8192, "VIDC20 core, up to 24-bit colour"),
            new(RiscPcHires, "Risc PC, high resolution (640 x 480)", "StrongARM SA-110 233 MHz", 32768, "VIDC20, mode 28: 640 x 480, 256 colours",
                new GraphicsProfile(640, 480, 8, PaletteModel.Fixed), CanBuildAndRun: true,
                Notes: "Games with native 16 x 16 art on a 640 x 480 screen."),
        ]),
        MacArchitecture.Arm32);

    /// <summary>The Risc PC profile whose games draw native art on the 640 x 480 screen (mode 28).</summary>
    public const string RiscPcHires = "riscpc-hires";

    private static RetroHardwareSpec Hardware(string id, string name, string cpu, int ram, string video) =>
        new(id, name, cpu, ram, video, new GraphicsProfile(320, 256, 8, PaletteModel.Fixed), CanBuildAndRun: true,
            Notes: "Games use a 320 x 256 screen in 256 colours; desktop applications are Wimp tasks.");

    private static Module Create(
        string id, string name, string description, RetroPlatformVersion version, MacArchitecture architecture)
    {
        var meta = new DescribedRetroPlatform(id, name, description, [version], [
            new(HelloWindowTemplateId, "Hello, Wimp", "A RISC OS desktop application: icon bar icon, menu and a window.", RetroSoftwareType.Desktop),
            new(TextTemplateId, "Text screen program", "A full-screen character program in C.", RetroSoftwareType.Desktop),
            new("portable-puzzle", "Switchboard puzzle", "A turn-based grid puzzle.", RetroSoftwareType.Game),
            PortableGameTemplate.Harbor,
            PortableGameTemplate.Watershed,
            PortableGameTemplate.Touchline,
            PortableGameTemplate.Depot,
            PortableGameTemplate.Hcm,
            .. PortableGameTemplate.TableGames,
        ], [RetroEditorIds.Palette, RetroEditorIds.Sprite, RetroEditorIds.Tile, RetroEditorIds.Level, RetroEditorIds.Map, RetroEditorIds.TextGameGraph]);
        var profiles = version.Hardware.Select(hardware => new TargetProfile(
            hardware.Id, hardware.DisplayName, architecture, hardware.Graphics.Width, hardware.Graphics.Height,
            DisplayColorMode.Color, hardware.Graphics.ColorDepthBits, TargetVerificationState.Candidate,
            graphicsBackendId: "text", isFullScreen: true)
        { PlatformId = id }).ToArray();
        return new Module(meta, profiles);
    }

    private static ModuleBuildResult Plan(SourceBuildPlan.BuildRequest request, SourceBuildPlan.BuildActions actions)
    {
        var root = request.RepositoryRoot;
        var prefix = AcornToolchain.Locate(request.Environment)?.Prefix;
        var usesLvgl = prefix is not null && AmigaGccToolchain.UsesLvgl(request.Sources);
        var lvgl = usesLvgl && Directory.Exists(Path.Combine(LvglForms.LvglDirectory(root), "src"))
            ? new AcornLvglInputs(LvglForms.LvglSources(root), LvglForms.DriverSources(request.PlatformId, request.Sources, root))
            : null;
        var (commands, disc, package) = AcornBuildAdapter.Plan(prefix, request.PlatformId, request.ProfileId, request.Name,
            request.ProjectDirectory, root, request.Sources, request.Graphics,
            File.Exists(Path.Combine(request.SourceDirectory, "cms_main.h")), usesLvgl, lvgl);
        commands.AddTo(actions);
        if (package is not null)
        {
            var music = RiscOsWimpApps.IsMusicProject(request.SourceDirectory);
            actions.Post.Add(() => AcornPackage.Write(package.LinkOutputPath, request.BuildDirectory, disc, package.ProgramName,
                package.Desktop, DateTime.Now, package.SlotKb, music ? RiscOsWimpApps.SongFiles(request.ProjectDirectory) : null));
        }

        return new(commands.ProgramPath, disc);
    }

    /// <summary>The word processor of the CP/M edition (ANSI sequences) in the console window of the desktop.</summary>
    private static void AddWordProcessor(Dictionary<string, string> files, string profileId)
    {
        files["main.c"] = "#include \"riscos_console.h\"\n#undef main\n#define main wp_program\n" + WordProcessorTemplate.Read("wp_cpm_main.c") +
            "\n#undef main\n#define main cms_main\nint main(void)\n{\n    riscos_console_open(\"Word Processor\");\n" +
            "    wp_program();\n    riscos_console_close();\n    return 0;\n}\n";
        files["wp_config.h"] = WordProcessorTemplate.Config("#define WP_CAPACITY 30000");
        foreach (var (name, content) in RuntimeFiles(console: true))
        {
            files[name] = content;
        }
    }

    private sealed class Module(DescribedRetroPlatform meta, IReadOnlyList<TargetProfile> profiles)
        : SourceRetroPlatform(meta, profiles, MainSource)
    {
        internal override SourceModuleBuild ModuleBuild { get; } = new(Plan);
        internal override string GraphicsBackendFile => "retro_gfx_riscos.c";
        internal override string TextBackendFile => "retro_game_riscos.c";
        internal override bool HasPlainSourceProjects => true;
        internal override bool HasWideInt => true;
        internal override bool SupportsCpp => true;
        internal override int? StaticAssetBudget => 128 * 1024;
        internal override PlatformEditorSet EditorSet { get; } = new(Sprites: true, Tiles: true, Flow: true);
        internal override SourceAssetOptions AssetOptions { get; } = new(Meshes: true)
        {
            WideLevelPointers = true,
            PalTicks = true,
        };

        internal override string DefaultPaletteModeId => "vidc";

        public override PlatformSoundProfile SoundProfile { get; } = new("Acorn RISC OS", ["vidc"], "vidc", true)
        {
            ExportFormats = [nameof(SoundExportFormat.GameSound)],
        };

        internal override SourceDesktop Desktop => AcornComputers.Desktop;

        protected override void AddEditionRuntime(Dictionary<string, string> files, string templateId, TargetProfile profile)
        {
            if (PortableGameTemplate.IsGame(templateId))
            {
                return;
            }

            foreach (var (fileName, content) in RuntimeFiles(wimp: templateId == HelloWindowTemplateId))
            {
                files[fileName] = content;
            }
        }

        public override string? Screenshot(string templateSlug) => templateSlug switch
        {
            "wimp-music" => "apps/riscos-tune-deck.png",
            "wimp-retrolink" => "apps/riscos-retrolink.png",
            _ => null,
        };

        internal override BasicTargetSupport BasicTarget => Id == ArchimedesId
            ? new("riscos", [ArchimedesId, "riscos"], ["timer"], "Archimedes", null)
            : new("riscos", [RiscPcId, "riscos"], ["timer"], "Risc PC", null);

        internal override DiskSupport Disk { get; } = new(AcornMediaAdapter.Medium, ".adf",
            static (_, _, _, data) => data,
            "Insert the `.adf` disc and press Shift+Break, or open it and double-click the application.");

        internal override ApplicationExamples Examples => new(
            "A WordStar-style word processor as a RISC OS desktop task: an 80-column window with menu bar, ruler, block commands and find and replace.",
            Id == ArchimedesId ? A3000 : RiscPc610, RetroMachines.OsborneId, AddWordProcessor,
            "A working spreadsheet as a RISC OS desktop task: an 80-column window, VisiCalc-style commands, 26 x 100 cells with two decimals.",
            "ss_term_riscos.c");
    }

    /// <summary>The main.c of the two desktop templates (any other id gets the text program).</summary>
    public static string MainSource(string templateId, string projectName)
    {
        var title = new string(projectName.Where(c => char.IsAsciiLetterOrDigit(c) || c is ' ' or '-').ToArray());
        if (title.Length > 30) title = title[..30];
        var template = templateId == HelloWindowTemplateId ? "acorn_wimp_main.c" : "acorn_text_main.c";
        return SourceTemplate.Render(template, new Dictionary<string, string>(StringComparer.Ordinal)
        {
            ["TITLE"] = title,
        });
    }

    /// <summary>The runtime files a template needs beside its own sources, as file name and content.</summary>
    public static IReadOnlyDictionary<string, string> RuntimeFiles(bool screen = false, bool wimp = false, bool console = false)
    {
        var names = new List<string> { "riscos.h", "riscos_libc.c", "stddef.h", "stdio.h", "stdlib.h", "string.h", "time.h", "limits.h", "stdint.h" };
        if (screen) names.AddRange(["riscos_screen.h", "riscos_screen.c", "riscos_font.h"]);
        if (wimp || console) names.AddRange(["riscos_wimp.h", "riscos_wimp.c"]);
        if (console) names.AddRange(["riscos_console.h", "riscos_console.c"]);
        return names.ToDictionary(name => name, Read);
    }

    /// <summary>The start-up code, built into build/ with the calling standard of the platform.</summary>
    public static string StartupAssembler(string platformId) =>
        StrictTemplate.Render("riscos_crt0.s", Read("riscos_crt0.s"), new Dictionary<string, string>(StringComparer.Ordinal)
        {
            ["ADDRESS_MODE"] = Is26Bit(platformId) ? "26" : "32",
        });

    internal static string Read(string name)
    {
        using var stream = typeof(AcornComputers).Assembly.GetManifestResourceStream("ClassicMacIde.RiscOs." + name)
            ?? throw new InvalidOperationException($"The embedded RISC OS source '{name}' is missing.");
        using var reader = new StreamReader(stream);
        return reader.ReadToEnd();
    }


}
