using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>
/// The Atari Lynx: games in C, built with cc65's <c>lynx</c> target into an <c>.lnx</c> cartridge image and run in the
/// Handy emulator (the libretro core inside RetroArch), which needs no boot ROM. The console has a 160 x 102 screen with
/// 16 of 4096 colours, a direction pad, buttons A and B, two Option buttons and Pause, and no keyboard, so only games
/// that play with those are offered and there are no applications.
/// </summary>
public static class Lynx
{
    public const string Id = "lynx";
    public const string Console = Id;
    public const string TextTemplateId = "text-screen";

    internal const string Backend = "retro_gfx_lynx.c";
    internal const string EmulatorCoreFile = "handy_libretro.dll";

    internal static RetroArchCore EmulatorCore { get; } = new(Id, "retroarch-handy", "Handy (RetroArch)", EmulatorCoreFile);

    /// <summary>The portable games the console carries, each with its own view of the 256 x 192 playfield.</summary>
    public static IReadOnlyList<string> Games { get; } =
    [
        "cellar-chase", PortableGameTemplate.ArcadeBaseId, PortableGameTemplate.LedgeBaseId, PortableGameTemplate.CanyonBaseId,
        PortableGameTemplate.CryptBaseId, PortableGameTemplate.CometBaseId, PortableGameTemplate.DepotId,
        PortableGameTemplate.FlipId, PortableGameTemplate.TwentyOneId, PortableGameTemplate.ReelsId,
    ];

    /// <summary>True for the templates a Lynx project can be made from.</summary>
    public static bool Offers(string templateId) => templateId == TextTemplateId ||
        (PortableGameTemplate.IsGraphics(templateId) && Games.Contains(PortableGameTemplate.BaseId(templateId)));

    public static SourceRetroPlatform Create()
    {
        var hardware = new RetroHardwareSpec(Console, "Atari Lynx", "WDC 65SC02 4 MHz", 64, "LCD 160 x 102: 16 of 4096 colours, Suzy sprite engine",
            new GraphicsProfile(160, 102, 4, PaletteModel.Clut, HardwareSprites: true, TileWidth: 8, TileHeight: 8),
            CanBuildAndRun: true,
            Notes: "64 KB RAM, programs load from the cartridge; 4 sound channels. Builds with cc65 and runs in Handy (RetroArch).");
        var meta = new DescribedRetroPlatform(
            Id, "Atari Lynx",
            "Games for the Atari Lynx handheld, built with cc65 into an .lnx cartridge image and run in Handy.",
            [new RetroPlatformVersion("lynx-cartridge", "Cartridge (no operating system)", [hardware])],
            [new RetroProjectTemplate(TextTemplateId, "Text screen program", "A program in C that writes text on the LCD.", RetroSoftwareType.Desktop)],
            []);
        var profile = new TargetProfile(
            hardware.Id, hardware.DisplayName, MacArchitecture.Mos6502, 160, 102, DisplayColorMode.Color, 4,
            TargetVerificationState.Candidate, graphicsBackendId: Id, isFullScreen: true)
        { PlatformId = Id };
        return new Module(meta, [profile]);
    }

    private sealed class Module(DescribedRetroPlatform meta, IReadOnlyList<TargetProfile> profiles)
        : SourceRetroPlatform(meta, profiles, Main)
    {
        public override ISourceBuildPlanner BuildPlanner { get; } = new BuildPlannerStrategy();

        public override bool UsesCartridgeImage => true;

        public override PlatformSoundProfile SoundProfile { get; } = new("Atari Lynx", ["mikey"], "mikey", ExportsGameSound: true);

        public override IReadOnlyList<SpriteEditorFormat> SpriteFormats => ArtFormats.Sprites;

        public override IReadOnlyList<TileEditorFormat> TileFormats => ArtFormats.Tiles;

        public override Func<string, IReadOnlyList<IndexedBitmap>, string> ExportTileArt => LynxSpriteExporters.SpritesC;

        internal override (PaletteCapabilities Value, string? Before)? DefaultPalette => (MikeyPalette.Value, "mda");

        internal override PlatformEditorSet EditorSet { get; } = new(Sprites: true, Tiles: true, Flow: false);

        internal override int? StaticAssetBudget => 8 * 1024;

        internal override SourceAssetOptions AssetOptions { get; } = new(
            ByteSizedAssets: true, CompactGenerator: true, JoystickBindings: true,
            Meshes: true, Animation: true, HexMaps: true, EntityScreen: (new(Lynx.Id, 256, 192), "megadrive"));

        internal override PortableGameSupport PortableGame { get; } = new(
            Backend, Offers, LynxProject.Add, new(new(LynxArt.DefaultColors, static (_, _) => { }, static (_, _, _) => []),
                LynxArt.PaletteFile, LynxArt.HeaderFile, static text => LynxArt.Header(PaletteDocument.FromJson(text))));

        internal override string BasicUnsupportedReason =>
            "RetroBASIC has no Atari Lynx console yet, and the Lynx has no keyboard.";

        internal override (RetroArchCore Value, string? Before)? RetroArch => (EmulatorCore, "blastem");

        internal override IReadOnlyList<ToolDirectoryDefinition> ToolDefinitions =>
        [
            ToolDirectoryCatalog.Exe("retroarch", "RetroArch with the Handy core", "Atari Lynx",
                @"Folder with retroarch.exe and cores\handy_libretro.dll (the Lynx emulator; no boot ROM needed).",
                "RETROARCH", ["retroarch.exe"], root => ToolDirectoryCatalog.NonEmpty(ToolDirectoryCatalog.Local(root, "retroarch"))),
        ];

        internal override string ToolDefinitionsBefore => "sgdk";

        protected override void AddProgramRuntime(Dictionary<string, string> files) => LynxProject.AddRuntime(files);
    }

