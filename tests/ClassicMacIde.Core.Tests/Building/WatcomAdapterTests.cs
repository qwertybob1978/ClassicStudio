using ClassicMacIde.Core.Building;
using ClassicMacIde.Core.Platforms.Dos;
using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Sound;

namespace ClassicMacIde.Core.Tests.Building;

public sealed class WatcomAdapterTests : IDisposable
{
    private readonly DirectoryInfo _root = Directory.CreateTempSubdirectory("cms-watcom-adapter-");

    [Theory]
    [InlineData(DosDesktopRetroPlatform.CgaProfileId, true)]
    [InlineData(DosDesktopRetroPlatform.HerculesProfileId, true)]
    [InlineData(DosDesktopRetroPlatform.ProtectedProfileId, true)]
    [InlineData(DosDesktopRetroPlatform.CompaqProfileId, true)]
    [InlineData(DosDesktopRetroPlatform.CgaProfileId, false)]
    public void PanelsPlanMatchesSharedPlannerWithOnlyAppsConfig(string profileId, bool installed)
    {
        var repository = _root.FullName;
        var project = Path.Combine(repository, "test project");
        var build = Path.Combine(project, "build");
        Touch(Path.Combine(project, "src", DosDesktopRetroPlatform.AppsFile));
        var script = WatcomBuildAdapter.DesktopScriptPath(repository);
        var watcom = Path.Combine(repository, "Open Watcom");
        var kernel = Path.Combine(repository, "FreeRTOS Kernel");
        if (installed)
        {
            Touch(Path.Combine(repository, "platforms", "dos", "runtime", "build.bat"));
            Touch(Path.Combine(watcom, "owsetenv.bat"));
            Touch(Path.Combine(kernel, "tasks.c"));
            Touch(Path.Combine(repository, "platforms", "dos", "desktop", "build-desktop.ps1"));
        }

        string? ReadEnvironment(string key) => key switch
        {
            "WATCOM" => watcom,
            "FREERTOS_KERNEL" => kernel,
            _ => null,
        };

        var tools = DosToolchain.Locate([repository], ReadEnvironment);
        var expected = SourceBuildPlan.Create("dos-desktop", profileId, "Desk", project, repository, ReadEnvironment);
        var actual = WatcomBuildAdapter.PlanDesktopBuild(profileId, project, build, script, tools, File.Exists(script));

        Assert.Equal(installed, expected.CanBuild);
        Assert.Equal(expected, actual with
        {
            Copies = expected.Copies, Files = expected.Files, Steps = expected.Steps,
            Missing = expected.Missing, PostSteps = expected.PostSteps,
        });
        Assert.Equal(expected.Copies, actual.Copies);
        Assert.Equal(expected.Files, actual.Files);
        Assert.Equal(expected.Missing, actual.Missing);
        Assert.Empty(actual.PostSteps!);
        if (installed)
        {
            AssertCommand(Assert.Single(expected.Steps), Assert.Single(actual.Steps));
        }
        else
        {
            Assert.Empty(actual.Steps);
        }
    }

    [Theory]
    [InlineData("hercules", false, false, false, null)]
    [InlineData("hercules", false, true, true, "pcem")]
    [InlineData("hercules", true, true, true, null)]
    [InlineData("compaq", false, false, false, "86box")]
    [InlineData("compaq", false, true, true, "86box")]
    [InlineData("compaq", true, true, false, null)]
    public void PcCommandMatchesExistingBuild(string display, bool smokeTest, bool usePcem, bool standalone, string? externalRunner)
    {
        var profile = FreeRTOSx86TargetProfiles.All.Single(profile => profile.GraphicsBackendId == display);
        var project = _root.FullName;
        var tools = new DosToolchain(Path.Combine(project, "runtime"), Path.Combine(project, "watcom"),
            standalone ? null : Path.Combine(project, "kernel"), Path.Combine(project, "dosbox-x.exe"));

        var actual = WatcomBuildAdapter.PlanIdeBuild(project, profile, tools, standalone, smokeTest, usePcem);
        AssertCommand(DosBuildCommands.CreateIdeCommand(project, profile, tools, smokeTest, usePcem), actual.Command!);
        Assert.Equal(tools.GetMissing(requiresKernel: !standalone), actual.Missing);
        Assert.Equal(externalRunner, actual.ExternalRunnerId);
        Assert.Equal(display == "compaq" ? "86box" : usePcem ? "pcem" : "dosbox-x",
            WatcomBuildAdapter.SelectRunner(profile, usePcem));
    }

    [Fact]
    public void PcFormBuildReportsMissingKernelBeforeCreatingCommand()
    {
        var profile = FreeRTOSx86TargetProfiles.All[0];
        var tools = new DosToolchain("runtime", "watcom", null, null);
        var actual = WatcomBuildAdapter.PlanIdeBuild(_root.FullName, profile, tools, false, false, false);

        Assert.Equal(tools.GetMissing(requiresKernel: true), actual.Missing);
        Assert.Null(actual.Command);
        Assert.Null(actual.ExternalRunnerId);
    }

