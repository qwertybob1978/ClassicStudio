using System.Globalization;
using System.Text.RegularExpressions;
using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Common;
using ClassicMacIde.Core.Generation;
using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>
/// The Sega Master System and Game Gear: games in C, built with Z88DK (SMSlib, part of devkitSMS) into a cartridge ROM
/// and run in Mesen. The two consoles are separate platforms that share one runtime. A ROM is 48 KB (three 16 KB banks:
/// 32 KB of program and one bank of data) and grows when the program puts data into higher banks, which the Sega mapper
/// switches into the third slot. Neither console has a keyboard, so only games that play with the pad are offered.
/// </summary>
public static partial class Sega
{
    public const string SmsId = "sms";
    public const string GameGearId = "gamegear";
    public const string SmsNtsc = "sms-ntsc";
    public const string SmsPal = "sms-pal";
    public const string GameGearProfile = "gamegear";
    public const string TextTemplateId = "text-screen";

    internal const string Backend = "retro_gfx_sega.c";

    /// <summary>The 16 KB banks the program itself may fill; bank 2 and up hold data.</summary>
    public const int ProgramBytes = 0x8000;

    /// <summary>8 KB of work RAM starts at 0xC000; the stack grows down from 0xDFF0 and needs this much room.</summary>
    public const int StackBytes = 0x300;

    public static bool Includes(string? platformId) => platformId is SmsId or GameGearId;

    /// <summary>The portable games the Master System carries: its screen is the portable 256 x 192 frame.</summary>
    public static IReadOnlyList<string> SmsGames { get; } =
    [
        "cellar-chase", PortableGameTemplate.ArcadeBaseId, PortableGameTemplate.LedgeBaseId, PortableGameTemplate.CanyonBaseId,
        PortableGameTemplate.CryptBaseId, PortableGameTemplate.CometBaseId, PortableGameTemplate.DepotId,
        PortableGameTemplate.FlipId, PortableGameTemplate.TwentyOneId, PortableGameTemplate.ReelsId,
        PortableGameTemplate.BellrootId, PortableGameTemplate.FloodplainId, PortableGameTemplate.KilnId, PortableGameTemplate.GlassId,
    ];

    /// <summary>
    /// The games laid out for the Game Gear's 20 x 18 tiles. The others have a board or stage wider than 20 tiles.
    /// </summary>
    public static IReadOnlyList<string> GameGearGames { get; } =
    [
        PortableGameTemplate.CometBaseId, PortableGameTemplate.DepotId, PortableGameTemplate.FlipId,
        PortableGameTemplate.TwentyOneId, PortableGameTemplate.ReelsId, PortableGameTemplate.BellrootId,
        PortableGameTemplate.FloodplainId, PortableGameTemplate.GlassId,
    ];

    public static IReadOnlyList<string> Games(string platformId) => platformId == GameGearId ? GameGearGames : SmsGames;

    /// <summary>True for the templates a project of the platform can be made from.</summary>
    public static bool Offers(string platformId, string templateId) => templateId == TextTemplateId ||
        (PortableGameTemplate.IsGraphics(templateId) && Games(platformId).Contains(PortableGameTemplate.BaseId(templateId)));

    public static SourceRetroPlatform CreateMasterSystem() => Create(
        SmsId, "Sega Master System",
        "Games for the Sega Master System, built with Z88DK into a cartridge ROM and run in Mesen.",
        [
            Hardware(SmsNtsc, "Master System (NTSC)", "Zilog Z80A 3.58 MHz", 256, 192, "VDP 256 x 192: 8 x 8 tiles, 64 sprites, 2 palettes of 16 from 64 colours"),
            Hardware(SmsPal, "Master System (PAL)", "Zilog Z80A 3.55 MHz", 256, 192, "VDP 256 x 192: 8 x 8 tiles, 64 sprites, 2 palettes of 16 from 64 colours"),
        ]);

    public static SourceRetroPlatform CreateGameGear() => Create(
        GameGearId, "Sega Game Gear",
        "Games for the Sega Game Gear, built with Z88DK into a cartridge ROM and run in Mesen.",
        [Hardware(GameGearProfile, "Game Gear", "Zilog Z80A 3.58 MHz", 160, 144, "VDP 160 x 144: 8 x 8 tiles, 64 sprites, 2 palettes of 16 from 4096 colours")]);

    private static Module Create(string id, string name, string description, RetroHardwareSpec[] hardware)
    {
        var meta = new DescribedRetroPlatform(
            id, name, description,
            [new RetroPlatformVersion(id + "-cartridge", "Cartridge (no operating system)", hardware)],
            [new RetroProjectTemplate(TextTemplateId, "Text screen program", "A program in C that writes text and reads data from a ROM bank.", RetroSoftwareType.Desktop)],
            []);
        var profiles = hardware.Select(item => new TargetProfile(
            item.Id, item.DisplayName, MacArchitecture.Z80, item.Graphics!.Width, item.Graphics.Height, DisplayColorMode.Color, 4,
            TargetVerificationState.Candidate, graphicsBackendId: id, isFullScreen: true)
        { PlatformId = id }).ToArray();
        return new Module(meta, profiles, id == GameGearId);
    }

