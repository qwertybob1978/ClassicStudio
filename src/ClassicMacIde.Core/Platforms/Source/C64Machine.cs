using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Designer;
using ClassicMacIde.Core.Platforms.Source.Petwin;
using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Profiles;
using ClassicMacIde.Core.Sound;

namespace ClassicMacIde.Core.Platforms.Source;

public partial class SourceRetroPlatform
{
    public static SourceRetroPlatform CreateCommodore64() => C64Machine.Create();

    /// <summary>The sprite formats the Sprites editor shows before a project is open.</summary>
    public static IReadOnlyList<SpriteEditorFormat> StartupSpriteFormats => C64Machine.ArtFormats.Sprites;

    /// <summary>The tile formats the Tiles editor shows before a project is open.</summary>
    public static IReadOnlyList<TileEditorFormat> StartupTileFormats => C64Machine.ArtFormats.Tiles;
}

/// <summary>
/// The Commodore 64 and the Commodore 128 in native mode: text and graphics programs, games and applications, built with
/// cc65. It also holds what the Commodore 64 Ultimate has in common with it, and the facts of the VIC-II and SID that
/// the asset editors ask for through <see cref="PlatformFamily.Base"/>.
/// </summary>
internal static class C64Machine
{
    internal const string Id = PlatformFamily.C64Id;

    /// <summary>The cc65 target and the palette mode share the platform's name.</summary>
    internal const string Cc65TargetName = Id;

    internal const string PaletteModeId = Id;

    private const string PalProfile = "c64-pal";
    private const string GraphicsBackend = "retro_gfx_c64.c";
    private const string TextBackend = "retro_game_cc65.c";
    private const string Terminal = "ss_term_cc65.c";

    private const string SpreadsheetDescription =
        "A working spreadsheet for the 40-column screen (Commodore 64) or the 80-column screen (Commodore 128): VisiCalc-style commands and a text bar chart.";

    private const string WordProcessorDescription =
        "A petwin PETSCII word processor: menu bar, toolbar buttons, colour styles and a status line. " +
        "The 80-column C128 profile shows a wider page and more statistics.";

    internal static int TileRowBytes(int width, int bitsPerPixel) => (width * Math.Min(bitsPerPixel, 2) + 7) / 8;

    internal static SourceRetroPlatform Create() => new C64Module(Describe(),
    [
        SourceRetroPlatform.Profile(PalProfile, "Commodore 64 (PAL) — VIC-II 320 × 200", MacArchitecture.Mos6502, 320, 200, DisplayColorMode.Color, 4, Id),
        .. C64Graphics.CreateTargetProfiles(Id),
        .. C128Native.CreateTargetProfiles(Id),
    ]);

    internal static DescribedRetroPlatform Describe() => new(
        Id,
        "Commodore 64",
        "Text and sprite games and tools for the C64, built with cc65 or KickAssembler.",
        [
            new RetroPlatformVersion("kernal-3", "KERNAL rev. 3", [
                new RetroHardwareSpec(
                    PalProfile, "Commodore 64 (PAL)", "MOS 6510 0.985 MHz", 64,
                    "VIC-II 320x200, 16 fixed colors, 8 hardware sprites",
                    new GraphicsProfile(320, 200, 4, PaletteModel.Fixed, HardwareSprites: true, TileWidth: 8, TileHeight: 8),
                    CanBuildAndRun: true,
                    Notes: "Builds with cc65 and runs in VICE."),
            ]),
            .. C64Graphics.CreateVersions(C64Graphics.CreateTargetProfiles(Id)),
            .. C128Native.CreateVersions(Id),
        ],
        Templates(),
        Editors());

    internal static IReadOnlyList<string> Editors() =>
        [RetroEditorIds.Palette, RetroEditorIds.Sprite, RetroEditorIds.Tile, RetroEditorIds.Level, RetroEditorIds.Map, RetroEditorIds.TextGameGraph];

    /// <summary>The project templates of the Commodore 64 and of the Commodore 64 Ultimate (the Ultimate offers what the C64 offers).</summary>
    internal static IReadOnlyList<RetroProjectTemplate> Templates() =>
    [
        new RetroProjectTemplate("text-screen", "Text screen program", "A character-mode program.", RetroSoftwareType.Desktop),
        new RetroProjectTemplate(PetwinFormSupport.FormTemplateId, "Text-mode form (petwin)", "A windowed form built in the designer from PETSCII-frame widgets: window, buttons, list, menu bar and more.", RetroSoftwareType.Desktop),
        SourceTemplates.C64GraphicalForm,
        new RetroProjectTemplate(SidTrackerProject.TemplateId, "Music tutorial: SID tracker (sound project)", "A music project: a SID player and an on-screen tracker that shows the song as it plays (40 columns; C128 also 80 columns; eight SIDs on the Ultimate). The song is edited in the Sound tab.", RetroSoftwareType.Desktop),
        SplitScreenProject.Template,
        new RetroProjectTemplate("sprite-game", "Sprite game", "A raster-synchronised game loop with sprites.", RetroSoftwareType.Game),
        new RetroProjectTemplate("portable-puzzle", "Switchboard puzzle", "A turn-based grid puzzle with portable C rules and a cc65 text backend.", RetroSoftwareType.Game),
        PortableGameTemplate.Harbor,
        PortableGameTemplate.Watershed,
        PortableGameTemplate.Touchline,
        PortableGameTemplate.Depot,
        PortableGameTemplate.Hcm,
        .. PortableGameTemplate.TableGames,
    ];

