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

    public static DescribedRetroPlatform CreateAmiga() => Source.Amiga.Describe();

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
