using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Sound;
using ClassicMacIde.Core.Profiles;

using ClassicMacIde.Core.Generation;

namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>
/// The Atari ST and STE platform: colour (320 x 200, 16 colours) and monochrome (640 x 400) profiles, built with the
/// m68k-atari-mintelf GCC into a TOS program (.PRG), run in Hatari and exported to ST and MSA floppy images.
/// </summary>
public static class AtariSt
{
    public const string Id = "atari-st";

    public const string StColor = "atari-st-color";
    public const string StMono = "atari-st-mono";
    public const string SteColor = "atari-ste-color";
    public const string SteMono = "atari-ste-mono";

    public const string HelloTemplateId = "tos-program";
    public const string GemTemplateId = "gem-window";
    public const string SteSoundTemplateId = "ste-sound";

    public static bool IsMono(string? profileId) => profileId is StMono or SteMono;

    public static bool IsSte(string? profileId) => profileId is SteColor or SteMono;

    /// <summary>The DOS 8.3 base name of a project's program (TOS file names are at most eight characters).</summary>
    public static string ProgramName(string projectName)
    {
        var name = SourceBuildPlan.ProgramNameFor(projectName).ToUpperInvariant();
        return name.Length > 8 ? name[..8] : name;
    }

    private static readonly IReadOnlyList<RetroProjectTemplate> Templates =
    [
        new(HelloTemplateId, "TOS program", "A console program for TOS that prints text and waits for a key.", RetroSoftwareType.Desktop),
        new(GemTemplateId, "GEM window", "A GEM desktop application with a window, built with gemlib (AES and VDI).", RetroSoftwareType.Desktop),
        AtariStPanels.Template,
        new(SteSoundTemplateId, "Sound demo (YM2149 and STE DMA)", "Plays a tune on the YM2149 and, on an STE, a sample through DMA sound.", RetroSoftwareType.Desktop),
        new("portable-puzzle", "Switchboard puzzle", "A turn-based grid puzzle.", RetroSoftwareType.Game),
        PortableGameTemplate.Harbor,
        PortableGameTemplate.Watershed,
        PortableGameTemplate.Touchline,
        PortableGameTemplate.Depot,
        PortableGameTemplate.Hcm,
        PortableGameTemplate.CryptDelve,
        PortableGameTemplate.PongDuel,
        PortableGameTemplate.Bellroot,
        PortableGameTemplate.Floodplain,
        .. PortableGameTemplate.TableGames,
    ];

    private static RetroHardwareSpec Hardware(string id, string name, string video, int width, int height, int depth, PaletteModel palette, string notes) =>
        new(id, name, "Motorola 68000 8 MHz", 1024, video, new GraphicsProfile(width, height, depth, palette), CanBuildAndRun: true, Notes: notes);

    public static DescribedRetroPlatform Describe() => new(
        Id,
        "Atari ST / STE",
        "TOS and GEM programs and games for the Atari ST and STE, built with the m68k-atari-mintelf GCC and run in Hatari with EmuTOS.",
        [
            new RetroPlatformVersion("tos-st", "Atari ST", [
                Hardware(StColor, "Atari ST, colour monitor (320 x 200, 16 of 512)", "ST low resolution, 16 colours", 320, 200, 4, PaletteModel.Clut,
                    "Builds a .PRG; runs in Hatari (--machine st, RGB monitor)."),
                Hardware(StMono, "Atari ST, monochrome monitor (640 x 400)", "ST high resolution, 1 bit per pixel", 640, 400, 1, PaletteModel.Fixed,
                    "Builds a .PRG; runs in Hatari (--machine st, monochrome monitor)."),
            ]),
            new RetroPlatformVersion("tos-ste", "Atari STE", [
                Hardware(SteColor, "Atari STE, colour monitor (320 x 200, 16 of 4096)", "STE low resolution, 16 colours, DMA sound", 320, 200, 4, PaletteModel.Clut,
                    "Builds a .PRG; runs in Hatari (--machine ste, RGB monitor)."),
                Hardware(SteMono, "Atari STE, monochrome monitor (640 x 400)", "ST high resolution, DMA sound", 640, 400, 1, PaletteModel.Fixed,
                    "Builds a .PRG; runs in Hatari (--machine ste, monochrome monitor)."),
            ]),
        ],
        Templates,
        [RetroEditorIds.Palette, RetroEditorIds.Sprite, RetroEditorIds.Tile, RetroEditorIds.Level]);

