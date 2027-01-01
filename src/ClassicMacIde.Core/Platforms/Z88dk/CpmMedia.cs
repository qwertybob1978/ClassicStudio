using ClassicMacIde.Core.Platforms.Emulators;
using ClassicMacIde.Core.Platforms.Source;
using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Platforms.Z88dk;

internal static class CpmMedia
{
    internal const string RunnerPlatformId = "c128";

    internal static FloppyMedium Medium { get; } = new("C128 CP/M 1581 data disk", ".d81",
        Cpm1581DataDisk.ImageSize, "commodore.1581", 80, IecBlocks: 3200);

    internal static string? SelectSystemDisk(string? existingConfiguredDisk, IEnumerable<string> localDisks) =>
        !string.IsNullOrWhiteSpace(existingConfiguredDisk)
            ? existingConfiguredDisk
            : localDisks.OrderBy(path => path, StringComparer.OrdinalIgnoreCase).FirstOrDefault();

    // A null runner ID explicitly suppresses launch when there is no system disk.
    internal static (string? RunPath, string? SystemDiskPath, string? RunnerId) SelectRunMedia(
        string programPath, string? systemDiskPath) =>
        systemDiskPath is null ? (null, null, null) : (Path.ChangeExtension(programPath, ".d81"), systemDiskPath, RunnerPlatformId);

    internal static byte[] CreateDisk(string programName, byte[] program)
    {
        var cpmName = programName[..Math.Min(programName.Length, 8)].ToUpperInvariant() + ".COM";
        return Cpm1581DataDisk.Build([(cpmName, program)]);
    }

    private const string PlatformId = "cpm-z80";

    internal static bool Supports(TargetProfile profile) => profile.PlatformId == PlatformId;

    internal static EmulatorLaunch? TryCreateLaunch(string executable, EmulatorRunRequest request)
    {
        if (!request.ProgramPath.EndsWith(".d81", StringComparison.OrdinalIgnoreCase) || request.SystemDiskPath is not { } system)
        {
            return null;
        }

        return new(executable,
            ["-default", .. C128Graphics.OptionsForProfile(request.Profile.Id), "-8", system, "-drive8type", "1571", "-drive8truedrive",
                "-9", request.ProgramPath, "-drive9type", "1581", "-drive9truedrive", "-keybuf", "boot\n"],
            request.ProjectDirectory);
    }
}