    private sealed class Module(DescribedRetroPlatform meta, IReadOnlyList<TargetProfile> profiles, bool gameGear)
        : SourceRetroPlatform(meta, profiles, Main)
    {
        private string ConsoleName => gameGear ? "Game Gear" : "Master System";

        private RetroPalette Palette => gameGear ? RetroPalette.GameGearGame : RetroPalette.MasterSystemGame;

        private readonly Lazy<PortableGameSupport> _portableGame = new(() => new(
            Backend, template => Sega.Offers(meta.Id, template), (files, game) => SegaProject.Add(files, game, meta.Id),
            new(UnrestrictedArt(SegaArt.DefaultColors(meta.Id)), SegaArt.PaletteFile, SegaArt.HeaderFile,
                text => SegaArt.Header(meta.Id, PaletteDocument.FromJson(text)),
                ReadWorkspacePalette: static text => UnrestrictedArt(PaletteDocument.FromJson(text).Colors),
                ValidateWorkshop: false, ValidateSprites: false)));

        public override ISourceBuildPlanner BuildPlanner { get; } = new BuildPlannerStrategy(gameGear);

        public override bool UsesCartridgeImage => true;

        public override PlatformSoundProfile SoundProfile { get; } = new(meta.DisplayName, ["sn76489"], "sn76489", ExportsGameSound: true);

        public override IReadOnlyList<SpriteEditorFormat> SpriteFormats =>
        [
            new(Id, $"{ConsoleName} sprite 8x8 (15 colours and clear)", 8, 8, 16, Palette),
            new(Id, $"{ConsoleName} metasprite 16x16 (four 8x8 sprites)", 16, 16, 16, Palette),
        ];

        public override IReadOnlyList<TileEditorFormat> TileFormats =>
        [
            new(Id, $"{ConsoleName} tiles 8x8 (16 colours)", 8, 8, 16, gameGear ? 20 : 32, gameGear ? 18 : 24, Palette),
        ];

        public override Func<string, IReadOnlyList<IndexedBitmap>, string> ExportTileArt => SegaTileExporters.TilesC;

        public override IReadOnlyList<PlatformPaletteMode> PaletteModes =>
        [
            new(null, (gameGear ? GameGearPalette : MasterSystemPalette).Value, ".cram",
                colors => PaletteCapabilities.ToSegaCramBytes(colors, Id),
                bytes => PaletteCapabilities.FromSegaCramBytes(bytes, Id)),
        ];

        internal override (PaletteCapabilities Value, string? Before)? DefaultPalette =>
            ((gameGear ? GameGearPalette : MasterSystemPalette).Value, "mda");

        internal override PlatformEditorSet EditorSet { get; } = new(Sprites: true, Tiles: true, Flow: false);

        internal override int? StaticAssetBudget => 16 * 1024;

        internal override SourceAssetOptions AssetOptions { get; } = new(
            ByteSizedAssets: true, CompactGenerator: true, JoystickBindings: true,
            Meshes: true, Animation: true, HexMaps: true,
            EntityScreen: (new(meta.Id, gameGear ? 160 : 256, gameGear ? 144 : 192), MegaDrive.ListPosition),
            WorkshopInput: new(ExtraFighterButtons: true, BindNonFighterController: true),
            FloodplainMapLimit: gameGear ? (8, 10) : null);

        internal override PortableGameSupport PortableGame => _portableGame.Value;

        internal override string BasicUnsupportedReason =>
            $"RetroBASIC has no {ConsoleName} console yet, and the {ConsoleName} has no keyboard.";

        internal override IReadOnlyList<string> SharedEmulatorIds => ["mesen"];

        protected override void AddProgramRuntime(Dictionary<string, string> files) => SegaProject.AddRuntime(files, Id);
    }

    private static readonly Lazy<PaletteCapabilities> MasterSystemPalette = new(() =>
        new(SmsId, "Sega Master System", PaletteKind.SelectableSubset, 2, 16, 64, false,
            "16 colours of 64 (2 bits per channel) for the background and the sprites; colour 0 is clear in a sprite."));

    private static readonly Lazy<PaletteCapabilities> GameGearPalette = new(() =>
        new(GameGearId, "Sega Game Gear", PaletteKind.CustomClut, 4, 16, 4096, false,
            "16 colours of 4096 (4 bits per channel) for the background and the sprites; colour 0 is clear in a sprite."));

    private static ClassicGamePalette UnrestrictedArt(IReadOnlyList<ClassicMacRgbColor> colors) =>
        new(colors, static (_, _) => { }, static (_, _, _) => []);

    private sealed class BuildPlannerStrategy(bool gameGear) : ISourceBuildPlanner
    {
        public string Plan(string profileId, string name, IReadOnlyList<string> sources, string projectDirectory,
            string repositoryRoot, Func<string, string?>? environment, List<string> missing,
            List<BuildFile> files, List<ToolCommand> steps, List<Action> post) =>
            PlanBuild(gameGear, name, sources, projectDirectory, repositoryRoot, environment, steps, missing, post);
    }

