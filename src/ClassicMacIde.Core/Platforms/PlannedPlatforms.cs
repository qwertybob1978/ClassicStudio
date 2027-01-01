using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Platforms;

/// <summary>
/// A platform module that describes a machine for the wizard and the asset editors but has no
/// build, run or visual designer yet (Commodore Amiga, C64, Apple II). Selecting one creates no project
/// until its toolchain module lands; the descriptors already drive the editors' graphics profiles.
/// </summary>
public sealed class DescribedRetroPlatform : IRetroPlatform
{
    private readonly IReadOnlyList<RetroProjectTemplate> _templates;

    public DescribedRetroPlatform(
        string id,
        string displayName,
        string description,
        IReadOnlyList<RetroPlatformVersion> versions,
        IReadOnlyList<RetroProjectTemplate> templates,
        IReadOnlyList<string> supportedEditors,
        string? kernelLayer = null)
    {
        Id = id;
        DisplayName = displayName;
        Description = description;
        Versions = versions;
        _templates = templates;
        SupportedEditors = supportedEditors;
        KernelLayer = kernelLayer;
    }

    public string Id { get; }

    public string DisplayName { get; }

    public string Description { get; }

    public string? KernelLayer { get; }

    public IReadOnlyList<RetroPlatformVersion> Versions { get; }

    public IReadOnlyList<string> SupportedEditors { get; }

    public IReadOnlyList<RetroSoftwareType> GetSoftwareTypes(RetroHardwareSpec hardware) =>
        _templates.Select(template => template.SoftwareType).Distinct().ToArray();

    public IReadOnlyList<RetroProjectTemplate> GetTemplates(
        RetroPlatformVersion version, RetroHardwareSpec hardware, RetroSoftwareType softwareType) =>
        [.. _templates.Where(template => template.SoftwareType == softwareType &&
            (template.Id != "sprite-game" || !Source.Petwin.C128Native.IsNative(hardware.Id))),
         .. softwareType == RetroSoftwareType.Game
            ? new[] { Source.PortableGameTemplate.CryptDelve, Source.PortableGameTemplate.PongDuel }
                .Concat(Source.WorkshopGameAssets.TextTemplates)
                .Concat(Source.PortableGameTemplate.GraphicsTemplatesFor(Id, hardware.Id)) : []];

    /// <summary>Commodore Amiga: OCS/ECS A500 and AGA A1200 under AmigaOS (Cloanto's Amiga Forever licence for ROMs).</summary>
    public static DescribedRetroPlatform CreateAmiga() => new(
        "amiga",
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
                    Source.AmigaWorkbench.A500, "Amiga 500, Workbench window", "Motorola 68000 7 MHz", 512,
                    "Window on the 640x256 Workbench screen, its 4 colors (Kickstart 1.3)",
                    new GraphicsProfile(640, 256, 2, PaletteModel.Clut, HardwareSprites: false, TileWidth: 16, TileHeight: 16),
                    CanBuildAndRun: true,
                    Notes: "Games, word processor and spreadsheet as Workbench windows. Runs from its own boot floppy or from your Workbench."),
                new RetroHardwareSpec(
                    Source.AmigaWorkbench.A1200, "Amiga 1200, Workbench window", "Motorola 68EC020 14 MHz", 2048,
                    "Window on the Workbench screen, its pens (AGA, Kickstart 3.1)",
                    new GraphicsProfile(640, 256, 8, PaletteModel.Clut, HardwareSprites: false, TileWidth: 16, TileHeight: 16),
                    CanBuildAndRun: true,
                    Notes: "Games, word processor and spreadsheet as Workbench windows. Runs from a boot folder or floppy, or from your Workbench."),
                new RetroHardwareSpec(
                    Source.AmigaWorkbench.A1200Hires, "Amiga 1200, Workbench window, high resolution", "Motorola 68EC020 14 MHz", 2048,
                    "640x512 interlaced PAL window with native 16x16 art (AGA, Kickstart 3.1)",
                    new GraphicsProfile(640, 512, 8, PaletteModel.Clut, HardwareSprites: false, TileWidth: 16, TileHeight: 16),
                    CanBuildAndRun: true,
                    Notes: "Opens its own 640x512 interlaced screen when the Workbench is smaller. Games with native art, word processor and spreadsheet."),
            ]),
            .. Source.AmigaGraphics.CreateVersions(Source.AmigaGraphics.CreateTargetProfiles()),
        ],
        [
            new RetroProjectTemplate("hello-window", "Hello, Intuition", "An Intuition window with a gadget.", RetroSoftwareType.Desktop),
            new RetroProjectTemplate(Sound.ModTrackerProject.TemplateId, "Music tutorial: MOD tracker (sound project)", "A music project: a ProTracker player for Paula and an on-screen tracker on a 640 x 256 hires screen. The song is edited in the Sound tab.", RetroSoftwareType.Desktop),
            new RetroProjectTemplate("game-loop", "Game loop", "Double-buffered screen, copper list and a frame loop.", RetroSoftwareType.Game),
            new RetroProjectTemplate("portable-puzzle", "Switchboard puzzle", "A turn-based grid puzzle in an Intuition window.", RetroSoftwareType.Game),
            Source.PortableGameTemplate.Harbor,
            Source.PortableGameTemplate.Watershed,
            Source.PortableGameTemplate.Touchline,
            Source.PortableGameTemplate.Depot,
            Source.PortableGameTemplate.Hcm,
            .. Source.PortableGameTemplate.TableGames,
        ],
        [RetroEditorIds.Palette, RetroEditorIds.Sprite, RetroEditorIds.Tile, RetroEditorIds.Level, RetroEditorIds.Map, RetroEditorIds.TextGameGraph]);

    /// <summary>Apple II family: the enhanced Apple IIe under ProDOS.</summary>
    public static DescribedRetroPlatform CreateAppleII() => Source.AppleII.Describe();

    /// <summary>CP/M on the Z80, as in the Commodore 128's Z80 mode (CP/M 3); built with Z88DK.</summary>
    public static DescribedRetroPlatform CreateCpmZ80() => new(
        "cpm-z80",
        "CP/M (Z80)",
        "Text programs for CP/M on Z80 machines such as the Commodore 128 in Z80 mode, built with Z88DK.",
        [
            new RetroPlatformVersion("cpm-3", "CP/M 3.0 (Plus)", [
                new RetroHardwareSpec(
                    "c128-cpm", "Commodore 128 (Z80, CP/M 3)", "Zilog Z80 (Z80A 4 MHz)", 128,
                    "80-column text; ADM-31 console",
                    new GraphicsProfile(640, 200, 4, PaletteModel.Fixed),
                    CanBuildAndRun: true,
                    Notes: "Builds with Z88DK; supply a C128 CP/M system disk to run in VICE."),
            ]),
            .. Source.C128Graphics.CreateVersions(Source.C128Graphics.CreateTargetProfiles()),
        ],
        [
            new RetroProjectTemplate("hello", "Hello, CP/M", "A console program that prints to the terminal.", RetroSoftwareType.Desktop),
            new RetroProjectTemplate("portable-puzzle", "Switchboard puzzle", "A turn-based grid puzzle for the C128 CP/M console.", RetroSoftwareType.Game),
            Source.PortableGameTemplate.Harbor,
            Source.PortableGameTemplate.Watershed,
            Source.PortableGameTemplate.Touchline,
            Source.PortableGameTemplate.Depot,
            Source.PortableGameTemplate.Hcm,
            .. Source.PortableGameTemplate.TableGames,
        ],
        [RetroEditorIds.TextGameGraph]);
}
