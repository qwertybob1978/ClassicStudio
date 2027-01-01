using System.Globalization;
using System.Text;
using ClassicMacIde.Core.Platforms.Emulators;

namespace ClassicMacIde.Core.Platforms.Z88dk;

internal static class SorcererMedia
{
    internal const int MemoryReserve = 0x200;

    internal static string RunPath(string programPath) => Path.ChangeExtension(programPath, null) + "-quick.bin";

    internal static int MemoryTop(int ramKilobytes) => ramKilobytes * 1024 - MemoryReserve;

    internal static void CheckSize(IEnumerable<string> mapLines, int ramKilobytes) =>
        Z88dkLinkerMap.CheckSize(mapLines, MemoryTop(ramKilobytes), "this Exidy Sorcerer", CultureInfo.CurrentCulture);

    internal static byte[] CreateQuickload(string name, byte[] program)
    {
        ArgumentNullException.ThrowIfNull(program);
        const int Origin = 0x100;
        var bytes = new List<byte>("CLSTUD\0"u8.ToArray());
        bytes.AddRange(Encoding.ASCII.GetBytes(name));
        bytes.Add(0x1A);
        foreach (var address in new[] { Origin, Origin, Origin + program.Length - 1 })
        {
            bytes.Add((byte)address);
            bytes.Add((byte)(address >> 8));
        }

        bytes.AddRange(program);
        return [.. bytes];
    }

    internal static (IReadOnlyList<string> Arguments, string Directory) LaunchOptions(
        string executable, string projectDirectory, string quickloadPath,
        IReadOnlyList<string> profileArguments, string? romsDirectory) =>
        ([
            "sorcerer", .. profileArguments, "-window", "-nomaximize", "-resolution", "640x480", "-skip_gameinfo",
            .. string.IsNullOrWhiteSpace(romsDirectory) ? Array.Empty<string>() : ["-rompath", romsDirectory],
            "-quik", quickloadPath,
        ], Path.GetDirectoryName(executable) is { Length: > 0 } directory ? directory : projectDirectory);

    internal static EmulatorLaunch CreateLaunch(string executable, string projectDirectory, string quickloadPath,
        IReadOnlyList<string> profileArguments, string? romsDirectory)
    {
        var (arguments, directory) = LaunchOptions(executable, projectDirectory, quickloadPath, profileArguments, romsDirectory);
        return new(executable, arguments, directory);
    }
}