    public static SourceRetroPlatform CreatePlatform() => new Module(
        Describe(),
        [
            Profile(StColor, "Atari ST — 320 × 200 colour", false),
            Profile(StMono, "Atari ST — 640 × 400 monochrome", true),
            Profile(SteColor, "Atari STE — 320 × 200 colour", false),
            Profile(SteMono, "Atari STE — 640 × 400 monochrome", true),
        ]);

    private static TargetProfile Profile(string id, string name, bool mono) =>
        new(id, name, MacArchitecture.M68k, mono ? 640 : 320, mono ? 400 : 200,
            mono ? DisplayColorMode.Monochrome : DisplayColorMode.Color, mono ? 1 : 4, TargetVerificationState.Candidate,
            graphicsBackendId: "atarist", isFullScreen: true)
        { PlatformId = Id };

    /// <summary>The starter program of the templates that are not portable games.</summary>
    public static string Main(string templateId, string projectName) => templateId switch
    {
        GemTemplateId => GemMain(projectName),
        SteSoundTemplateId => SoundMain(projectName),
        _ => HelloMain(projectName),
    };

    /// <summary>Adds the runtime headers a template's sources include.</summary>
    internal static void AddRuntime(Dictionary<string, string> files, string templateId)
    {
        if (templateId == SteSoundTemplateId || files.Keys.Any(name => name is "retro_gfx_atarist.c" or "retro_game_atarist.c"))
        {
            files["st_sound.h"] = Assets.EditorAssetExport.RuntimeFile("st_sound.h");
        }

        if (files.Keys.Any(name => name is "retro_gfx_atarist.c" or "retro_game_atarist.c"))
        {
            files["st_system.h"] = Assets.EditorAssetExport.RuntimeFile("st_system.h");
        }
    }

    private static string CText(string value) =>
        new(value.Where(c => c is >= ' ' and < (char)127 and not ('"' or '\\')).ToArray());

    private static string HelloMain(string projectName) =>
        SourceTemplate.Render("atari_st_text_main.c", new Dictionary<string, string>(StringComparer.Ordinal)
        {
            ["TITLE"] = CText(projectName),
        });

    private static string GemMain(string projectName) =>
        SourceTemplate.Render("atari_st_gem_main.c", new Dictionary<string, string>(StringComparer.Ordinal)
        {
            ["TITLE"] = CText(projectName),
        });

    private static string SoundMain(string projectName) =>
        SourceTemplate.Render("atari_st_sound_main.c", new Dictionary<string, string>(StringComparer.Ordinal)
        {
            ["TITLE"] = CText(projectName),
        });

