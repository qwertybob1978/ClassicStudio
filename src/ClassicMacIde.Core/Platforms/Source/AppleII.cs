using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Generation;
using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Profiles;
using ClassicMacIde.Core.Sound;

namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>The Apple II family: text programs, Hi-Res games and applications under ProDOS, built with cc65.</summary>
internal static class AppleII
{
    internal const string Id = "apple2";

    /// <summary>The cc65 target of the original and unenhanced machines (the enhanced IIe uses <c>apple2enh</c>).</summary>
    internal const string Cc65TargetName = Id;

    private const string Backend = "retro_gfx_apple2.c";
    private const string IIeProfile = "apple-iie";

    internal static SourceRetroPlatform Create() => new Module(Describe(),
    [
        SourceRetroPlatform.Profile(IIeProfile, "Apple IIe (enhanced) — Hi-Res 280 × 192", MacArchitecture.Mos6502, 280, 192, DisplayColorMode.Color, 3, Id),
        SourceRetroPlatform.Profile(AppleGraphics.Enhanced128Id, "Apple IIe (enhanced), 128 KB + Language Card — Hi-Res 280 × 192", MacArchitecture.Mos6502, 280, 192,
            DisplayColorMode.Color, 3, Id),
        .. AppleGraphics.CreateTargetProfiles(),
    ]);

    internal static DescribedRetroPlatform Describe() => new(
        Id,
        "Apple II / IIe",
        "Text-mode tools and Hi-Res games for the Apple II family under ProDOS, built with cc65.",
        [
            new RetroPlatformVersion("prodos-2.4", "ProDOS 2.4", [
                new RetroHardwareSpec(
                    IIeProfile, "Apple IIe (enhanced)", "WDC 65C02 1.02 MHz", 128,
                    "Hi-Res 280x192, 6 fixed colors, 80-column text",
                    new GraphicsProfile(280, 192, 3, PaletteModel.Fixed),
                    CanBuildAndRun: true,
                    Notes: "Builds with cc65, makes a ProDOS disk with AppleCommander and runs in AppleWin."),
                new RetroHardwareSpec(
                    AppleGraphics.Enhanced128Id, "Apple IIe (enhanced), 128 KB + Language Card", "WDC 65C02 1.02 MHz", 128,
                    "Hi-Res 280x192, 6 fixed colors; Language Card code, auxiliary-memory data",
                    new GraphicsProfile(280, 192, 3, PaletteModel.Fixed),
                    CanBuildAndRun: true,
                    Notes: "Links the 65C02 cc65 target with a custom configuration: part of the program runs from Language Card bank 2 (GAME.LCX on the disk) " +
                           "and the auxiliary 64 KB is a data store, so Canyon Strike, Torchlight Crypt and graphical Watershed Councils fit. Runs in AppleWin."),
            ]),
            .. AppleGraphics.CreateVersions(AppleGraphics.CreateTargetProfiles()),
        ],
        [
            new RetroProjectTemplate("text-app", "Text application", "An 80-column text program.", RetroSoftwareType.Desktop),
            new RetroProjectTemplate("hires-game", "Hi-Res game", "A Hi-Res page-flipping game loop.", RetroSoftwareType.Game),
            new RetroProjectTemplate("portable-puzzle", "Switchboard puzzle", "A turn-based grid puzzle with portable C rules and a cc65 text backend.", RetroSoftwareType.Game),
            PortableGameTemplate.Harbor,
            PortableGameTemplate.Watershed,
            PortableGameTemplate.Touchline,
            PortableGameTemplate.Depot,
            PortableGameTemplate.Hcm,
            .. PortableGameTemplate.TableGames,
        ],
        [RetroEditorIds.Palette, RetroEditorIds.Tile, RetroEditorIds.Map, RetroEditorIds.TextGameGraph]);

    internal static string Main(string templateId, string projectName) => templateId == "hires-game"
        ? SourceTemplate.Render("apple2_hires_main.c", new Dictionary<string, string>(StringComparer.Ordinal)
        {
            ["PROJECT_NAME"] = projectName,
        })
        : SourceTemplate.Render("apple2_text_main.c", new Dictionary<string, string>(StringComparer.Ordinal)
        {
            ["PROJECT_NAME"] = projectName,
            ["UPPER_PROJECT_NAME"] = projectName.ToUpperInvariant(),
        });

