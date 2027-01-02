using System.Globalization;
using ClassicMacIde.Core.Platforms.Emulators;

namespace ClassicMacIde.Core.Platforms.Z88dk;

internal static class CpcMedia
{
    internal const int MemoryTop = 0xA6FC;

    // Z88DK appmake writes the AMSDOS disk beside the binary.
    internal static string RunPath(string programPath) => Path.ChangeExtension(programPath, ".dsk");

    internal static void CheckSize(IEnumerable<string> mapLines) =>
        Z88dkLinkerMap.CheckSize(mapLines, MemoryTop, "an Amstrad CPC with AMSDOS", CultureInfo.CurrentCulture);

    internal static (IReadOnlyList<string> Arguments, string Directory) LaunchOptions(
        string executable, string projectDirectory, string diskPath, IReadOnlyList<string> profileArguments) =>
        ([.. profileArguments, "-a", "run\"game", diskPath],
            Path.GetDirectoryName(executable) is { Length: > 0 } directory ? directory : projectDirectory);

    internal static EmulatorLaunch CreateLaunch(string executable, string projectDirectory, string diskPath,
        IReadOnlyList<string> profileArguments)
    {
        var (arguments, directory) = LaunchOptions(executable, projectDirectory, diskPath, profileArguments);
        return new(executable, arguments, directory);
    }
}