    /// <summary>The wizard pictures the C64 and the Ultimate share: the Ultimate runs the same VIC-II picture.</summary>
    internal static string? Preview(string slug) => slug switch
    {
        WordProcessorTemplate.TemplateId => "apps/word-processor-c64.png",
        "spreadsheet" => "apps/spreadsheet-c64.png",
        "gfxwin-form" => "gfxwin-c64-form.png",
        "petwin-form" => "gfxwin-c64-dialog.png",
        "hcm" => "games/hcm-c64-title.png",
        _ => TemplatePreviews.HasGameCapture(slug) ? $"overview/{slug}-c64.png" : null,
    };

    private static void AddWordProcessor(Dictionary<string, string> files, string profileId)
    {
        if (DualScreenEditions.IsDual(profileId))
        {
            // Dual screen edition: the text interface on the 80 column screen, the manual on the other.
            WordProcessorTemplate.SmallScreen(files, Terminal);
            files["wp_config.h"] = WordProcessorTemplate.Config("#define WP_CAPACITY 6000");
            return;
        }

        // The C128 program must fit cc65's single 35 KB bank (the petwin library alone is 15 KB), the C64 has 46 KB.
        files["user_events.c"] = WordProcessorTemplate.Read("wp_c64_events.c");
        files["main.c"] = WordProcessorTemplate.PetwinMain;
        files["wp_config.h"] = WordProcessorTemplate.Config(C128Native.IsNative(profileId) ? "#define WP_CAPACITY 2600" : "#define WP_CAPACITY 6000");
    }

    internal static ApplicationExamples Examples(string defaultProfile, Func<string, bool> offersWordProcessor) => new(
        WordProcessorDescription, defaultProfile, "cpm-z80", AddWordProcessor,
        SpreadsheetDescription, Terminal, offersWordProcessor)
    {
        Controls = static (_, profile) => DualScreenEditions.IsDual(profile.Id) ? [] : WordProcessorTemplate.C64Controls(profile),
    };

    private static string PlanProgram(SourceBuildPlan.BuildRequest request, SourceBuildPlan.BuildActions actions) =>
        CommodoreBuild.Plan(request, actions, ultimate: false);

    // The palettes read the catalog, so the formats are made on first use, not while the module is being registered.
    internal static class ArtFormats
    {
        internal static IReadOnlyList<SpriteEditorFormat> Sprites { get; } =
        [
            new(Id, "C64 sprite, hires 24x21", 24, 21, 2, RetroPalette.Commodore64),
            new(Id, "C64 sprite, multicolor 12x21", 12, 21, 4, RetroPalette.Commodore64),
        ];

        internal static IReadOnlyList<TileEditorFormat> Tiles { get; } =
        [
            new(Id, "C64 characters 8x8 (hires)", 8, 8, 2, 40, 25, RetroPalette.Commodore64),
            new(Id, "C64 characters 4x8 (multicolor)", 4, 8, 4, 40, 25, RetroPalette.Commodore64),
        ];
    }

    /// <summary>What the C64 and the Ultimate do alike when a project is made, offered or put on a disk.</summary>
    internal abstract class CommodoreModule(DescribedRetroPlatform meta, IReadOnlyList<TargetProfile> profiles)
        : SourceRetroPlatform(meta, profiles, SourceTemplates.Commodore64, new Gfxwin.C64FormSupport())
    {
        internal override string ProjectTextBackendFile => TextBackend;

        internal override LinkSupport Link { get; } = new();

        internal override bool HasPlainSourceProjects => true;

        internal override string ExampleGamesListedBefore => "cpm-z80";

        internal override CodeAssistTraits CodeAssist { get; } =
            new(Cc65: true, Petwin: true, Poke: true) { GfxWin = true, Commodore = true };

        internal override DiskSupport Disk { get; } = new(
            ProjectDiskImage.Commodore, ".prg",
            static (medium, label, name, data) => CommodoreFloppy.Create(medium, label!, name, data),
            "`LOAD\"*\",8,1` from the `.d64` and `RUN`, or start the `.prg` in an emulator.", Labelled: true)
        {
            Choices = [ProjectDiskImage.Commodore, ProjectDiskImage.Commodore1571, ProjectDiskImage.Commodore1581],
        };

        public override string? RunInstructionsFor(IReadOnlyList<string> files) => files.Any(file => file.EndsWith(".crt", StringComparison.Ordinal))
            ? "Attach the `.crt` cartridge, or `LOAD\"*\",8,1` from the `.d64` and `RUN`."
            : RunInstructions;

        public override string? FallbackScreenshot(string templateSlug) =>
            templateSlug == "sound-tracker" ? "sid-tracker-c64.png" :
            templateSlug == "gfxwin-form" ? "gfxwin-c64-form.png" : null;

        public override bool HasRetroLinkAgent => true;

        protected override IReadOnlyDictionary<string, string>? CreatePlatformSources(
            string templateId, string projectName, TargetProfile profile) =>
            templateId == SplitScreenProject.TemplateId ? SplitScreenProject.Files() : null;

        protected static BasicTargetSupport Basic(string[] names, string displayName) =>
            new("cbm", names, ["color", "sound", "timer", "files"], displayName, "cpm-z80")
            {
                HasGraphics = static profileId =>
                    SplitScreenProject.Offers(profileId) || profileId.StartsWith("c64-vic", StringComparison.Ordinal),
            };

        /// <summary>The text-mode profiles petwin runs on; the multicolour and extended colour modes are not among them.</summary>
        protected static bool IsTextDisplay(TargetProfile profile) =>
            !profile.Id.EndsWith("mctext", StringComparison.Ordinal) && !profile.Id.EndsWith("ecmtext", StringComparison.Ordinal);
    }

