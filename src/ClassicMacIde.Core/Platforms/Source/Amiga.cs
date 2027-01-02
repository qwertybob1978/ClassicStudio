using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Designer;
using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Profiles;
using ClassicMacIde.Core.Sound;
using ClassicMacIde.Core.Mac;
    
namespace ClassicMacIde.Core.Platforms.Source;

internal static class Amiga
{
    internal const string Id = "amiga";
    
    public static SourceRetroPlatform Create() => new Module(
        Describe(),
        [
            Profile("amiga-500", "Amiga 500 (OCS) — 320 × 256", MacArchitecture.M68k, 320, 256, DisplayColorMode.Color, 5),
            Profile("amiga-1200", "Amiga 1200 (AGA) — 320 × 256", MacArchitecture.M68k, 320, 256, DisplayColorMode.Color, 8),
            Profile(AmigaWorkbench.A500, "Amiga 500 (OCS) — Workbench window", MacArchitecture.M68k, 640, 256, DisplayColorMode.Color, 2),
            Profile(AmigaWorkbench.A1200, "Amiga 1200 (AGA) — Workbench window", MacArchitecture.M68k, 640, 256, DisplayColorMode.Color, 8),
            Profile(AmigaWorkbench.A1200Hires, "Amiga 1200 (AGA) — Workbench window, high resolution", MacArchitecture.M68k, 640, 512, DisplayColorMode.Color, 8),
            .. AmigaGraphics.CreateTargetProfiles(),
        ],
        SourceTemplates.Amiga);

    /// <summary>Commodore Amiga: OCS/ECS A500 and AGA A1200 under AmigaOS (Cloanto's Amiga Forever licence for ROMs).</summary>
    internal static DescribedRetroPlatform Describe() => new(
        Id,
        "Commodore Amiga",
        "Intuition applications and Copper/Blitter games for the A500 and A1200. ROMs and Workbench " +
        "come from your own Cloanto Amiga Forever licence; nothing is bundled.",
        [
            new RetroPlatformVersion("os-1.3", "AmigaOS 1.3", [
                new RetroHardwareSpec(
                    "amiga-500", "Amiga 500 (OCS)", "Motorola 68000 7 MHz", 512,
                    "OCS 320x256, 32 colors, 8 hardware sprites",
                    new GraphicsProfile(320, 256, 5, PaletteModel.Clut, HardwareSprites: true, TileWidth: 16, TileHeight: 16),
                    CanBuildAndRun: true,
                    Notes: "Builds with amiga-gcc in WSL and runs in WinUAE (Cloanto Amiga Forever ROMs)."),
            ]),
            new RetroPlatformVersion("os-3.1", "AmigaOS 3.1", [
                new RetroHardwareSpec(
                    "amiga-1200", "Amiga 1200 (AGA)", "Motorola 68EC020 14 MHz", 2048,
                    "AGA 320x256 up to 256 colors from 24-bit RGB, 8 hardware sprites",
                    new GraphicsProfile(320, 256, 8, PaletteModel.Clut, HardwareSprites: true, TileWidth: 16, TileHeight: 16),
                    CanBuildAndRun: true,
                    Notes: "Builds with amiga-gcc in WSL and runs in WinUAE (Cloanto Amiga Forever ROMs)."),
            ]),
            new RetroPlatformVersion("workbench", "Workbench window (A500 and A1200)", [
                new RetroHardwareSpec(
                    AmigaWorkbench.A500, "Amiga 500, Workbench window", "Motorola 68000 7 MHz", 512,
                    "Window on the 640x256 Workbench screen, its 4 colors (Kickstart 1.3)",
                    new GraphicsProfile(640, 256, 2, PaletteModel.Clut, HardwareSprites: false, TileWidth: 16, TileHeight: 16),
                    CanBuildAndRun: true,
                    Notes: "Games, word processor and spreadsheet as Workbench windows. Runs from its own boot floppy or from your Workbench."),
                new RetroHardwareSpec(
                    AmigaWorkbench.A1200, "Amiga 1200, Workbench window", "Motorola 68EC020 14 MHz", 2048,
                    "Window on the Workbench screen, its pens (AGA, Kickstart 3.1)",
                    new GraphicsProfile(640, 256, 8, PaletteModel.Clut, HardwareSprites: false, TileWidth: 16, TileHeight: 16),
                    CanBuildAndRun: true,
                    Notes: "Games, word processor and spreadsheet as Workbench windows. Runs from a boot folder or floppy, or from your Workbench."),
                new RetroHardwareSpec(
                    AmigaWorkbench.A1200Hires, "Amiga 1200, Workbench window, high resolution", "Motorola 68EC020 14 MHz", 2048,
                    "640x512 interlaced PAL window with native 16x16 art (AGA, Kickstart 3.1)",
                    new GraphicsProfile(640, 512, 8, PaletteModel.Clut, HardwareSprites: false, TileWidth: 16, TileHeight: 16),
                    CanBuildAndRun: true,
                    Notes: "Opens its own 640x512 interlaced screen when the Workbench is smaller. Games with native art, word processor and spreadsheet."),
            ]),
            .. AmigaGraphics.CreateVersions(AmigaGraphics.CreateTargetProfiles()),
        ],
        [
            new RetroProjectTemplate("hello-window", "Hello, Intuition", "An Intuition window with a gadget.", RetroSoftwareType.Desktop),
            new RetroProjectTemplate(Sound.ModTrackerProject.TemplateId, "Music tutorial: MOD tracker (sound project)", "A music project: a ProTracker player for Paula and an on-screen tracker on a 640 x 256 hires screen. The song is edited in the Sound tab.", RetroSoftwareType.Desktop),
            new RetroProjectTemplate("game-loop", "Game loop", "Double-buffered screen, copper list and a frame loop.", RetroSoftwareType.Game),
            new RetroProjectTemplate("portable-puzzle", "Switchboard puzzle", "A turn-based grid puzzle in an Intuition window.", RetroSoftwareType.Game),
            PortableGameTemplate.Harbor,
            PortableGameTemplate.Watershed,
            PortableGameTemplate.Touchline,
            PortableGameTemplate.Depot,
            PortableGameTemplate.Hcm,
            .. PortableGameTemplate.TableGames,
        ],
        [RetroEditorIds.Palette, RetroEditorIds.Sprite, RetroEditorIds.Tile, RetroEditorIds.Level, RetroEditorIds.Map, RetroEditorIds.TextGameGraph]);


