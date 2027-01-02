using System.Text;
using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Common;
using ClassicMacIde.Core.Generation;
using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>
/// MSX1 and MSX2: one platform with two machines, each as a cartridge (.rom) build and as an MSX-DOS program (.com on a
/// .dsk). Built with Z88DK (zsdcc); the programs talk to the VDP, PSG and keyboard matrix directly
/// (<c>retro_msx.h</c>), so they need no BASIC and run on the free C-BIOS.
/// </summary>
public static class Msx
{
    public const string Id = "msx";

    public const string Msx1Rom = "msx1";
    public const string Msx1Disk = "msx1-disk";
    public const string Msx2Rom = "msx2";
    public const string Msx2Disk = "msx2-disk";

    public const string TextTemplateId = "text-screen";

    /// <summary>True for a profile that builds an MSX2 (V9938) program.</summary>
    public static bool IsMsx2(string? profileId) => profileId is Msx2Rom or Msx2Disk;

    /// <summary>True for a profile that builds an MSX-DOS program for a floppy instead of a cartridge.</summary>
    public static bool IsDisk(string? profileId) => profileId is Msx1Disk or Msx2Disk;

    /// <summary>
    /// The largest program a plain (mapperless) cartridge holds: two 16 KB pages at $4000 and $8000. Larger games are
    /// offered for the MSX-DOS profiles only.
    /// </summary>
    public const int CartridgeLimit = 32 * 1024;

    public static SourceRetroPlatform Create()
    {
        var rom1 = Hardware(Msx1Rom, "MSX1 (cartridge)", "Zilog Z80A 3.58 MHz", 16, "TMS9918A 256 x 192, 15 colours",
            "Builds a 16/32 KB cartridge ROM; needs 16 KB RAM.");
        var disk1 = Hardware(Msx1Disk, "MSX1 (MSX-DOS disk)", "Zilog Z80A 3.58 MHz", 64, "TMS9918A 256 x 192, 15 colours",
            "Builds a .com program and a 720 KB .dsk; needs 64 KB RAM, a disk drive and your own MSX-DOS.");
        var rom2 = Hardware(Msx2Rom, "MSX2 (cartridge)", "Zilog Z80A 3.58 MHz", 64, "V9938 256 x 192, 16 colours from 512",
            "Builds a 16/32 KB cartridge ROM for the V9938.");
        var disk2 = Hardware(Msx2Disk, "MSX2 (MSX-DOS disk)", "Zilog Z80A 3.58 MHz", 128, "V9938 256 x 192, 16 colours from 512",
            "Builds a .com program and a 720 KB .dsk; needs your own MSX-DOS.");
        var version = new RetroPlatformVersion("msx", "MSX BIOS (C-BIOS or your machine's)", [rom1, disk1, rom2, disk2]);
        var meta = new DescribedRetroPlatform(
            Id, "MSX1 / MSX2",
            "Games and programs for MSX1 and MSX2 computers, built with Z88DK into a cartridge ROM or an MSX-DOS disk and run in openMSX.",
            [version],
            [
                new RetroProjectTemplate(TextTemplateId, "Text screen program", "A 40-column text program in C.", RetroSoftwareType.Desktop),
                new RetroProjectTemplate("portable-puzzle", "Switchboard puzzle", "A turn-based grid puzzle on the 40-column screen.", RetroSoftwareType.Game),
                PortableGameTemplate.Harbor,
                PortableGameTemplate.Watershed,
                PortableGameTemplate.Touchline,
                PortableGameTemplate.Depot,
                PortableGameTemplate.Hcm,
                .. PortableGameTemplate.TableGames,
            ],
            []);
        var profiles = version.Hardware.Select(hardware => new TargetProfile(
            hardware.Id, hardware.DisplayName, MacArchitecture.Z80, 256, 192, DisplayColorMode.Color, 4,
            TargetVerificationState.Candidate, graphicsBackendId: Id, isFullScreen: true)
        { PlatformId = Id }).ToArray();
        return new Module(meta, profiles);
    }

    private static RetroHardwareSpec Hardware(string id, string name, string cpu, int ram, string video, string notes) =>
        new(id, name, cpu, ram, video, new GraphicsProfile(256, 192, 4, PaletteModel.Fixed, HardwareSprites: true, TileWidth: 8, TileHeight: 8),
            CanBuildAndRun: true, Notes: notes + " Runs in openMSX.");

