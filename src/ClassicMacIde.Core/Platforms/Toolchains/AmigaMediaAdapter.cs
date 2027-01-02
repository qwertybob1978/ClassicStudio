using System.Text;

namespace ClassicMacIde.Core.Platforms.Toolchains;

internal static class AmigaMediaAdapter
{
    public static readonly FloppyMedium Medium = new("Amiga 880 KB DD", ".adf", 901_120, "amiga.amigados", 80);

    public static int ModuleRoom(int mediumSize, int programSize) => mediumSize - programSize - 64 * 1024;

    /// <summary>Expects the modules selected by the song collector for the available room, in collector order.</summary>
    public static byte[] CreateProgramFloppy(byte[] program, IEnumerable<(string Path, byte[] Data)> modules)
    {
        var files = new Dictionary<string, byte[]>
        {
            ["Program"] = program,
            ["s/Startup-Sequence"] = Encoding.ASCII.GetBytes(AmigaBootMedia.StartupSequence("Program", "SYS")),
        };
        foreach (var (path, data) in modules)
        {
            files[path] = data;
        }

        return AmigaBootMedia.CreateBootDisk("ClassicStudio", files);
    }

    /// <summary>Expects song paths from the project build folder when the project includes the music players.</summary>
    public static byte[] CreatePanelsFloppy(byte[] program, string? settings, IEnumerable<(string Path, byte[] Data)> songs)
        => CreatePanelsFloppy(program, settings, songs.Select(static song =>
            (song.Path, (long)song.Data.Length, new Func<byte[]>(() => song.Data))));

    public static byte[] CreatePanelsFloppy(byte[] program, string? settings, IEnumerable<FileInfo> songs) =>
        CreatePanelsFloppy(program, settings, songs.Select(static song =>
            (song.FullName, song.Length, new Func<byte[]>(() => File.ReadAllBytes(song.FullName)))));

    private static byte[] CreatePanelsFloppy(byte[] program, string? settings,
        IEnumerable<(string Path, long Size, Func<byte[]> Read)> songs)
    {
        ArgumentNullException.ThrowIfNull(program);
        var files = new Dictionary<string, byte[]>
        {
            ["Panels"] = program,
            ["DWM.CFG"] = Encoding.Latin1.GetBytes((settings ?? AmigaPanelsPlatform.DefaultSettings).ReplaceLineEndings("\n")),
            ["s/Startup-Sequence"] = Encoding.ASCII.GetBytes(AmigaBootMedia.StartupSequence("Panels", "SYS")),
        };
        var room = 400 * 1024;
        foreach (var (path, _, read) in songs.OrderBy(song => song.Size).ThenBy(song => song.Path, StringComparer.Ordinal))
        {
            var data = read();
            if (data.Length + 1024 > room)
            {
                break;
            }

            room -= data.Length + 1024;
            files[Path.GetFileName(path).ToUpperInvariant()] = data;
        }

        return AmigaBootMedia.CreateBootDisk("Panels", files);
    }
}