    private static TargetProfile Profile(string id, string name, MacArchitecture architecture, int width, int height,
        DisplayColorMode color, int bits) =>
        new(id, name, architecture, width, height, color, bits, TargetVerificationState.Candidate,
            graphicsBackendId: "text", isFullScreen: true) { PlatformId = Id };

    private static ModuleBuildResult Plan(SourceBuildPlan.BuildRequest request, SourceBuildPlan.BuildActions actions)
    {
        var compiler = AmigaGccToolchain.Locate(request.Environment);
        var runtime = AmigaGccToolchain.LvglRuntimeDirectory(request.RepositoryRoot);
        var commands = AmigaBuildAdapter.Plan(compiler, request.Name, request.ProfileId, request.ProjectDirectory,
            request.RepositoryRoot, request.Sources, request.Graphics, request.Fps,
            request.Graphics && request.Settings("RETRO_ASM_AMIGA_BLIT") == "1",
            AmigaGccToolchain.UsesLvgl(request.Sources), File.Exists(Path.Combine(runtime, "build.sh")));
        commands.AddTo(actions);
        return new(commands.ProgramPath);
    }

    private static IReadOnlyList<DesignerControl> AddWordProcessor(
        Dictionary<string, string> files, TargetProfile profile)
    {
        if (AmigaWorkbench.IsWorkbench(profile.Id))
        {
            files["main.c"] = AmigaWorkbench.Read("wp_amigawb.c");
            files["wp_config.h"] = WordProcessorTemplate.Config("#define WP_CAPACITY 30000");
            foreach (var (name, content) in AmigaWorkbench.Library(profile.Id))
            {
                files[name] = content;
            }
            return [];
        }

        files["wp_amiga.c"] = WordProcessorTemplate.Read("wp_amiga.c");
        var amigaHires = SpreadsheetApp.IsAmigaHighResolution(profile);
        files["wp_config.h"] = WordProcessorTemplate.Config("#define WP_CAPACITY " + (amigaHires ? "32000" : "24000") +
                (amigaHires ? "\r\n/* 640 x " + profile.ScreenHeight + " interlaced page; remove for the compact 320 x 256 page (and delete gui_config.h). */\r\n#define WP_HIRES" : ""));
        if (amigaHires)
        {
            files["gui_config.h"] = "/* Screen of the LVGL runtime for this project (read by amiga_gui.c). */\r\n" +
                    "#ifndef GUI_CONFIG_H\r\n#define GUI_CONFIG_H\r\n#define GUI_WIDTH 640\r\n#define GUI_HEIGHT " + profile.ScreenHeight +
                    "\r\n#define GUI_INTERLACE\r\n#endif\r\n";
        }

        return WordProcessorTemplate.AmigaControls(profile);
    }