    // The Apple II has about 21 KB for the program between the Hi-Res page and HIMEM; the graphics backend alone takes
    // 16 KB, so the biggest games (checked with cc65) are not offered on the 64 KB machines. The enhanced IIe with 128 KB
    // moves part of the backend into the Language Card, so several of those fit there. HCM needs about 3 KB more than the
    // Hi-Res edition has left; the Apple II plays its text edition.
    private static bool Fits(string templateId, string? hardwareId)
    {
        var game = PortableGameTemplate.BaseId(templateId);
        var graphics = PortableGameTemplate.IsGraphics(templateId);
        var large = AppleGraphics.Is128K(hardwareId);
        if (game == PortableGameTemplate.MarsId)
        {
            return graphics && large;
        }

        if (WorkshopGameAssets.Stem(game) is not null)
        {
            return graphics ? large : WorkshopGameAssets.IsTextGame(game);
        }

        // Three graphics games leave no memory for their variables on the 64 KB machines.
        if (!large && graphics && (game is PortableGameTemplate.ArcadeBaseId or PortableGameTemplate.LedgeBaseId ||
            templateId == PortableGameTemplate.MazeId))
        {
            return false;
        }

        // Metro Planner's and Orbit Pinball's code and tables exceed the program memory of the 128 KB layout; the racing
        // game needs about 1.7 KB more than it holds.
        return game is not (PortableGameTemplate.MetroId or PortableGameTemplate.PinballBaseId or PortableGameTemplate.RaceBaseId) &&
            (large
                ? game is not PortableGameTemplate.HcmId
                : game is not (PortableGameTemplate.WatershedId or PortableGameTemplate.CanyonBaseId or PortableGameTemplate.CryptBaseId
                    or PortableGameTemplate.CometBaseId or PortableGameTemplate.HcmId or PortableGameTemplate.VectorArenaId
                    or PortableGameTemplate.CryptDelveId or PortableGameTemplate.PongDuelId));
    }

    // Apple II hi-res shapes: pixel 0 is bit 0 and bit 7 only selects the colour group, so we keep it clear.
    private static byte[] EncodeGlyphs(byte[] data)
    {
        var output = new byte[data.Length];
        for (var i = 0; i < data.Length; i++)
        {
            var row = data[i] >> 1;
            var reversed = 0;
            for (var bit = 0; bit < 7; bit++) reversed |= ((row >> (6 - bit)) & 1) << bit;
            output[i] = (byte)reversed;
        }

        return output;
    }

    private static void AddWordProcessor(Dictionary<string, string> files, string profileId)
    {
        files["main.c"] = WordProcessorTemplate.Read("wp_apple2_main.c");
        // The ProDOS open() of cc65 needs a 1 KB page-aligned buffer from the heap; with the 8000 byte buffer nothing
        // was left below HIMEM and Save and Open failed with ENOMEM, so the document holds 6000 bytes.
        files["wp_config.h"] = WordProcessorTemplate.Config("#define WP_CAPACITY 6000");
    }

    private static string? Preview(string slug) => slug switch
    {
        "spreadsheet" => "apps/spreadsheet-apple2e.png",
        "mars-conquest" => "overview/mars-conquest-apple2-preview.png",
        _ => TemplatePreviews.HasGameCapture(slug) ? $"overview/{slug}-apple2.png" : null,
    };

