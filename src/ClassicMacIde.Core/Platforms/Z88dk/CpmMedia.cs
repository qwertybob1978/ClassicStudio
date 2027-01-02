using ClassicMacIde.Core.Platforms.Emulators;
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

    /// <summary>A .d71 given as the program is a system disk to boot by itself.</summary>
    private static bool IsSystemImage(string program) => program.EndsWith(".d71", StringComparison.OrdinalIgnoreCase);

    internal static bool HasRunMedia(string program, string? system) =>
        IsSystemImage(program) || program.EndsWith(".d81", StringComparison.OrdinalIgnoreCase) && system is not null;

    // CP/M needs a true 1571 drive (fast serial) for its system disk; a program data disk goes in a second drive (1581).
    internal static IReadOnlyList<string> LaunchArguments(string program, string? system, IReadOnlyList<string> profileOptions)
    {
        var systemImage = IsSystemImage(program);
        return ["-default", .. profileOptions, "-8", systemImage ? program : system!, "-drive8type", "1571", "-drive8truedrive",
            .. systemImage ? Array.Empty<string>() : ["-9", program, "-drive9type", "1581", "-drive9truedrive"],
            "-keybuf", "boot\n"];
    }

    internal static EmulatorLaunch? TryCreateLaunch(string executable, EmulatorRunRequest request, IReadOnlyList<string> profileOptions) =>
        HasRunMedia(request.ProgramPath, request.SystemDiskPath)
            ? new(executable, LaunchArguments(request.ProgramPath, request.SystemDiskPath, profileOptions), request.ProjectDirectory)
            : null;
}