    private static ModuleBuildResult Plan(SourceBuildPlan.BuildRequest request, SourceBuildPlan.BuildActions actions)
    {
        var compiler = AtariStToolchain.Locate(request.RepositoryRoot, request.Environment);
        AtariStCompilerInputs? inputs = null;
        AtariStLvglInputs? lvgl = null;
        var gem = false;
        var compat = false;
        var usesLvgl = false;
        if (compiler is not null)
        {
            var sysroot = Path.Combine(compiler.Home, "m68k-atari-mintelf", "sys-root", "usr");
            var environment = compiler.RuntimeDirectory is { } runtime
                ? new Dictionary<string, string> { ["PATH"] = runtime + Path.PathSeparator + Environment.GetEnvironmentVariable("PATH") }
                : null;
            inputs = new(compiler.Compiler, Directory.Exists(sysroot) ? sysroot : null, environment, compiler.LacksRuntime);
            gem = request.Sources.Any(static path => File.ReadAllText(path).Contains("<gem.h>", StringComparison.Ordinal));
            compat = Directory.Exists(Path.Combine(request.SourceDirectory, AtariStPanels.CompatFolder));
            usesLvgl = AmigaGccToolchain.UsesLvgl(request.Sources);
            if (usesLvgl && Directory.Exists(Path.Combine(LvglForms.LvglDirectory(request.RepositoryRoot), "src")))
            {
                lvgl = LvglInputs(request);
            }
        }

        var (commands, objects) = AtariStBuildAdapter.Plan(inputs, request.Name, request.ProfileId,
            request.ProjectDirectory, request.RepositoryRoot, request.Sources, request.CppSources.Length > 0,
            request.Graphics, request.Fps, compat, gem, usesLvgl, lvgl);
        if (objects is not null)
        {
            Directory.CreateDirectory(objects);
        }

        commands.AddTo(actions);
        return new(commands.ProgramPath);
    }

    private static AtariStLvglInputs LvglInputs(SourceBuildPlan.BuildRequest request)
    {
        var root = request.RepositoryRoot;
        var folder = Path.Combine(request.BuildDirectory, IsMono(request.ProfileId) ? "lvgl-mono" : "lvgl-colour");
        var sources = LvglForms.LvglSources(root).Select(path =>
        {
            var target = Path.Combine(folder, Path.GetFileNameWithoutExtension(path) + ".o");
            return new AtariStLvglSource(path, File.GetLastWriteTimeUtc(path),
                File.Exists(target) ? File.GetLastWriteTimeUtc(target) : DateTime.MinValue);
        }).ToArray();
        return new(sources, LvglForms.DriverSources(Id, request.Sources, root),
            File.GetLastWriteTimeUtc(Path.Combine(LvglForms.RuntimeDirectory(root), "lv_conf.h")));
    }

    /// <summary>A GEM application (its project calls <c>appl_init</c>) must start from the desktop, not from the AUTO folder.</summary>
    private static bool IsGemProgram(string compiledPath)
    {
        var sources = Path.Combine(Path.GetDirectoryName(Path.GetDirectoryName(Path.GetFullPath(compiledPath)))!, "src");
        return Directory.Exists(sources) && Directory.EnumerateFiles(sources, "*.c")
            .Any(path => File.ReadAllText(path).Contains("appl_init", StringComparison.Ordinal));
    }


