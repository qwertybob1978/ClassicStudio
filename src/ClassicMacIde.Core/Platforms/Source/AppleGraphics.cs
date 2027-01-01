using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>An Apple II family machine AppleWin emulates; <c>CommandLineModel</c> is its <c>-model</c> value when it has one.</summary>
public sealed record AppleMachine(string Id, string Name, string? CommandLineModel, bool HasAuxiliaryMemory, bool Eighty);

/// <summary>
/// Apple II graphics: every machine type AppleWin emulates in each of its display modes (text, 80-column, Lo-Res, Double
/// Lo-Res, Hi-Res, Double Hi-Res) and the VidHD card's Super Hi-Res.
/// </summary>
public static class AppleGraphics
{
    /// <summary>
    /// The enhanced //e with 128 KB (80-column card with auxiliary memory) and the Language Card: its graphical games link
    /// code and tables into Language Card bank 2 and may keep data in auxiliary memory (see <c>Apple128k</c>).
    /// </summary>
    public const string Enhanced128Id = "apple-iiee-128k";

    public static bool Is128K(string? profileId) => profileId == Enhanced128Id;

    public static IReadOnlyList<AppleMachine> Machines { get; } =
    [
        new("ii", "Apple ][ (original)", "apple2", false, false),
        new("iiplus", "Apple ][+", "apple2p", false, false),
        new("iijplus", "Apple ][ J-Plus", "apple2jp", false, false),
        new("iie", "Apple //e (original)", "apple2e", true, true),
        new("iiee", "Apple //e (enhanced)", "apple2ee", true, true),
        new("tk3000", "TK3000 //e", null, true, true),
        new("base64a", "Base64A", null, false, false),
        new("pravets82", "Pravets 82", null, false, false),
        new("pravets8m", "Pravets 8M", null, false, false),
        new("pravets8a", "Pravets 8A", null, false, false),
    ];

    public static IReadOnlyList<EightBitMode> Modes { get; } =
    [
        new("text40", "Text 40 x 24", 280, 192, 1, false),
        new("lores", "Lo-Res 40 x 48, 16 colors", 40, 48, 4, false),
        new("hires", "Hi-Res 280 x 192, 6 colors", 280, 192, 3, false),
        new("text80", "80-column text", 560, 192, 1, false),
        new("dlores", "Double Lo-Res 80 x 48, 16 colors", 80, 48, 4, false),
        new("dhires", "Double Hi-Res 560 x 192, 16 colors", 560, 192, 4, false),
        new("shr", "Super Hi-Res 320 x 200 (VidHD)", 320, 200, 4, false),
    ];

    public static bool Supports(AppleMachine machine, EightBitMode mode) => mode.Id switch
    {
        "text80" or "dlores" or "dhires" => machine.Eighty,
        _ => true,
    };

    /// <summary>Profiles for every machine and mode except the hand-made <c>apple-iie</c> (enhanced //e, Hi-Res).</summary>
    public static IReadOnlyList<TargetProfile> CreateTargetProfiles()
    {
        var profiles = new List<TargetProfile>();
        foreach (var machine in Machines)
        {
            foreach (var mode in Modes.Where(mode => Supports(machine, mode)))
            {
                if (machine.Id == "iiee" && mode.Id == "hires")
                {
                    continue;
                }

                profiles.Add(new TargetProfile(
                    $"apple-{machine.Id}-{mode.Id}",
                    $"{machine.Name} — {mode.Label}",
                    MacArchitecture.Mos6502, mode.Width, mode.Height, mode.Bits == 1 ? DisplayColorMode.Monochrome : DisplayColorMode.Color, mode.Bits,
                    TargetVerificationState.Candidate, graphicsBackendId: "apple2", isFullScreen: true,
                    buildSupported: machine.CommandLineModel is not null)
                { PlatformId = "apple2" });
            }
        }

        return profiles;
    }

    public static AppleMachine MachineForProfile(string profileId) =>
        profileId == "apple-iie"
            ? Machines.Single(machine => machine.Id == "iiee")
            : Machines.OrderByDescending(machine => machine.Id.Length)
                .FirstOrDefault(machine => profileId.StartsWith("apple-" + machine.Id + "-", StringComparison.Ordinal))
              ?? Machines.Single(machine => machine.Id == "iiee");

    public static IReadOnlyList<RetroPlatformVersion> CreateVersions(IReadOnlyList<TargetProfile> profiles) =>
        Machines.Select(machine => new RetroPlatformVersion(
            "apple-" + machine.Id,
            machine.Name,
            profiles.Where(profile => profile.Id.StartsWith("apple-" + machine.Id + "-", StringComparison.Ordinal))
                .Select(profile => new RetroHardwareSpec(
                    profile.Id, profile.DisplayName, "MOS 6502 / 65C02", machine.HasAuxiliaryMemory ? 128 : 64,
                    $"{profile.ScreenWidth}x{profile.ScreenHeight}, {machine.Name}",
                    new GraphicsProfile(profile.ScreenWidth, profile.ScreenHeight, profile.ColorDepthBits, PaletteModel.Fixed,
                        HardwareSprites: false, TileWidth: 7, TileHeight: 8),
                    CanBuildAndRun: profile.BuildSupported,
                    Notes: profile.BuildSupported
                        ? "Builds with cc65 and runs in AppleWin with this machine type."
                        : "Select this clone in AppleWin's own configuration; it has no command-line model."))
                .ToArray())).Where(version => version.Hardware.Count > 0).ToArray();
}
