using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>A display mode of an 8-bit machine; the <c>Bits</c> are per pixel (or per cell color for bitmaps).</summary>
public sealed record EightBitMode(string Id, string Label, int Width, int Height, int Bits, bool Sprites);

/// <summary>A VIC-II chip revision VICE emulates (the option value is also VICE's <c>-VICIImodel</c> argument).</summary>
public sealed record C64VicModel(string Id, string Chip, string Region, string Machines);

/// <summary>
/// Commodore 64 graphics: every VIC-II revision VICE can emulate, in each of the VIC-II display modes (the model list
/// is VICE's own), plus the C128 text displays for the CP/M profile.
/// </summary>
public static class C64Graphics
{
    public static IReadOnlyList<C64VicModel> VicModels { get; } =
    [
        new("6569", "MOS 6569R3", "PAL", "C64 PAL"),
        new("6569r1", "MOS 6569R1", "PAL", "C64 old PAL"),
        new("8565", "MOS 8565", "PAL", "C64C PAL"),
        new("6567", "MOS 6567R8", "NTSC", "C64 NTSC"),
        new("6567r56a", "MOS 6567R56A", "NTSC", "C64 old NTSC"),
        new("8562", "MOS 8562", "NTSC", "C64C NTSC"),
        new("6572", "MOS 6572", "PAL-N", "Drean"),
    ];

    public static IReadOnlyList<EightBitMode> Modes { get; } =
    [
        new("text", "Standard text 40 x 25", 320, 200, 4, true),
        new("mctext", "Multicolor text 40 x 25", 160, 200, 2, true),
        new("ecmtext", "Extended background color text", 320, 200, 4, true),
        new("hiresbitmap", "Hires bitmap, 2 colors per 8 x 8 cell", 320, 200, 1, true),
        new("mcbitmap", "Multicolor bitmap, 4 colors per cell", 160, 200, 2, true),
    ];

    /// <summary>Profile ids for every model and mode, except the hand-made <c>c64-pal</c> (6569, standard text).</summary>
    public static IReadOnlyList<TargetProfile> CreateTargetProfiles(string platformId)
    {
        var profiles = new List<TargetProfile>();
        foreach (var model in VicModels)
        {
            foreach (var mode in Modes)
            {
                if (model.Id == "6569" && mode.Id == "text")
                {
                    continue;
                }

                profiles.Add(new TargetProfile(
                    $"c64-vic{model.Id}-{mode.Id}",
                    $"{model.Machines} ({model.Chip}, {model.Region}) — {mode.Label}",
                    MacArchitecture.Mos6502, mode.Width, mode.Height, mode.Bits == 1 ? DisplayColorMode.Monochrome : DisplayColorMode.Color, mode.Bits,
                    TargetVerificationState.Candidate, graphicsBackendId: platformId, isFullScreen: true)
                { PlatformId = platformId });
            }
        }

        return profiles;
    }

    /// <summary>The VIC-II model of a profile (6569 for <c>c64-pal</c>), or null for a profile that is not a C64 one.</summary>
    public static string? VicModelForProfile(string profileId)
    {
        if (profileId == "c64-pal")
        {
            return "6569";
        }

        return profileId.StartsWith("c64-vic", StringComparison.Ordinal)
            ? VicModels.OrderByDescending(model => model.Id.Length)
                .FirstOrDefault(model => profileId.StartsWith("c64-vic" + model.Id + "-", StringComparison.Ordinal))?.Id
            : null;
    }

    public static IReadOnlyList<RetroPlatformVersion> CreateVersions(IReadOnlyList<TargetProfile> profiles) =>
        VicModels.Select(model => new RetroPlatformVersion(
            "c64-vic" + model.Id,
            $"{model.Machines}: {model.Chip} ({model.Region})",
            profiles.Where(profile => profile.Id.StartsWith("c64-vic" + model.Id + "-", StringComparison.Ordinal))
                .Select(profile => new RetroHardwareSpec(
                    profile.Id, profile.DisplayName, "MOS 6510", 64,
                    $"{profile.ScreenWidth}x{profile.ScreenHeight}, VIC-II {model.Chip}",
                    new GraphicsProfile(profile.ScreenWidth, profile.ScreenHeight, profile.ColorDepthBits, PaletteModel.Fixed,
                        HardwareSprites: true, TileWidth: 8, TileHeight: 8),
                    CanBuildAndRun: true,
                    Notes: "Builds with cc65 and runs in VICE with this VIC-II model."))
                .ToArray())).ToArray();
}