    /// <summary>
    /// The build of an MSX profile: a cartridge ROM, or an MSX-DOS .com plus a bootable-by-AUTOEXEC .dsk. The emulator
    /// gets the cartridge, or the disk image of a disk profile.
    /// </summary>
    private static string PlanBuild(SourceBuildPlan.BuildRequest request, SourceBuildPlan.BuildActions actions)
    {
        var (profileId, name, graphics) = (request.ProfileId, request.Name, request.Graphics);
        var baseName = Path.Combine(request.BuildDirectory, name.ToLowerInvariant());
        var disk = IsDisk(profileId);
        var program = baseName + (disk ? ".com" : ".rom");
        if (Z88dkToolchain.Locate(request.RepositoryRoot, request.Environment) is not { } z88dk)
        {
            actions.Missing.Add("Z88DK (extract it to .local-tools/z88dk or set Z88DK_HOME)");
            return program;
        }

        // appmake names the cartridge image after the output file: name.bin gives name.rom.
        var output = disk ? program : baseName + ".bin";
        var compile = z88dk.CreateBuild("msx", request.Sources, output, request.ProjectDirectory, graphics);
        List<string> arguments =
        [
            compile.Arguments[0], disk ? "-subtype=msxdos" : "-subtype=rom", "-compiler=sdcc",
            // z88dk's stdio.h pulls in its graphics library, whose macros (draw, plot) clash with game code.
            "-D__GFX_H__",
            .. IsMsx2(profileId) ? new[] { "-DRETRO_MSX2=1" } : [],
            // zsdcc fails with an internal error in its constant propagation on the text edition of Touchline
            // Football; without common subexpression elimination it compiles. Text programs have ROM space to spare.
            .. graphics ? Array.Empty<string>() : ["-Cs--nogcse"],
            .. compile.Arguments.Skip(1),
            .. disk ? Array.Empty<string>() : ["-create-app"],
        ];
        actions.Steps.Add(compile with { Arguments = arguments });
        if (!disk)
        {
            return program;
        }

        var image = baseName + ".dsk";
        var systemFolder = request.Settings(MsxDisk.SystemFilesVariable);
        actions.Post.Add(() => File.WriteAllBytes(image,
            MsxDisk.Create(name, File.ReadAllBytes(program), systemFiles: MsxDisk.ReadSystemFiles(systemFolder))));
        // C-BIOS has no disk ROM: a disk program needs an openMSX machine with the owner's firmware.
        actions.RunPath = image;
        actions.NoRunner = string.IsNullOrWhiteSpace(request.Settings("OPENMSX_MACHINE"));
        return program;
    }

    /// <summary>The hardware headers of the text-mode applications (spreadsheet, word processor).</summary>
    internal static Dictionary<string, string> TerminalHeaders() =>
        PortableGameTemplate.Resources("retro_msx.h", "retro_msx_text.h", "retro_msx_keys.h", "retro_hgr_font.h");

    // The starter used the C# checkout line ending inside its raw literal.
    private const string StarterLineEnding = """


        """;

    public static string Main(string templateId, string projectName)
    {
        var title = new string(projectName.ToUpperInvariant().Where(c => char.IsAsciiLetterOrDigit(c) || c is ' ' or '-').ToArray());
        if (title.Length > 36)
        {
            title = title[..36];
        }

        const string name = "ClassicMacIde.Platforms.Source.MsxRuntime.msx_main.c";
        using var stream = EmbeddedSource.Open(typeof(Msx).Assembly, name);
        using var reader = new StreamReader(stream, Encoding.UTF8, detectEncodingFromByteOrderMarks: false);
        var text = reader.ReadToEnd();
        return StrictTemplate.Render(name, text[..^1].ReplaceLineEndings(StarterLineEnding),
            new Dictionary<string, string>(StringComparer.Ordinal) { ["TITLE"] = title });
    }

    private static readonly SpriteEditorFormat[] ArtSprites =
    [
        new(Id, "MSX1 sprite 16x16 (1 colour, TMS9918)", 16, 16, 16, RetroPalette.Tms9918),
        new(Id, "MSX2 sprite 16x16 (colour per line)", 16, 16, 16, RetroPalette.Msx2Game),
        new(Id, "MSX1 tile 8x8 (screen 2, 2 colours per row)", 8, 8, 16, RetroPalette.Tms9918),
        new(Id, "MSX2 tile 8x8 (screen 5)", 8, 8, 16, RetroPalette.Msx2Game),
    ];

    private static readonly TileEditorFormat[] ArtTiles =
    [
        new(Id, "MSX1 screen 2 tiles 8x8 (2 colours per row)", 8, 8, 16, 32, 24, RetroPalette.Tms9918),
        new(Id, "MSX2 screen 5 tiles 8x8", 8, 8, 16, 32, 24, RetroPalette.Msx2Game),
    ];

