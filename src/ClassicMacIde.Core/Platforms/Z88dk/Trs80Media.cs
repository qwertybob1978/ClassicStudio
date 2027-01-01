using System.Globalization;
using ClassicMacIde.Core.Ide;
using ClassicMacIde.Core.Platforms.Emulators;
using ClassicMacIde.Core.Platforms.Toolchains;

namespace ClassicMacIde.Core.Platforms.Z88dk;

internal static class Trs80Media
{
    internal static FloppyMedium Medium { get; } = new("TRS-80 Model 4 180 KB (bootable)", ".jv3",
        Trs80Disk.ImageSize, "zx.opus.ss40", 40, 1, Drive: FloppyDriveType.FiveAndQuarterDd, RawSize: Trs80Disk.RawSize);

    internal static string RunPath(string programPath) => Path.ChangeExtension(programPath, ".jv3");

    internal static string CommandPath(string programPath) => Path.ChangeExtension(programPath, ".cmd");

    internal static string BootPath(string buildDirectory) => Path.Combine(buildDirectory, "trs80m4_boot.boot");

    internal static void CheckSize(IEnumerable<string> mapLines) =>
        Z88dkLinkerMap.CheckSize(mapLines, Trs80Disk.MemoryTop, "a TRS-80 Model 4", CultureInfo.InvariantCulture);

    internal static (byte[] Disk, byte[] Command) CreateMedia(byte[] boot, byte[] program, byte[]? previousDisk) =>
        (Trs80Disk.Create(boot, program, previousDisk), Trs80Disk.CommandFile(program));

    internal static byte[] ToFlux(byte[] image) => image[Trs80Disk.HeaderSize..];

    internal static (IReadOnlyList<string> Arguments, string Directory) LaunchOptions(
        string executable, string projectDirectory, string diskPath, IReadOnlyList<string> profileArguments) =>
        ([.. profileArguments, diskPath], projectDirectory);

    internal static EmulatorLaunch CreateLaunch(string executable, string projectDirectory, string diskPath,
        IReadOnlyList<string> profileArguments)
    {
        var (arguments, directory) = LaunchOptions(executable, projectDirectory, diskPath, profileArguments);
        return new(executable, arguments, directory);
    }
}
