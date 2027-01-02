using ClassicMacIde.Core.Platforms;
using ClassicMacIde.Core.Platforms.Source;
using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Sound;

namespace ClassicMacIde.Core.Tests;

public sealed class GccMediaAdapterTests : IDisposable
{
    private static readonly byte[] Program = [1, 2, 3, 4];
    private readonly DirectoryInfo _root = Directory.CreateTempSubdirectory("cms-gcc-media-");

    private string Root => _root.FullName;
    private string Build => Path.Combine(Root, "build");

    public void Dispose() => _root.Delete(recursive: true);

    [Fact]
    public void AmigaMediaMatchesTheSharedImageIncludingTrackerModules()
    {
        const string projectName = "Demo Game";
        var project = Path.Combine(Root, projectName + ".cmideproj");
        var program = AmigaBuildAdapter.ProgramPath(Build, projectName);
        var song = ModTrackerProject.SongModules[0].FileName;
        var songDirectory = Path.Combine(Build, "songs");
        Directory.CreateDirectory(songDirectory);
        File.WriteAllBytes(program, Program);
        File.WriteAllBytes(Path.Combine(songDirectory, song), [5, 6, 7]);

        Assert.Equal(ProjectDiskImage.FindBuild(project, "amiga"), program);
        var legacy = ProjectDiskImage.Create("amiga", program);
        var modules = ModTrackerProject.SongModulesBeside(program, AmigaMediaAdapter.ModuleRoom(AmigaMediaAdapter.Medium.Size, Program.Length)).ToArray();
        Assert.Single(modules);
        Assert.Equal(legacy.Medium, AmigaMediaAdapter.Medium);
        Assert.Equal(legacy.Data, AmigaMediaAdapter.CreateProgramFloppy(Program, modules));
    }

    [Theory]
    [InlineData(false)]
    [InlineData(true)]
    public void PanelsMediaMatchesTheBootFloppyAndSharedExport(bool music)
    {
        const string projectName = "Demo Panels";
        var project = Path.Combine(Root, projectName + ".cmideproj");
        var path = AmigaBuildAdapter.PanelsFloppyPath(Build, projectName);
        Directory.CreateDirectory(Build);

        string? settings = null;
        var songs = new List<(string Path, byte[] Data)>();
        if (music)
        {
            var settingsPath = Path.Combine(Root, AmigaPanelsPlatform.SettingsFile);
            Directory.CreateDirectory(Path.GetDirectoryName(settingsPath)!);
            settings = "clock12=1\r\nlabel=café\r\n";
            File.WriteAllText(settingsPath, settings);
            var players = Path.Combine(Root, "src", DosPanelsMusic.SourceSubfolder);
            Directory.CreateDirectory(players);
            File.WriteAllBytes(Path.Combine(players, DosTrackerProject.PlayerFile), []);
            songs.Add((Path.Combine(Build, "second.CTS"), [8, 9]));
            songs.Add((Path.Combine(Build, "first.CTS"), [6, 7]));
            songs.Add((Path.Combine(Build, "oversize.CTS"), new byte[400 * 1024]));
            foreach (var (songPath, data) in songs)
            {
                File.WriteAllBytes(songPath, data);
            }
        }

        var expected = AmigaPanelsPlatform.CreateFloppy(Program, Root);
        File.WriteAllBytes(path, expected);

        Assert.Equal(ProjectDiskImage.FindBuild(project, AmigaPanelsPlatform.PlatformId), path);
        var exported = ProjectDiskImage.Create(AmigaPanelsPlatform.PlatformId, path);
        Assert.Equal(exported.Medium, AmigaMediaAdapter.Medium);
        Assert.Equal(exported.Data, AmigaMediaAdapter.CreatePanelsFloppy(Program, settings, songs));
    }

    [Theory]
    [InlineData(false, false)]
    [InlineData(false, true)]
    [InlineData(true, false)]
    [InlineData(true, true)]
    public void AtariMediaMatchesBothSharedFormatsForTosAndGem(bool msa, bool gem)
    {
        const string projectName = "A Long Program";
        var project = Path.Combine(Root, projectName + ".cmideproj");
        var program = AtariStBuildAdapter.ProgramPath(Build, projectName);
        Directory.CreateDirectory(Build);
        File.WriteAllBytes(program, Program);
        File.WriteAllBytes(Path.Combine(Build, "song.CTS"), [5, 9]);
        if (gem)
        {
            var source = Directory.CreateDirectory(Path.Combine(Root, "src"));
            File.WriteAllText(Path.Combine(source.FullName, "main.c"), "void run(void) { appl_init(); }");
        }

        var medium = msa ? AtariStMediaAdapter.Msa : AtariStMediaAdapter.Medium;
        Assert.Equal(ProjectDiskImage.ForPlatform(AtariSt.Id), AtariStMediaAdapter.Medium);
        Assert.Equal(ProjectDiskImage.ChoicesForPlatform(AtariSt.Id), AtariStMediaAdapter.Choices);
        Assert.Equal(ProjectDiskImage.FindBuild(project, AtariSt.Id), program);
        var expected = ProjectDiskImage.Create(AtariSt.Id, program, medium);
        Assert.Equal(expected.Data, AtariStMediaAdapter.CreateFloppy(Path.GetFileNameWithoutExtension(program),
            Program, gem, medium, [("SONG.CTS", [5, 9])]));
    }

    [Theory]
    [InlineData(AcornComputers.ArchimedesId, false)]
    [InlineData(AcornComputers.RiscPcId, true)]
    public void AcornMediaMatchesTheApplicationFilesAndSharedDiscExport(string platform, bool desktop)
    {
        const string projectName = "A Long Acorn Game";
        const string application = "!ALongAcor";
        var project = Path.Combine(Root, projectName + ".cmideproj");
        var disc = AcornMediaAdapter.DiscPath(Build, projectName);
        Directory.CreateDirectory(Build);
        var linkedProgram = Path.Combine(Build, "RunImage");
        File.WriteAllBytes(linkedProgram, Program);
        var stamp = new DateTime(2026, 1, 2);
        var slot = desktop ? AcornPackage.LvglSlotKb : AcornPackage.DefaultSlotKb;
        (string Name, byte[] Data)[] songs = desktop ? [("Tune", [23, 24])] : [];
        AcornPackage.Write(linkedProgram, Build, disc, projectName, desktop, stamp, slot, songs);

        var actual = AcornMediaAdapter.CreatePackage(projectName, Program, desktop, slot, stamp, songs);

        Assert.Equal(ProjectDiskImage.FindBuild(project, platform), disc);
        var expected = ProjectDiskImage.Create(platform, disc);
        Assert.Equal(expected.Medium, AcornMediaAdapter.Medium);
        Assert.Equal(expected.Data, actual.Disc);
        Assert.Equal(File.ReadAllBytes(Path.Combine(Build, application, "!Run,feb")), actual.RunFile);
    }
}