    [Fact]
    public void NativePreviewMatchesTheSharedRequest()
    {
        var profile = FreeRTOSx86TargetProfiles.All.Single(profile => profile.GraphicsBackendId == "compaq");
        var project = Path.Combine(_root.FullName, "project");
        var dos = Path.Combine(_root.FullName, "platforms", "dos");
        var runtime = Path.Combine(dos, "runtime");
        var appData = Path.Combine(_root.FullName, "local app data");
        var gcc = Path.Combine(_root.FullName, "mingw64", "bin", "gcc.exe");

        var expected = new NativePreviewRequest(project, runtime, Path.Combine(dos, "preview"),
            Path.Combine(appData, "ClassicStudio", "native-preview"), profile.ScreenWidth, profile.ScreenHeight, gcc);
        Assert.Equal(expected, WatcomBuildAdapter.CreateNativePreviewRequest(project, runtime, appData, profile, gcc));
    }

    [Theory]
    [InlineData(false, false, false)]
    [InlineData(true, false, false)]
    [InlineData(true, true, false)]
    [InlineData(true, true, true)]
    public void BuildArtifactLookupKeepsPlatformAndPriority(bool hasDefault, bool hasTracker, bool hasRidgefall)
    {
        var project = Path.Combine(_root.FullName, "Desk.cmideproj");
        var build = Path.Combine(_root.FullName, "build");
        Directory.CreateDirectory(build);
        if (hasDefault)
        {
            Touch(Path.Combine(build, "FRTOSGUI.EXE"));
        }
        if (hasTracker)
        {
            Touch(Path.Combine(build, "TRACKER.EXE"));
            Touch(Path.Combine(build, "DWM.EXE"));
        }
        if (hasRidgefall)
        {
            Touch(Path.Combine(build, "RIDGE.EXE"));
        }

        var names = Directory.GetFiles(build).Select(Path.GetFileName).OfType<string>().ToHashSet(StringComparer.OrdinalIgnoreCase);
        Assert.Equal(ProjectDiskImage.FindBuild(project, "dos-x86"), WatcomMediaAdapter.FindPcBuild(build, names));
        Assert.Equal(ProjectDiskImage.FindBuild(project, "dos-desktop"), WatcomMediaAdapter.FindPanelsBuild(build, names));
    }

    [Theory]
    [InlineData("dos-x86", "some.exe", 0)]
    [InlineData("dos-x86", "ridge.exe", 1)]
    [InlineData("dos-x86", "tracker.exe", 2)]
    [InlineData("dos-desktop", "dwm.exe", 3)]
    public void FatImageMatchesSharedBytes(string platform, string executable, int format)
    {
        byte[] program = [1, 2, 3];
        byte[] companion = [4, 5, 6];
        var path = Path.Combine(_root.FullName, executable);
        File.WriteAllBytes(path, program);
        var ridgefallData = new Dictionary<string, byte[]>();
        var songs = new List<(string Name, byte[] Data)>();
        byte[]? extender = null;
        switch (executable)
        {
            case "ridge.exe":
                File.WriteAllBytes(Path.Combine(_root.FullName, "MAP01.DAT"), companion);
                ridgefallData.Add("MAP01.DAT", companion);
                break;
            case "tracker.exe":
                File.WriteAllBytes(Path.Combine(_root.FullName, "NEONHRZN.CTS"), companion);
                songs.Add(("NEONHRZN.CTS", companion));
                break;
            case "dwm.exe":
                File.WriteAllBytes(Path.Combine(_root.FullName, "DOS32A.EXE"), companion);
                File.WriteAllBytes(Path.Combine(_root.FullName, "ANY.CTS"), companion);
                extender = companion;
                songs.Add(("ANY.CTS", companion));
                break;
        }

        Assert.Equal(ProjectDiskImage.ForPlatform(platform), WatcomMediaAdapter.DefaultMedium);
        Assert.Equal(ProjectDiskImage.ChoicesForPlatform(platform), WatcomMediaAdapter.Choices);
        var medium = WatcomMediaAdapter.Choices[format];
        if (executable == "dwm.exe")
        {
            var room = WatcomMediaAdapter.SongRoom(medium, program.Length);
            File.WriteAllBytes(Path.Combine(_root.FullName, "SKIP.CTS"), new byte[checked((int)room)]);
            var included = Assert.Single(DosPanelsMusic.SongFilesBeside(path, room));
            Assert.Equal("ANY.CTS", included.Name);
            Assert.Equal(companion, included.Data);
        }

        var expected = ProjectDiskImage.Create(platform, path, medium);
        Assert.Equal(expected.Data, WatcomMediaAdapter.CreateImage(medium, path, program, ridgefallData, songs, extender));
    }

    [Fact]
    public void MediaExportRejectsAnEmptyExecutableLikeTheSharedExport()
    {
        var path = Path.Combine(_root.FullName, WatcomMediaAdapter.DefaultProgramName);
        File.WriteAllBytes(path, []);
        var medium = WatcomMediaAdapter.DefaultMedium;

        var shared = Assert.Throws<InvalidDataException>(() => ProjectDiskImage.Create("dos-x86", path, medium));
        var adapter = Assert.Throws<InvalidDataException>(() =>
            WatcomMediaAdapter.CreateImage(medium, path, File.ReadAllBytes(path), new Dictionary<string, byte[]>(), [], null));

        Assert.Equal(shared.Message, adapter.Message);
    }

    private static void AssertCommand(ToolCommand expected, ToolCommand actual)
    {
        Assert.Equal(expected, actual with { Arguments = expected.Arguments, Environment = expected.Environment });
        Assert.Equal(expected.Arguments, actual.Arguments);
        Assert.Equal(expected.Environment, actual.Environment);
    }

    private static void Touch(string path)
    {
        Directory.CreateDirectory(Path.GetDirectoryName(path)!);
        File.WriteAllText(path, "");
    }

    public void Dispose() => _root.Delete(recursive: true);
}