    private static string PlanBuild(SourceBuildPlan.BuildRequest request, SourceBuildPlan.BuildActions actions)
    {
        var profileId = request.ProfileId;
        var name = request.Name;
        var projectDirectory = request.ProjectDirectory;
        var repositoryRoot = request.RepositoryRoot;
        var sourceDirectory = request.SourceDirectory;
        var buildDirectory = request.BuildDirectory;
        var sources = request.Sources;
        var graphics = request.Graphics;
        var fps = request.Fps;
        var environment = request.Environment;
        var settings = request.Settings;
        var copies = actions.Copies;
        var files = actions.Files;
        var steps = actions.Steps;
        var missing = actions.Missing;
        string program;

        // ProDOS file names start with a letter and have at most 15 characters.
        var diskName = (char.IsAsciiLetter(name[0]) ? name : "P" + name).ToUpperInvariant();
        diskName = diskName.Length > 15 ? diskName[..15] : diskName;
        var binary = Path.Combine(buildDirectory, name.ToLowerInvariant() + ".apple");
        program = Path.Combine(buildDirectory, name.ToLowerInvariant() + ".po");
        var template = AppleCommanderTool.LocateProDosTemplate(repositoryRoot, environment);
        // A program that uses the enhanced IIe features (MouseText, 80 columns) builds for apple2enh.
        var enhanced = sources.Any(path => File.ReadAllText(path).Contains("<apple2enh.h>", StringComparison.Ordinal));
        var large = graphics && AppleGraphics.Is128K(profileId);
        var mars = large && File.Exists(Path.Combine(sourceDirectory, "mars_engine.h"));
        var bootFile = Path.Combine(buildDirectory, "mars.system");
        var linkerConfig = Path.Combine(buildDirectory, Apple128k.ConfigFileName);
        if (Cc65Toolchain.Locate(repositoryRoot, environment) is { } cc65)
        {
            if (large)
            {
                // Enhanced IIe with 128 KB: 65C02 library, Language Card image in a second file (GAME.LCX).
                files.Add(new BuildFile(linkerConfig, (mars ? MarsBoot.AppleLinker : Apple128k.LinkerConfig).ReplaceLineEndings("\n")));
                steps.Add(cc65.CreateBuild("apple2enh", sources, binary, projectDirectory, graphics, linkerConfig,
                    fps, settings("RETRO_A2_AUX_SPRITES") == "1"));
                if (mars)
                {
                    var loader = Path.Combine(buildDirectory, "mars-loader.s");
                    files.Add(new BuildFile(loader, MarsBoot.Apple(binary)));
                    steps.Add(MarsBoot.Assemble(cc65, projectDirectory, loader, bootFile, "0x2000"));
                }
            }
            else
            {
                steps.Add(cc65.CreateBuild(Cc65Toolchain.TargetFor(Id, enhanced), sources, binary, projectDirectory, graphics, fps: fps));
            }
        }
        else
        {
            missing.Add("cc65 (extract it to .local-tools/cc65 or set CC65_HOME)");
        }

        if (AppleCommanderTool.Locate(repositoryRoot, environment) is not { } commander)
        {
            missing.Add("AppleCommander (put ac.exe in .local-tools/applecommander or set APPLECOMMANDER)");
        }
        else if (template is null)
        {
            missing.Add("a bootable ProDOS image (ProDOS_2_4_3.po in the AppleWin folder)");
        }
        else
        {
            var startup = Path.Combine(buildDirectory, "startup.bas");
            copies.Add(new BuildCopy(template, program));
            files.Add(new BuildFile(startup, $"10 PRINT CHR$(4);\"-{diskName}\"\n"));
            // The template disk only has room for a small program (13 KB) until its utilities are removed; a disk that
            // starts one program has no use for them.
            foreach (var utility in new[]
                     {
                     "COPYIIPLUS.8.4", "CAT.DOCTOR", "UNSHRINK", "BLOCKWARDEN", "MR.FIXIT.Y2K",
                     "FASTDSK", "FASTDSK.CONF", "FASTDSK.SYSTEM", "MINIBAS",
                 })
            {
                steps.Add(new ToolCommand(commander.Executable, ["-d", program, utility], projectDirectory));
            }

            if (mars)
            {
                foreach (var existing in new[] { "BASIC.SYSTEM", "QUIT.SYSTEM" })
                    steps.Add(new ToolCommand(commander.Executable, ["-d", program, existing], projectDirectory));
                steps.Add(new ToolCommand(commander.Executable, ["-p", program, "MARS.SYSTEM", "sys", "0x2000"],
                    projectDirectory, StdinFile: bootFile));
            }
            else steps.AddRange(commander.CreateDiskSteps(program, binary, diskName, projectDirectory));
            if (large)
            {
                steps.Add(commander.CreateBinaryStep(program, binary + ".lcx", Apple128k.LanguageCardFile, projectDirectory));
            }
            // ProDOS starts the first .SYSTEM file; QUIT.SYSTEM would show the menu instead of BASIC.SYSTEM + STARTUP.
            if (!mars)
            {
                steps.Add(new ToolCommand(commander.Executable, ["-d", program, "QUIT.SYSTEM"], projectDirectory));
                steps.Add(new ToolCommand(commander.Executable, ["-bas", program, "STARTUP"], projectDirectory, StdinFile: startup));
            }
        }

        return program;
    }

    // The palettes read the catalog, so the formats are made on first use, not while the module is being registered.
    private static class ArtFormats
    {
        internal static IReadOnlyList<SpriteEditorFormat> Sprites { get; } =
        [
            new(Id, "Apple II Hi-Res shape table 16x16 (mono)", 16, 16, 2, RetroPalette.GrayRamp(2)),
            new(Id, "Apple II Hi-Res shifted sprite + mask 14x16 (mono)", 14, 16, 2, RetroPalette.GrayRamp(2)),
            new(Id, "Apple II Double Hi-Res sprite 14x16 (16 colors)", 14, 16, 16, RetroPalette.Commodore64),
        ];

        internal static IReadOnlyList<TileEditorFormat> Tiles { get; } =
            [new(Id, "Apple II Hi-Res tiles 7x8", 7, 8, 2, 40, 24, RetroPalette.GrayRamp(2))];
    }