    private static readonly Lazy<PaletteCapabilities> MikeyPalette = new(() =>
        new(LynxArt.ModeId, "Atari Lynx (Mikey)", PaletteKind.CustomClut, 4, 16, 4096, true,
            "16 of 4096 colours (4 bits per channel); the games' 16 logical colours, kept in palette.cmspal."));

    private static class ArtFormats
    {
        internal static IReadOnlyList<SpriteEditorFormat> Sprites { get; } =
        [
            new(Id, "Lynx Suzy sprite 8x8 (15 colours and clear)", 8, 8, 16, RetroPalette.LynxGame),
            new(Id, "Lynx Suzy sprite 16x16 (15 colours and clear)", 16, 16, 16, RetroPalette.LynxGame),
        ];

        internal static IReadOnlyList<TileEditorFormat> Tiles { get; } =
        [
            new(Id, "Lynx tiles 8x8 (15 colours and clear)", 8, 8, 16, 32, 24, RetroPalette.LynxGame),
        ];
    }

    private sealed class BuildPlannerStrategy : ISourceBuildPlanner
    {
        public string Plan(string profileId, string name, IReadOnlyList<string> sources, string projectDirectory,
            string repositoryRoot, Func<string, string?>? environment, List<string> missing,
            List<BuildFile> files, List<ToolCommand> steps, List<Action> post) =>
            PlanBuild(name, sources, projectDirectory, repositoryRoot, environment, steps, missing, post);
    }

    public static string Main(string templateId, string projectName)
    {
        var title = new string(projectName.ToUpperInvariant().Where(c => char.IsAsciiLetterOrDigit(c) || c is ' ' or '-').ToArray());
        if (title.Length > 28)
        {
            title = title[..28];
        }

        return $$"""
            /* {{title}} - a text program for the Atari Lynx. The screen shows 17 lines of 32 characters. */
            #include "retro_gfx.h"

            int main(void)
            {
                retro_gfx_open("{{title}}");
                retro_gfx_text(2, 2, RETRO_YELLOW, "HELLO FROM");
                retro_gfx_text(2, 3, RETRO_WHITE, "{{title}}");
                retro_gfx_text(2, 6, RETRO_WHITE, "PRESS A");
                while (retro_gfx_poll_key() != ' ') retro_gfx_present();
                retro_gfx_text(2, 8, RETRO_LIGHT_GREEN, "THANK YOU");
                for (;;) retro_gfx_present();
            }
            """;
    }

    /// <summary>
    /// The build of the console profile: cl65 links the <c>.lnx</c> image with cc65's own cartridge header and boot
    /// loader, and the image for a flash cartridge or EPROM is written next to it. Returns the <c>.lnx</c> path.
    /// </summary>
    private static string PlanBuild(
        string name, IReadOnlyList<string> sources, string projectDirectory, string repositoryRoot,
        Func<string, string?>? environment, List<ToolCommand> steps, List<string> missing, List<Action> post)
    {
        var buildDirectory = Path.Combine(projectDirectory, "build");
        var program = Path.Combine(buildDirectory, name.ToLowerInvariant() + ".lnx");
        if (Cc65Toolchain.Locate(repositoryRoot, environment) is not { } cc65)
        {
            missing.Add("cc65 (extract it to .local-tools/cc65 or set CC65_HOME)");
            return program;
        }

        var graphics = sources.Any(path => Path.GetFileName(path) == Backend);
        var build = cc65.CreateBuild(Id, sources, program, projectDirectory);
        // Optimised for speed, without inlining (-Oi): cc65 2.19 then emits a branch that is out of range.
        steps.Add(build with
        {
            Arguments = [.. build.Arguments.Take(2), "-m", Path.ChangeExtension(program, ".map"),
            .. graphics ? new[] { "-DRETRO_GRAPHICS=1" } : [],
            .. build.Arguments.Skip(2).Select(argument => argument == "-O" ? "-Ors" : argument)]
        });
        post.Add(() => LynxCartridge.WriteRom(program, Path.Combine(buildDirectory, "eprom")));
        return program;
    }
}
