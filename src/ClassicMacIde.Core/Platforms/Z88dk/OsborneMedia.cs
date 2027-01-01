using System.Globalization;
using ClassicMacIde.Core.Ide;
using ClassicMacIde.Core.Platforms.Emulators;
using ClassicMacIde.Core.Platforms.Toolchains;

namespace ClassicMacIde.Core.Platforms.Z88dk;

internal static class OsborneMedia
{
    internal const string DoubleDensityProfileId = "osborne1-dd";
    internal const int MemoryTop = 0xD000;

    internal static FloppyMedium SingleDensity { get; } = new("Osborne 1 single density (92 KB CP/M)", ".imd",
        OsborneDisk.ImageSize(false), "occ1.sd", 40, 1, Drive: FloppyDriveType.FiveAndQuarterDd, RawSize: OsborneDisk.SingleDensitySize);

    internal static FloppyMedium DoubleDensity { get; } = new("Osborne 1 double density (185 KB CP/M)", ".imd",
        OsborneDisk.ImageSize(true), "occ1.dd", 40, 1, Drive: FloppyDriveType.FiveAndQuarterDd, RawSize: OsborneDisk.DoubleDensitySize);

    internal static bool IsDoubleDensity(string profileId) => profileId == DoubleDensityProfileId;

    internal static string RunPath(string programPath) => Path.ChangeExtension(programPath, ".imd");

    internal static void CheckSize(IEnumerable<string> mapLines) =>
        Z88dkLinkerMap.CheckSize(mapLines, MemoryTop, "an Osborne 1 with 60 KB CP/M", CultureInfo.CurrentCulture);

    internal static byte[] CreateDisk(string programName, byte[] program, bool doubleDensity, byte[]? systemTracks) =>
        OsborneDisk.Create(programName, program, doubleDensity, systemTracks);

    internal static byte[] ToFlux(byte[] image) => OsborneDisk.Sectors(image);

    /// <summary>Builds MAME's launch, with a second drive when the program disk needs an external system disk.</summary>
    internal static (IReadOnlyList<string> Arguments, string Directory) LaunchOptions(
        string projectDirectory, string diskPath, IReadOnlyList<string> profileArguments,
        string? romsDirectory, string? availableSystemDisk, byte[]? diskImage)
    {
        string[] disks = !string.IsNullOrWhiteSpace(availableSystemDisk) && diskImage is not null &&
            !OsborneDisk.IsBootable(diskImage) ? ["-flop1", availableSystemDisk, "-flop2", diskPath] : ["-flop1", diskPath];

        return (
            [
                .. profileArguments, "-window", "-nomaximize", "-resolution", "640x480", "-skip_gameinfo",
                "-cfg_directory", "build/mame", "-nvram_directory", "build/mame",
                .. string.IsNullOrWhiteSpace(romsDirectory) ? Array.Empty<string>() : ["-rompath", romsDirectory],
                .. disks,
            ],
            projectDirectory);
    }

    internal static EmulatorLaunch CreateLaunch(string executable, string projectDirectory, string diskPath,
        IReadOnlyList<string> profileArguments, string? romsDirectory, string? availableSystemDisk, byte[]? diskImage)
    {
        var (arguments, directory) = LaunchOptions(projectDirectory, diskPath, profileArguments, romsDirectory, availableSystemDisk, diskImage);
        return new(executable, arguments, directory);
    }
}