    private sealed class Module(DescribedRetroPlatform meta, IReadOnlyList<TargetProfile> profiles)
        : SourceRetroPlatform(meta, profiles, Main)
    {
        internal override SourceModuleBuild ModuleBuild { get; } = new(Plan);
        internal override string GraphicsBackendFile => "retro_gfx_atarist.c";
        internal override string TextBackendFile => "retro_game_atarist.c";
        internal override bool HasPlainSourceProjects => true;
        internal override bool HasWideInt => true;
        internal override bool SupportsCpp => true;
        internal override bool RunsMarsConquest => true;
        internal override bool HasFullMarsConquest => true;
        internal override int? StaticAssetBudget => 128 * 1024;
        internal override PlatformEditorSet EditorSet { get; } = new(Sprites: true, Tiles: true, Flow: true);
        internal override SourceAssetOptions AssetOptions { get; } = new(JoystickBindings: true, Meshes: true)
        {
            WideLevelPointers = true,
            PalTicks = true,
        };

        internal override bool AllowsPalette(string? profileId) => !IsMono(profileId);
        internal override string DefaultPaletteModeId => AtariSt.Id;

        public override IEnumerable<PaletteCapabilities> PaletteOptions(string? profileId) =>
            PaletteCapabilities.All.Where(mode => mode.ModeId == Id || (mode.ModeId == "atari-ste" && IsSte(profileId)))
                .OrderByDescending(static mode => mode.ModeId);

        public override bool BigEndianData => true;
        public override PlatformSoundProfile SoundProfile { get; } = new("Atari ST", ["ay8910"], "ay8910", true)
        {
            ExportFormats = [nameof(SoundExportFormat.Psg), nameof(SoundExportFormat.GameSound)],
        };

        internal override Func<string?, bool> SupportsFlight => IsMono;
        internal override Func<string, string?, bool> FitsGameOnDisplay => static (templateId, profileId) =>
            !IsMono(profileId) || !PortableGameTemplate.IsGraphics(templateId) ||
            PortableGameTemplate.BaseId(templateId) is PortableGameTemplate.MarsId or PortableGameTemplate.VectorArenaId or
                PortableGameTemplate.CryptDelveId or PortableGameTemplate.PongDuelId ||
            MonoGameArt.Handles(PortableGameTemplate.BaseId(templateId)) || FlightGameAssets.Handles(PortableGameTemplate.BaseId(templateId));

        internal override Func<string, string, IReadOnlyList<string>> RefreshSongs => AtariStPanelsMusic.Refresh;
        protected override bool OffersTemplate(string templateId, RetroHardwareSpec hardware) =>
            templateId != AtariStPanels.TemplateId || AtariStPanels.Offers(hardware.Id);
        protected override TemplateOutput? CreateModuleTemplate(string templateId, string projectName, TargetProfile profile) =>
            templateId == AtariStPanels.TemplateId && AtariStPanels.Offers(profile.Id) ? AtariStPanels.CreateProject(projectName, profile) : null;
        protected override void AddEditionRuntime(Dictionary<string, string> files, string templateId, TargetProfile profile) =>
            AddRuntime(files, templateId);

        internal override SourceDesktop Desktop { get; } = new("GEM", " and the GEM file selector.", "_atarist.c", "cs_gui_st.c", 20000,
            static profile => IsMono(profile) ? (640, 360) : (320, 176),
            static files =>
            {
                files["desk_gem.c"] = DesktopEditions.Read("desk_gem.c");
                files["st_sound.h"] = EditorAssetExport.RuntimeFile("st_sound.h");
                files["riscos_font.h"] = AcornComputers.Read("riscos_font.h");
            },
            static files => files["st_system.h"] = EditorAssetExport.RuntimeFile("st_system.h"))
        {
            IsMono = AtariSt.IsMono,
            WindowProfile = static profile => profile switch { StMono => StColor, SteMono => SteColor, _ => profile },
        };

        internal override BasicTargetSupport BasicTarget { get; } =
            new("st", [AtariSt.Id], ["timer", "files"], "Atari ST", "archimedes");

        internal override LinkSupport Link { get; } = new();
        internal override DiskSupport Disk { get; } = new(AtariStMediaAdapter.Medium, ".prg",
            static (medium, _, name, data) => AtariStMediaAdapter.CreateFloppy(name, data, false, medium, []),
            "Insert the `.st` disk and start the computer; a GEM application is opened from the desktop.")
        {
            Choices = AtariStMediaAdapter.Choices,
            FindProgram = AtariStBuildAdapter.ProgramPath,
            VariableSize = static medium => medium == AtariStMediaAdapter.Msa,
            CreateFromProgram = static (medium, path, name, data) =>
                AtariStMediaAdapter.CreateFloppy(name, data, IsGemProgram(path), medium, AtariStPanelsMusic.SongFilesBeside(path)),
        };

        internal override ApplicationExamples Examples { get; } = new(
            "A WordStar-style word processor for TOS on 80 columns (monochrome, or medium resolution on a colour monitor): menu bar, ruler, block commands and find and replace.",
            StColor, "msx", static (files, _) =>
            {
                files["main.c"] = WordProcessorTemplate.Read("wp_cpm_main.c");
                files["wp_config.h"] = WordProcessorTemplate.Config("#define WP_CAPACITY 20000\r\n#define WP_TERM_VT52");
            },
            "A working spreadsheet for TOS: the 80-column screen of the monochrome or medium-resolution monitor, VisiCalc-style slash commands and a text bar chart.", "ss_term_st.c");
    }
}