    private sealed class Module(DescribedRetroPlatform meta, IReadOnlyList<TargetProfile> profiles)
        : SourceRetroPlatform(meta, profiles, Main)
    {
        internal override Func<SourceBuildPlan.BuildRequest, SourceBuildPlan.BuildActions, string> PlanProgram => PlanBuild;

        public override PlatformSoundProfile SoundProfile { get; } = new("Apple II", ["applespk", "ay8910"], "applespk", ExportsGameSound: true)
        {
            ExportFormats = [nameof(SoundExportFormat.AppleSpeaker), nameof(SoundExportFormat.Psg), nameof(SoundExportFormat.GameSound)],
            CardEmulator = "applewin",
        };

        internal override PlatformEditorSet EditorSet { get; } = new(Sprites: true, Tiles: true, Flow: true);

        internal override int? StaticAssetBudget => 6 * 1024;

        internal override SourceAssetOptions AssetOptions { get; } = new(
            ByteSizedAssets: true, CompactGenerator: true, Animation: true, HexMaps: true,
            EntityScreen: (new(AppleII.Id, 280, 192), ClassicComputers.SpectrumId))
        {
            Paddle = true,
            TrackTarget = true,
            MeshHardware = static hardwareId => hardwareId is null || AppleGraphics.Is128K(hardwareId),
            TileRowBytes = static (width, _) => (width + 6) / 7,
            PortabilityListedBefore = "cpm-z80",
        };

        internal override (PaletteCapabilities Value, string? Before)? DefaultPalette => (new(AppleII.Id, "Apple II", PaletteKind.Fixed, 8, 16, 16, false,
            "Fixed colours (Hi-Res 6 + black/white, Lo-Res/Double Hi-Res 16)."), "vidc");

        internal override CharsetTraits Charset { get; } = new(0, 128, 7, EncodeGlyphs,
            "/* eight bytes per glyph, seven pixels each, leftmost pixel in bit 0 (Apple II hi-res shape order) */");

        public override IReadOnlyList<SpriteEditorFormat> SpriteFormats => ArtFormats.Sprites;

        public override IReadOnlyList<TileEditorFormat> TileFormats => ArtFormats.Tiles;

        internal override string GraphicsBackendFile => Backend;

        internal override string SharedTextBackendFile => "retro_game_cc65.c";

        internal override Func<string, string?, bool> GameFit => Fits;

        internal override LinkSupport Link { get; } = new(Graphics: false);

        internal override bool HasPlainSourceProjects => true;

        internal override string ExampleGamesListedBefore => "cpm-z80";

        internal override BasicTargetSupport BasicTarget { get; } = new(
            "apple", ["apple2", "apple"], ["sound", "files"], "Apple II", "cpm-z80");

        internal override CodeAssistTraits CodeAssist { get; } = new(Cc65: true, Poke: true);

        internal override DiskSupport Disk { get; } = new(
            ProjectDiskImage.Apple, ".po", static (_, _, _, data) => data,
            "The `.po` is a ProDOS data disk without ProDOS (Apple's system is not redistributed). Boot your own ProDOS with BASIC.SYSTEM, " +
            "copy these files to it (or use it from drive 2) and start the program with `-NAME`, or `BRUN` it.");

        public override bool DiskNeedsUserSystem => true;

        internal override ApplicationExamples Examples { get; } = new(
            "An 80-column word processor for the enhanced IIe: MouseText menu bar and toolbar, dropdown menus and " +
            "Open-Apple shortcuts.",
            IIeProfile, "cpm-z80", AddWordProcessor,
            SpreadsheetDescription: "A working spreadsheet for the Apple II 80-column screen with MouseText toolbar, formula bar and a text bar chart.",
            SpreadsheetTerminal: "ss_term_cc65.c");

        internal override Func<string, string?> TemplatePreview => Preview;

        public override bool EditorsDependOnProfile => true;

        public override bool SelfTestsEditors => true;

        public override bool PlaysImportedTunes => true;

        protected override void AddEditionRuntime(Dictionary<string, string> files, string templateId, TargetProfile profile)
        {
            if (!AppleGraphics.Is128K(profile.Id) || !PortableGameTemplate.IsGraphics(templateId))
            {
                return;
            }

            // The auxiliary-memory store of the 128 KB profile (retro_aux.h) ships with the game for the program to use.
            using var aux = typeof(AppleII).Assembly.GetManifestResourceStream("ClassicMacIde.Games.retro_aux.h")!;
            using var reader = new StreamReader(aux);
            files["retro_aux.h"] = reader.ReadToEnd();
        }

        public override (string ProfileId, string TemplateId, string File)? SmokeSample => (IIeProfile, "spreadsheet", "main.c");
    }
}
