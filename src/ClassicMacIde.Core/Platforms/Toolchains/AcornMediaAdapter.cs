using System.Text;

namespace ClassicMacIde.Core.Platforms.Toolchains;

internal static class AcornMediaAdapter
{
    public static readonly FloppyMedium Medium = new("Acorn ADFS D 800 KB (bootable)", ".adf", AdfsImage.Size, "acorn.adfs.800", 80);

    public static string DiscPath(string buildDirectory, string projectName) =>
        Path.Combine(buildDirectory, SourceBuildPlan.ProgramNameFor(projectName).ToLowerInvariant() + ".adf");

    public static (byte[] RunFile, byte[] Disc) CreatePackage(
        string programName, byte[] runImage, bool desktop, int slotKb, DateTime stamp, IReadOnlyList<(string Name, byte[] Data)> songs)
    {
        var application = AcornPackage.ApplicationName(programName);
        var run = Encoding.ASCII.GetBytes(AcornPackage.RunFile(slotKb));
        var contents = new List<AdfsEntry>
        {
            new("!Run", run, AcornPackage.ObeyType),
            new("!RunImage", runImage, AcornPackage.AbsoluteType),
        };
        if (songs.Count > 0)
        {
            contents.Add(new AdfsEntry("Songs", null, 0,
                [.. songs.Select(song => new AdfsEntry(song.Name, song.Data, AcornPackage.DataType))]));
        }

        AdfsEntry[] root =
        [
            new("!Boot", Encoding.ASCII.GetBytes(AcornPackage.BootFile(application, desktop)), AcornPackage.ObeyType),
            new(application, null, 0, contents),
        ];
        return (run, AdfsImage.Create(application[1..], root, boot: 2, stamp));
    }
}