    private sealed class C64Module(DescribedRetroPlatform meta, IReadOnlyList<TargetProfile> profiles)
        : CommodoreModule(meta, profiles)
    {
        internal override Func<SourceBuildPlan.BuildRequest, SourceBuildPlan.BuildActions, string> PlanProgram => C64Machine.PlanProgram;

        public override PlatformSoundProfile SoundProfile { get; } =
            new("Commodore 64/128", ["sid6581", "sid8580"], "sid6581", ExportsGameSound: true)
            {
                ExportFormats = [nameof(SoundExportFormat.Sid), nameof(SoundExportFormat.SidPlayer), nameof(SoundExportFormat.GameSound)],
                CardEmulator = "vice",
                SidTracker = true,
                SidCounts = [1],
            };

        internal override PlatformEditorSet EditorSet { get; } = new(Sprites: true, Tiles: true, Flow: true);

        internal override int? StaticAssetBudget => 16 * 1024;

        internal override SourceAssetOptions AssetOptions { get; } = new(
            ByteSizedAssets: true, JoystickBindings: true, Meshes: true, Animation: true, HexMaps: true,
            EntityScreen: (new(C64Machine.Id, 320, 200), "zx-spectrum"))
        {
            PalTicks = true,
            TrackTarget = true,
            TileRowBytes = C64Machine.TileRowBytes,
            PortabilityListedBefore = "cpm-z80",
        };

        internal override (PaletteCapabilities Value, string? Before)? DefaultPalette =>
            (new(PaletteModeId, "C64 VIC-II", PaletteKind.Fixed, 8, 16, 16, false, "Fixed 16 colours."), "vidc");

        public override IReadOnlyList<SpriteEditorFormat> SpriteFormats => ArtFormats.Sprites;

        public override IReadOnlyList<TileEditorFormat> TileFormats => ArtFormats.Tiles;

        internal override string GraphicsBackendFile => GraphicsBackend;

        // The 80 column VDC display has no graphics backend.
        internal override string? GraphicsBackendFor(string? hardwareId) => hardwareId == C128Native.Vdc80 ? null : GraphicsBackend;

        internal override string DefaultTextBackendFile => TextBackend;

        internal override BasicTargetSupport BasicTarget { get; } = Basic(["c64"], "Commodore 64") with
        {
            Variant = static profileId => C128Native.IsNative(profileId) ? (["c128"], "Commodore 128") : null,
        };

        internal override ApplicationExamples Examples { get; } = C64Machine.Examples(PalProfile,
            static hardwareId => hardwareId == PalProfile || hardwareId.EndsWith("-text", StringComparison.Ordinal) ||
                                 C128Native.IsNative(hardwareId));

        internal override Func<string, string?> TemplatePreview => Preview;

        internal override Func<TargetProfile, bool> SupportsPetwin => static profile =>
            (profile.Id == PalProfile || profile.Id.EndsWith("-text", StringComparison.Ordinal) ||
             C128Native.IsNative(profile.Id)) && IsTextDisplay(profile);

        public override bool UsesVicDesktop => true;

        // The VIC-II raster split: the C64, the Ultimate and the C128 (not its 80 column VDC display).
        internal override bool HasRasterSplit(string? hardwareId) => hardwareId != C128Native.Vdc80;

        internal override bool HasManualPages => true;

        internal override bool HasCommodoreCharset => true;

        internal override bool HasTacticsGames(string? hardwareId) => hardwareId == PalProfile;

        internal override bool RunsMarsConquest => true;

        // Metro Planner's code and tables exceed the C64 ($8800). Orbit Pinball keeps 32-bit fixed point physics and a
        // 24 x 72 tile map: its code and tables alone are about 27 KB, so it overflows too (checked with cc65).
        internal override bool LeavesOut(string gameId, bool graphics) => gameId is PortableGameTemplate.MetroId or PortableGameTemplate.PinballBaseId;
    }
}
