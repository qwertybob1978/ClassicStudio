using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Data;
using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>
/// The Nintendo Entertainment System and Famicom: games in C, built with cc65 and ClassicStudio's own start-up code into
/// an iNES (NES 2.0) cartridge image and run in Mesen. The cartridge is mapper 1 (MMC1, SNROM board) with 32 KB of
/// PRG-ROM, 8 KB of CHR-RAM and 8 KB of PRG-RAM; there is no bank switching. The console has no keyboard, so only games
/// that play with a controller are offered and there are no applications.
/// </summary>
public static class Nes
{
    public const string Id = "nes";
    public const string Ntsc = "nes-ntsc";
    public const string Pal = "nes-pal";
    public const string TextTemplateId = "text-screen";

    private const string ResourcePrefix = "ClassicMacIde.Nes.";
    private const string Backend = "retro_gfx_nes.c";

    public static bool IsPal(string? profileId) => profileId == Pal;

    /// <summary>The portable games the console carries (all graphical: CHR tiles and hardware sprites).</summary>
    public static IReadOnlyList<string> Games { get; } =
    [
        "cellar-chase", PortableGameTemplate.ArcadeBaseId, PortableGameTemplate.LedgeBaseId, PortableGameTemplate.CanyonBaseId,
        PortableGameTemplate.CryptBaseId, PortableGameTemplate.CometBaseId, PortableGameTemplate.DepotId,
        PortableGameTemplate.FlipId, PortableGameTemplate.TwentyOneId, PortableGameTemplate.ReelsId,
        PortableGameTemplate.BellrootId, PortableGameTemplate.FloodplainId, PortableGameTemplate.KilnId, PortableGameTemplate.GlassId,
    ];

    /// <summary>True for the templates a NES project can be made from.</summary>
    public static bool Offers(string templateId) => templateId == TextTemplateId ||
        (PortableGameTemplate.IsGraphics(templateId) && Games.Contains(PortableGameTemplate.BaseId(templateId)));

    public static SourceRetroPlatform Create()
    {
        var ntsc = Hardware(Ntsc, "NES / Famicom (NTSC)", "Ricoh 2A03 1.79 MHz");
        var pal = Hardware(Pal, "NES (PAL)", "Ricoh 2A07 1.66 MHz");
        var meta = new DescribedRetroPlatform(
            Id, "Nintendo NES",
            "Games for the Nintendo Entertainment System and Famicom, built with cc65 into an iNES cartridge image and run in Mesen.",
            [new RetroPlatformVersion("nes-cartridge", "Cartridge (mapper 1, no operating system)", [ntsc, pal])],
            [new RetroProjectTemplate(TextTemplateId, "Text screen program", "A program in C that writes text on the background layer.", RetroSoftwareType.Desktop)],
            []);
        var profiles = new[] { ntsc, pal }.Select(hardware => new TargetProfile(
            hardware.Id, hardware.DisplayName, MacArchitecture.Mos6502, 256, 240, DisplayColorMode.Color, 2,
            TargetVerificationState.Candidate, graphicsBackendId: Id, isFullScreen: true)
        { PlatformId = Id }).ToArray();
        return new Module(meta, profiles);
    }

    private sealed class Module(DescribedRetroPlatform meta, IReadOnlyList<TargetProfile> profiles)
        : SourceRetroPlatform(meta, profiles, Main)
    {
        public override ISourceBuildPlanner BuildPlanner { get; } = new BuildPlannerStrategy();

        public override bool UsesCartridgeImage => true;

        public override PlatformSoundProfile SoundProfile { get; } = new("Nintendo NES", ["nesapu"], "nesapu", ExportsGameSound: true);

        public override IReadOnlyList<SpriteEditorFormat> SpriteFormats => ArtFormats.Sprites;

        public override IReadOnlyList<TileEditorFormat> TileFormats => ArtFormats.Tiles;

        public override Func<string, IReadOnlyList<IndexedBitmap>, string> ExportTileArt => NesSpriteExporters.TilesC;

        internal override (PaletteCapabilities Value, string? Before)? DefaultPalette => (PpuPalette.Value, "sms");

        internal override PlatformEditorSet EditorSet { get; } = new(Sprites: true, Tiles: true, Flow: false);

        internal override int? StaticAssetBudget => 16 * 1024;

        internal override SourceAssetOptions AssetOptions { get; } = new(
            ByteSizedAssets: true, CompactGenerator: true, JoystickBindings: true,
            Meshes: true, Animation: true, HexMaps: true, EntityScreen: (new(Nes.Id, 256, 192), "sms"),
            WorkshopInput: new(ExtraFighterButtons: true, BindNonFighterController: true));

        internal override PortableGameSupport PortableGame { get; } = new(
            Backend, Offers, NesProject.Add, new(GamePalette(NesArt.DefaultData(string.Empty)),
                NesArt.PaletteFile, NesArt.HeaderFile, static text => NesArt.Header(DataSet.FromJson(text)),
                ReadWorkspacePalette: static text => GamePalette(DataSet.FromJson(text)),
                PaletteEditor: EditorIds.Data, ValidateWorkshop: false));

        internal override string BasicUnsupportedReason => "RetroBASIC has no NES console yet, and the NES has no keyboard.";

        internal override IReadOnlyList<string> SharedEmulatorIds => ["mesen"];

        protected override void AddProgramRuntime(Dictionary<string, string> files) => NesProject.AddRuntime(files);
    }

    private static readonly Lazy<PaletteCapabilities> PpuPalette = new(() =>
        new(Id, "Nintendo NES (2C02)", PaletteKind.Fixed, 2, 16, 64, false,
            "A fixed set of 64 colours; four palettes of three colours plus black are chosen per game in nes.cmdata (Data editor), and every 8 x 8 tile takes one of them."));