    private sealed class Module(DescribedRetroPlatform meta, IReadOnlyList<TargetProfile> profiles)
        : SourceRetroPlatform(meta, profiles, Main)
    {
        public override PlatformSoundProfile SoundProfile { get; } =
            new("MSX", ["msxpsg"], "msxpsg", ExportsGameSound: true) { ExportFormats = ["Psg", "GameSound"] };

        internal override PlatformEditorSet EditorSet { get; } = new(Sprites: true, Tiles: true, Flow: true);

        internal override int? StaticAssetBudget => 8 * 1024;

        internal override SourceAssetOptions AssetOptions { get; } = new(
            ByteSizedAssets: true, CompactGenerator: true, JoystickBindings: true, Meshes: true, Animation: true, HexMaps: true,
            EntityScreen: (new(Msx.Id, 256, 192), null))
        {
            PalTicks = true,
            PortabilityListedBefore = "archimedes",
        };

        internal override (PaletteCapabilities Value, string? Before)? DefaultPalette =>
            (new(Msx.Id, "MSX1 / MSX2", PaletteKind.Fixed, 3, 16, 16, false,
                "The runtime uses the fixed TMS9918A colours (MSX1) or its own 16-colour screen 5 palette (MSX2)."), "mda");

        public override IReadOnlyList<SpriteEditorFormat> SpriteFormats => ArtSprites;

        public override IReadOnlyList<TileEditorFormat> TileFormats => ArtTiles;

        public override string? ExportArt(string format, string name, IReadOnlyList<IndexedBitmap> bitmaps, bool tiles)
        {
            var msx2 = format.StartsWith("MSX2", StringComparison.Ordinal);
            return !tiles && format.Contains("sprite 16x16", StringComparison.Ordinal)
                ? MsxSpriteExporters.SpriteC(name, bitmaps[0], msx2)
                : MsxSpriteExporters.TilesC(name, bitmaps, msx2);
        }

        internal override string GraphicsBackendFile => "retro_gfx_msx.c";

        internal override string TextBackendFile => "retro_game_msx.c";

        // HCM with graphics overflows the Z80's 64 KB address space with Z88DK (checked on every MSX profile).
        internal override bool LeavesOut(string gameId, bool graphics) => graphics && gameId == PortableGameTemplate.HcmId;

        internal override bool HasPlainSourceProjects => true;

        internal override BasicTargetSupport BasicTarget { get; } =
            new("msx", [Msx.Id], ["sound", "timer"], "MSX", RetroMachines.PetId);

        internal override IEnumerable<KeyValuePair<string, string>> BasicConsoleFiles => PortableGameTemplate.MsxTextRuntime()
            .Where(file => file.Key is "retro_msx.h" or "retro_msx_keys.h" or "retro_msx_text.h" or "retro_hgr_font.h");

        // The text programs that are not games carry the text runtime.
        protected override void AddProgramRuntime(Dictionary<string, string> files)
        {
            foreach (var (fileName, content) in PortableGameTemplate.MsxTextRuntime())
            {
                files[fileName] = content;
            }
        }

        internal override DiskSupport Disk { get; } = new(
            ProjectDiskImage.Msx720, ".com",
            static (medium, _, name, data) => MsxDisk.Create(name, data, medium != ProjectDiskImage.Msx360,
                MsxDisk.ReadSystemFiles(ToolDirectories.Environment(MsxDisk.SystemFilesVariable))),
            "Load the `.rom` as a cartridge in an MSX emulator or flash cartridge.")
        { Choices = [ProjectDiskImage.Msx720, ProjectDiskImage.Msx360] };

        internal override ApplicationExamples Examples { get; } = new(
            "A WordStar-style word processor on the 40-column MSX screen, saving to the MSX-DOS disk.",
            Msx2Disk, "archimedes", static (files, _) =>
            {
                files["main.c"] = WordProcessorTemplate.Read("wp_cpm_main.c");
                files["wp_config.h"] = WordProcessorTemplate.Config("#define WP_CAPACITY 8000");
                foreach (var (name, content) in TerminalHeaders())
                {
                    files[name] = content;
                }
            },
            SpreadsheetDescription: "A working spreadsheet on the 40-column MSX screen with VisiCalc-style slash commands, saving to the MSX-DOS disk.",
            SpreadsheetTerminal: "ss_term_msx.c",
            OffersWordProcessor: IsDisk);

        internal override bool OffersSpreadsheet(string hardwareId) => IsDisk(hardwareId);

        internal override void AddSpreadsheetRuntime(Dictionary<string, string> files)
        {
            foreach (var (name, content) in TerminalHeaders())
            {
                files[name] = content;
            }
        }

        public override string SecondImagePrefix => "msx1";

        // Only what the machine can load: a cartridge build also leaves intermediate files.
        public override IReadOnlyList<(string Name, byte[] Data)> SelectPublishedFiles(
            string program, string slug, IReadOnlyList<(string Name, byte[] Data)> files) =>
            program.EndsWith(".rom", StringComparison.OrdinalIgnoreCase) ? [(slug + ".rom", File.ReadAllBytes(program))] : files;

        internal override Func<SourceBuildPlan.BuildRequest, SourceBuildPlan.BuildActions, string> PlanProgram =>
            PlanBuild;
    }
}