/// <summary>A Commodore 128 variant VICE's x128 emulates: the model, and the VDC (80-column chip) memory.</summary>
public sealed record C128Hardware(string Id, string Name, string Model, int VdcKilobytes);

/// <summary>
/// Commodore 128 graphics for the CP/M profile: the 80-column VDC (text, monochrome bitmap, and with 64 KB of VDC memory
/// attribute-color and interlaced bitmaps) and the 40-column VIC-IIe, for each x128 model and TV standard.
/// </summary>
public static class C128Graphics
{
    public static IReadOnlyList<C128Hardware> Hardware { get; } =
    [
        new("16k", "Commodore 128 (16 KB VDC)", "c128", 16),
        new("64k", "Commodore 128 (64 KB VDC upgrade)", "c128", 64),
        new("dcr", "Commodore 128 DCR (64 KB VDC)", "c128dcr", 64),
    ];

    public static IReadOnlyList<string> Regions { get; } = ["pal", "ntsc"];

    private static IEnumerable<EightBitMode> ModesFor(C128Hardware hardware)
    {
        yield return new("vdctext", "VDC 80-column text 80 x 25", 640, 200, 4, false);
        yield return new("vdcmono", "VDC bitmap 640 x 200, monochrome", 640, 200, 1, false);
        if (hardware.VdcKilobytes >= 64)
        {
            yield return new("vdccolor", "VDC bitmap 640 x 200, 16 colors", 640, 200, 4, false);
            yield return new("vdclace", "VDC bitmap 640 x 400 interlaced, 16 colors", 640, 400, 4, false);
        }

        yield return new("vicetext", "VIC-IIe 40-column 320 x 200", 320, 200, 4, true);
    }

    public static IReadOnlyList<TargetProfile> CreateTargetProfiles()
    {
        var profiles = new List<TargetProfile>();
        foreach (var hardware in Hardware)
        {
            foreach (var region in Regions)
            {
                foreach (var mode in ModesFor(hardware))
                {
                    if (hardware.Id == "16k" && region == "pal" && mode.Id == "vdctext")
                    {
                        continue;   // the hand-made c128-cpm profile
                    }

                    profiles.Add(new TargetProfile(
                        $"c128-{hardware.Id}-{region}-{mode.Id}",
                        $"{hardware.Name}, {region.ToUpperInvariant()} — {mode.Label}",
                        MacArchitecture.Z80, mode.Width, mode.Height,
                        mode.Bits == 1 ? DisplayColorMode.Monochrome : DisplayColorMode.Color, mode.Bits,
                        TargetVerificationState.Candidate, graphicsBackendId: "cpm-z80", isFullScreen: true)
                    { PlatformId = "cpm-z80" });
                }
            }
        }

        return profiles;
    }

    /// <summary>x128 options for a profile: model, TV standard, VDC memory, and 80-column mode for the VDC displays.</summary>
    public static IReadOnlyList<string> OptionsForProfile(string profileId)
    {
        if (!profileId.StartsWith("c128-", StringComparison.Ordinal) || profileId == "c128-cpm")
        {
            return ["-80col"];
        }

        var hardware = Hardware.OrderByDescending(item => item.Id.Length)
            .First(item => profileId.StartsWith("c128-" + item.Id + "-", StringComparison.Ordinal));
        var region = profileId.Contains("-ntsc-", StringComparison.Ordinal) ? "-ntsc" : "-pal";
        var options = new List<string> { "-model", hardware.Model, region, hardware.VdcKilobytes == 64 ? "-VDC64KB" : "-VDC16KB" };
        if (!profileId.EndsWith("-vicetext", StringComparison.Ordinal))
        {
            options.Add("-80col");
        }

        return options;
    }

    public static IReadOnlyList<RetroPlatformVersion> CreateVersions(IReadOnlyList<TargetProfile> profiles) =>
        Hardware.Select(hardware =>
        {
            var key = "c128-" + hardware.Id + "-";
            return new RetroPlatformVersion(
                "cpm-" + hardware.Id,
                hardware.Name,
                profiles.Where(profile => profile.Id.StartsWith(key, StringComparison.Ordinal))
                    .Select(profile => new RetroHardwareSpec(
                        profile.Id, profile.DisplayName, "Zilog Z80A 4 MHz", 128,
                        $"{profile.ScreenWidth}x{profile.ScreenHeight}, {hardware.Name}",
                        new GraphicsProfile(profile.ScreenWidth, profile.ScreenHeight, profile.ColorDepthBits, PaletteModel.Fixed),
                        CanBuildAndRun: true,
                        Notes: "Builds with Z88DK; runs in VICE x128 with this model when a CP/M system disk is available."))
                    .ToArray());
        }).ToArray();
}