    private static ClassicGamePalette GamePalette(DataSet data) => new(
        NesArt.Shown(NesArt.Parse(data).Colours),
        (bitmap, _) => NesArt.Reduce(data, bitmap),
        (name, bitmap, _) => NesArt.Problems(data, name, bitmap));

    private static class ArtFormats
    {
        internal static IReadOnlyList<SpriteEditorFormat> Sprites { get; } =
        [
            new(Id, "NES sprite 8x8 (3 colours and clear)", 8, 8, 16, RetroPalette.NesGame),
            new(Id, "NES metasprite 16x16 (four 8x8 sprites)", 16, 16, 16, RetroPalette.NesGame),
        ];

        internal static IReadOnlyList<TileEditorFormat> Tiles { get; } =
        [
            new(Id, "NES pattern tiles 8x8 (3 colours and background)", 8, 8, 16, 32, 30, RetroPalette.NesGame),
        ];
    }

    private sealed class BuildPlannerStrategy : ISourceBuildPlanner
    {
        public string Plan(string profileId, string name, IReadOnlyList<string> sources, string projectDirectory,
            string repositoryRoot, Func<string, string?>? environment, List<string> missing,
            List<BuildFile> files, List<ToolCommand> steps, List<Action> post) =>
            PlanBuild(profileId, name, sources, projectDirectory, repositoryRoot, environment, files, steps, missing, post);
    }

    private static RetroHardwareSpec Hardware(string id, string name, string cpu) =>
        new(id, name, cpu, 10, "PPU 256 x 240: 8 x 8 tiles, 64 sprites, 4 palettes of 3 colours",
            new GraphicsProfile(256, 240, 2, PaletteModel.Fixed, HardwareSprites: true, TileWidth: 8, TileHeight: 8),
            CanBuildAndRun: true,
            Notes: "2 KB internal RAM and 8 KB cartridge RAM; 32 KB PRG-ROM, 8 KB CHR-RAM (MMC1). Builds with cc65 and runs in Mesen.");

    public static string Main(string templateId, string projectName)
    {
        var title = new string(projectName.ToUpperInvariant().Where(c => char.IsAsciiLetterOrDigit(c) || c is ' ' or '-').ToArray());
        if (title.Length > 28)
        {
            title = title[..28];
        }

        return $$"""
            /* {{title}} - a text program for the NES. The background layer is used as a 32 x 24 text screen. */
            #include "retro_gfx.h"

            int main(void)
            {
                retro_gfx_open("{{title}}");
                retro_gfx_text(2, 2, RETRO_YELLOW, "HELLO FROM");
                retro_gfx_text(2, 4, RETRO_WHITE, "{{title}}");
                retro_gfx_text(2, 7, RETRO_WHITE, "PRESS A");
                while (retro_gfx_poll_key() != ' ') retro_gfx_present();
                retro_gfx_text(2, 9, RETRO_WHITE, "THANK YOU");
                for (;;) retro_gfx_present();
            }
            """;
    }

    /// <summary>An embedded NES build file (the start-up code and the linker configuration).</summary>
    internal static string Resource(string name)
    {
        using var stream = typeof(Nes).Assembly.GetManifestResourceStream(ResourcePrefix + name)
            ?? throw new InvalidOperationException($"Missing NES resource '{name}'.");
        using var reader = new StreamReader(stream);
        return reader.ReadToEnd().ReplaceLineEndings("\n");
    }

    /// <summary>
    /// The build of a NES profile: start-up code and linker configuration are written to <c>build/</c>, cl65 makes the
    /// cartridge image, and the chip image for an EPROM programmer is written next to it. Returns the .nes path.
    /// </summary>
    private static string PlanBuild(
        string profileId, string name, IReadOnlyList<string> sources, string projectDirectory, string repositoryRoot,
        Func<string, string?>? environment, List<BuildFile> files, List<ToolCommand> steps, List<string> missing, List<Action> post)
    {
        var buildDirectory = Path.Combine(projectDirectory, "build");
        var program = Path.Combine(buildDirectory, name.ToLowerInvariant() + ".nes");
        if (Cc65Toolchain.Locate(repositoryRoot, environment) is not { } cc65)
        {
            missing.Add("cc65 (extract it to .local-tools/cc65 or set CC65_HOME)");
            return program;
        }

        var startup = Path.Combine(buildDirectory, "nes_crt0.s");
        var config = Path.Combine(buildDirectory, "nes.cfg");
        files.Add(new BuildFile(startup, Resource("nes_crt0.s").Replace("NES_TIMING  ", IsPal(profileId) ? "1 " : "0 ", StringComparison.Ordinal)));
        files.Add(new BuildFile(config, Resource("nes.cfg")));
        var build = cc65.CreateBuild(Id, [startup, .. sources], program, projectDirectory);
        string[] extra = ["-C", config, "-m", Path.ChangeExtension(program, ".map"), .. IsPal(profileId) ? new[] { "-DNES_PAL=1" } : []];
        var graphics = sources.Any(path => Path.GetFileName(path) == Backend);
        // Full optimisation: the games are bound by the 1.8 MHz CPU.
        steps.Add(build with
        {
            Arguments = [.. build.Arguments.Take(2), .. extra, .. graphics ? new[] { "-DRETRO_GRAPHICS=1" } : [],
            .. build.Arguments.Skip(2).Select(argument => argument == "-O" ? "-Oirs" : argument)]
        });
        post.Add(() => NesCartridge.WriteEprom(program, Path.Combine(buildDirectory, "eprom")));
        return program;
    }
}