    private static RetroHardwareSpec Hardware(string id, string name, string cpu, int width, int height, string video) =>
        new(id, name, cpu, 8, video, new GraphicsProfile(width, height, 4, PaletteModel.Fixed, HardwareSprites: true, TileWidth: 8, TileHeight: 8),
            CanBuildAndRun: true,
            Notes: "8 KB work RAM, 16 KB video RAM; cartridge ROM with the Sega mapper. Builds with Z88DK and runs in Mesen.");

    public static string Main(string templateId, string projectName)
    {
        var title = new string(projectName.ToUpperInvariant().Where(c => char.IsAsciiLetterOrDigit(c) || c is ' ' or '-').ToArray());
        if (title.Length > 20)
        {
            title = title[..20];
        }

        return SourceTemplate.Render("sega_text_main.c", new Dictionary<string, string>(StringComparer.Ordinal)
        {
            ["TITLE"] = title,
        });
    }

    /// <summary>The data file of the text program: a ROM bank that is mapped in when it is needed.</summary>
    internal static string BankSource => SourceTemplate.Read("sega_text_bank.c");

    /// <summary>
    /// The build of a Sega profile: zcc makes the cartridge ROM, the post step checks the memory limits, sets the region
    /// byte of a Game Gear ROM and writes the chip image for an EPROM programmer. Returns the ROM path.
    /// </summary>
    private static string PlanBuild(
        bool gameGear, string name, IReadOnlyList<string> sources, string projectDirectory, string repositoryRoot,
        Func<string, string?>? environment, List<ToolCommand> steps, List<string> missing, List<Action> post)
    {
        var baseName = Path.Combine(projectDirectory, "build", name.ToLowerInvariant());
        var program = baseName + (gameGear ? ".gg" : ".sms");
        if (Z88dkToolchain.Locate(repositoryRoot, environment) is not { } z88dk)
        {
            missing.Add("Z88DK (extract it to .local-tools/z88dk or set Z88DK_HOME)");
            return program;
        }

        // appmake names the cartridge image after the output file: name.bin gives name.sms or name.gg.
        var graphics = sources.Any(path => Path.GetFileName(path) == Backend);
        var compile = z88dk.CreateBuild("sms", sources, baseName + ".bin", projectDirectory);
        steps.Add(compile with
        {
            Arguments =
            [
                compile.Arguments[0], .. gameGear ? new[] { "-subtype=gamegear" } : [], "--smslib",
                // zsdcc: the default compiler's code runs these games at a third of the speed.
                "-compiler=sdcc", "-SO3", "-m",
                // z88dk's stdio.h pulls in its graphics library, whose macros (draw, plot) clash with game code.
                "-D__GFX_H__",
                .. graphics ? new[] { "-DRETRO_GRAPHICS=1" } : [],
                .. compile.Arguments.Skip(2), "-create-app",
            ],
        });
        post.Add(() =>
        {
            CheckMemory(baseName);
            SegaCartridge.Finish(program, gameGear);
            SegaCartridge.WriteEprom(program, Path.Combine(projectDirectory, "build", "eprom"));
        });
        return program;
    }

    [GeneratedRegex(@"^(__\w+)\s*=\s*\$([0-9A-Fa-f]+)", RegexOptions.Multiline)]
    private static partial Regex MapSymbol();

    /// <summary>
    /// The linker does not check that the program fits its two ROM banks and that the variables leave room for the
    /// stack: the sizes of the linked parts and the map file say where they end.
    /// </summary>
    /// <param name="baseName">The build output path without extension (zcc writes name.bin, name_DATA.bin and name.map).</param>
    public static void CheckMemory(string baseName)
    {
        // The initial values of the variables follow the program in ROM.
        static long Length(string path) => File.Exists(path) ? new FileInfo(path).Length : 0;
        var rom = Length(baseName + ".bin") + Length(baseName + "_DATA.bin");
        if (rom > ProgramBytes)
        {
            throw new InvalidOperationException(
                $"The program is {rom} bytes; it must fit in 32 KB. Move constant data into a bank with #pragma constseg BANK_03.");
        }

        var symbols = new Dictionary<string, int>(StringComparer.Ordinal);
        foreach (Match match in MapSymbol().Matches(File.ReadAllText(baseName + ".map")))
        {
            symbols[match.Groups[1].Value] = int.Parse(match.Groups[2].Value, NumberStyles.HexNumber, CultureInfo.InvariantCulture);
        }

        var ramEnd = Math.Max(symbols.GetValueOrDefault("__BSS_END_tail"), symbols.GetValueOrDefault("__DATA_END_tail"));
        if (ramEnd > 0xDFF0 - StackBytes)
        {
            throw new InvalidOperationException(
                $"The variables end at 0x{ramEnd:X4}; with {StackBytes} bytes of stack they must end at 0x{0xDFF0 - StackBytes:X4} or below (8 KB of RAM).");
        }
    }
}
