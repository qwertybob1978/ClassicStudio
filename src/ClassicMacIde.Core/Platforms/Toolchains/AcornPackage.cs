using System.Text;
using ClassicMacIde.Core.Platforms.Source;

namespace ClassicMacIde.Core.Platforms.Toolchains;

/// <summary>
/// Turns a linked RunImage into what a RISC OS user starts: the application directory <c>!Name</c> (with <c>!Run</c>)
/// and an 800 KB ADFS D disc image that holds it and boots it. In the folder the RISC OS file type is the
/// <c>,xxx</c> suffix that HostFS and archivers understand.
/// </summary>
public static class AcornPackage
{
    public const int AbsoluteType = 0xFF8;
    public const int ObeyType = 0xFEB;
    public const int DataType = 0xFFD;

    /// <summary>The application directory name: "!" and at most nine letters or digits (ADFS names have ten).</summary>
    public static string ApplicationName(string programName)
    {
        var name = new string(programName.Where(char.IsAsciiLetterOrDigit).ToArray());
        if (name.Length == 0) name = "Program";
        return "!" + (name.Length > 9 ? name[..9] : name);
    }

    /// <summary>The application slot of an ordinary program, in KB.</summary>
    public const int DefaultSlotKb = 640;

    /// <summary>The slot of a program with LVGL: its code and data alone pass 500 KB, so it needs a machine with 2 MB or more.</summary>
    public const int LvglSlotKb = 1536;

    /// <summary>The !Run file: it gives the program its memory and starts it.</summary>
    /// <remarks>&lt;CStudio$Dir&gt; names the application folder to the program, for the files it keeps there.</remarks>
    public static string RunFile(int slotKb = DefaultSlotKb) =>
        "| Written by ClassicStudio\n" +
        "Set CStudio$Dir <Obey$Dir>\n" +
        $"WimpSlot -min {slotKb}K\n" +
        "Run <Obey$Dir>.!RunImage %*0\n";

    /// <summary>The disc's !Boot: a desktop application starts with the desktop, a full-screen program at once.</summary>
    public static string BootFile(string applicationName, bool desktop) =>
        "| Written by ClassicStudio\n" +
        (desktop ? $"Desktop Obey ADFS::0.$.{applicationName}.!Run\n" : $"Obey ADFS::0.$.{applicationName}.!Run\n");

    /// <summary>Writes <c>!Name</c> under <paramref name="buildDirectory"/> and the disc image at <paramref name="discPath"/>.</summary>
    public static void Write(string runImagePath, string buildDirectory, string discPath, string programName, bool desktop, DateTime stamp, int slotKb = DefaultSlotKb,
        IReadOnlyList<(string Name, byte[] Data)>? songs = null)
    {
        var application = ApplicationName(programName);
        var image = File.ReadAllBytes(runImagePath);
        var run = Encoding.ASCII.GetBytes(RunFile(slotKb));
        var folder = Path.Combine(buildDirectory, application);
        Directory.CreateDirectory(folder);
        File.WriteAllBytes(Path.Combine(folder, "!Run,feb"), run);
        File.WriteAllBytes(Path.Combine(folder, "!RunImage,ff8"), image);

        var contents = new List<AdfsEntry>
        {
            new("!Run", run, ObeyType, null),
            new("!RunImage", image, AbsoluteType, null),
        };
        if (songs is { Count: > 0 })
        {
            var songFolder = Path.Combine(folder, "Songs");
            if (Directory.Exists(songFolder)) Directory.Delete(songFolder, recursive: true);
            Directory.CreateDirectory(songFolder);
            foreach (var (name, data) in songs) File.WriteAllBytes(Path.Combine(songFolder, name + ",ffd"), data);
            contents.Add(new AdfsEntry("Songs", null, 0, [.. songs.Select(song => new AdfsEntry(song.Name, song.Data, DataType, null))]));
        }

        var root = new[]
        {
            new AdfsEntry("!Boot", Encoding.ASCII.GetBytes(BootFile(application, desktop)), ObeyType, null),
            new AdfsEntry(application, null, 0, [.. contents]),
        };
        File.WriteAllBytes(discPath, AdfsImage.Create(application[1..], root, boot: 2, stamp));
    }
}