    private static void ConfigureSpreadsheet(Dictionary<string, string> result, TargetProfile? profile)
    {
        if (!AmigaWorkbench.IsWorkbench(profile?.Id))
        {
            result["main.c"] = SpreadsheetApp.Read("ss_amiga.c");
        }

        result["ss_config.h"] = SpreadsheetApp.AmigaConfig(profile);
        if (AmigaWorkbench.IsWorkbench(profile?.Id))
        {
            result["main.c"] = AmigaWorkbench.Read("ss_amigawb.c");
            foreach (var (name, content) in AmigaWorkbench.Library(profile?.Id))
            {
                result[name] = content;
            }
        }
    }

    private sealed class Module(DescribedRetroPlatform meta, IReadOnlyList<TargetProfile> profiles,
        Func<string, string, string> source) : SourceRetroPlatform(meta, profiles, source)
    {
        protected override bool OffersTemplate(string templateId, RetroHardwareSpec hardware) =>
            templateId != ModTrackerProject.TemplateId || hardware.Id is "amiga-500" or "amiga-1200";

        public override string? Screenshot(string templateSlug) =>
            templateSlug == "mod-tracker" ? "mod-tracker-amiga.png" : null;

        protected override bool OffersOnProfile(string templateId, string profileId) =>
            (!AmigaWorkbench.IsWorkbench(profileId) || AmigaWorkbench.Offers(templateId)) &&
            (!AmigaWorkbench.IsHires(profileId) || AmigaWorkbench.OffersHires(templateId));

        protected override bool OffersBasic(string profileId) => !AmigaWorkbench.IsWorkbench(profileId);

        protected override IReadOnlyList<RetroProjectTemplate> DesktopTemplates(string profileId) =>
            AmigaWorkbench.IsWorkbench(profileId) ? AmigaWorkbench.WindowTemplates : [];

        protected override IReadOnlyList<RetroProjectTemplate> CompleteTemplates(
            IReadOnlyList<RetroProjectTemplate> templates, string profileId, RetroSoftwareType type)
        {
            return type == RetroSoftwareType.Desktop && !AmigaWorkbench.IsHires(profileId)
                ? [.. templates, new RetroProjectTemplate(
                    AmigaLvglForm.TemplateId, "LVGL form",
                    AmigaWorkbench.IsWorkbench(profileId)
                        ? "An LVGL form designed with the widget toolbar, in a Workbench window."
                        : "An LVGL window designed with the widget toolbar (OCS/ECS 32 colours, AGA 256 colours).",
                    RetroSoftwareType.Desktop),
                    // The full-screen driver needs Kickstart 2.0, which the Amiga 500 profile does not boot.
                    .. profileId == "amiga-500" ? [] : LvglExamples.Templates()]
                : templates;
        }

        public override DesignerWidgetRegistry CreateWidgetRegistry() => AmigaLvglForm.CreateRegistry();

        protected override TemplateOutput? CreateModuleForm(
            string templateId, string projectName, TargetProfile profile, MacFormProperties form)
        {
            if (templateId != AmigaLvglForm.TemplateId && !LvglExamples.Handles(templateId))
            {
                return null;
            }

            // The form is generated into src/form.c and the runtime supplies main(): no main.c.
            var registry = AmigaLvglForm.CreateRegistry();
            var formProject = new StudioProject(
                projectName, profile.Id, projectName,
                (LvglExamples.Handles(templateId) ? LvglExamples.Controls(templateId, registry) : AmigaLvglForm.CreateSampleControls(registry)).ToList(),
                "MainForm", null, form, null, Id);
            var formFiles = AmigaWorkbench.IsWorkbench(profile.Id)
                ? AmigaWorkbench.Library().ToDictionary(file => file.Name, file => file.Content)
                : new Dictionary<string, string>();
            if (LvglExamples.Handles(templateId)) formFiles[LvglExamples.SourceFile] = LvglExamples.Source(templateId);
            return new TemplateOutput(formProject, formFiles);
        }

        protected override IReadOnlyList<string>? RefreshModuleForm(StudioProject project, string sourceDirectory)
        {
            if (project.Controls.Count == 0)
            {
                return null;
            }

            var lvglProfile = TargetProfiles.FirstOrDefault(item => item.Id == project.TargetProfileId) ?? TargetProfiles[0];
            var lvglForm = AmigaLvglForm.GenerateForm(lvglProfile, project.Controls.ToArray(), CreateWidgetRegistry());
            return MacProjectSourceWriter.WriteIfChanged(Path.Combine(sourceDirectory, "form.c"), lvglForm) ? ["form.c"] : [];
        }

        protected override IReadOnlyDictionary<string, string>? CreatePlatformSources(
            string templateId, string projectName, TargetProfile profile) =>
            templateId == ModTrackerProject.TemplateId ? ModTrackerProject.SourceFiles() :
            AmigaWorkbench.IsWorkbench(profile.Id) && AmigaWorkbench.IsWindowTemplate(templateId)
                ? AmigaWorkbench.WindowSources(templateId, profile.Id) : null;

        protected override void AddEditionRuntime(Dictionary<string, string> files, string templateId, TargetProfile profile)
        {
            if (AmigaWorkbench.IsWorkbench(profile.Id))
            {
                AmigaWorkbench.ConvertGame(files, profile.Id, templateId);
            }
        }

        internal override SourceModuleBuild ModuleBuild { get; } = new(Plan);
        internal override string GraphicsBackendFile => "retro_gfx_amiga.c";
        internal override string TextBackendFile => "retro_game_amiga.c";
        internal override bool HasPlainSourceProjects => true;
        internal override PlatformEditorSet EditorSet { get; } = new(Sprites: true, Tiles: true, Flow: true);
        internal override int? StaticAssetBudget => 128 * 1024;
        internal override bool HasWideInt => true;
        internal override bool SupportsCpp => true;
        internal override bool RunsMarsConquest => true;
        internal override bool HasFullMarsConquest => true;
        internal override bool SupportsMouse => true;
        internal override bool SupportsSplit => true;
        internal override Func<string?, bool> SupportsFlight => static hardware => hardware?.Contains("-cga-", StringComparison.Ordinal) != true;
        public override bool BigEndianData => true;
        public override PlatformSoundProfile SoundProfile { get; } = new("Amiga", ["paula"], "paula", true)
        {
            CardEmulator = "winuae",
            ModTracker = true,
            ExportFormats = [nameof(SoundExportFormat.Paula), nameof(SoundExportFormat.GameSound)],
        };

        internal override SourceAssetOptions AssetOptions { get; } = new(JoystickBindings: true, Meshes: true)
        {
            WideLevelPointers = true,
            FlightJoystick = true,
            PalTicks = true,
            TileRowBytes = static (width, bits) => (width + 15) / 16 * 2 * Math.Min(bits, 5),
        };

        internal override ApplicationExamples Examples { get; } = new(
            "An LVGL word processor with a colour toolbar, a styled page (two sizes, colours, underline) and a status bar.",
            "amiga-1200", "cpm-z80", null,
            "A working spreadsheet on a 16-colour Intuition screen: toolbar, formula bar and a coloured bar chart. 26 x 100 cells, double precision.")
        {
            RequiresBuildableHardware = true,
            Controls = AddWordProcessor,
            ConfigureSpreadsheet = ConfigureSpreadsheet,
        };

        internal override BasicTargetSupport BasicTarget { get; } = new(Amiga.Id, [Amiga.Id], ["sound", "timer", "files"], "Amiga", "cpm-z80")
        {
            GraphicalWindowSurface = "retro_window_wb",
        };

        internal override LinkSupport Link { get; } = new();
        internal override CharsetTraits Charset { get; } = new(32, 224, 8, static data => data,
            "/* eight bytes per glyph, leftmost pixel in bit 7 (one bitplane font strip) */");

        public override IEnumerable<PaletteCapabilities> PaletteOptions(string? profileId) =>
            PaletteCapabilities.All.Where(static mode => mode.ModeId.StartsWith("amiga", StringComparison.Ordinal));

        internal override string DefaultPaletteModeId => "amiga-ocs";

        internal override DiskSupport Disk { get; } = new(AmigaMediaAdapter.Medium, "",
            static (_, _, _, data) => AmigaMediaAdapter.CreateProgramFloppy(data, []),
            "A bootable disk: insert the `.adf` as DF0: and reset.")
        {
            CreateFromProgram = static (medium, path, _, data) => AmigaMediaAdapter.CreateProgramFloppy(data,
                ModTrackerProject.SongModulesBeside(path, AmigaMediaAdapter.ModuleRoom(medium.Size, data.Length))),
        };
    }
}
