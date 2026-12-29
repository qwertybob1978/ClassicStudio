using ClassicMacIde.Core.Building;
using ClassicMacIde.Core.Platforms.Dos;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Tests.Building;

public sealed class DosBuildCommandsTests
{
    private const string Repository = @"D:\classic mac";
    private const string Project = @"C:\my project";
    private const string Watcom = @"C:\Open Watcom";
    private const string Kernel = @"C:\FreeRTOS Kernel";
    private const string Dosbox = @"C:\DOSBox-X\dosbox-x.exe";
    private static readonly string Runtime = Path.Combine(Repository, "platforms", "dos", "runtime");

    [Theory]
    [InlineData("hercules", false, false, false)]
    [InlineData("hercules", true, false, true, "-SmokeTest")]
    [InlineData("hercules", false, true, true, "-NoLaunch")]
    [InlineData("hercules", true, true, false, "-SmokeTest")]
    [InlineData("compaq", false, false, true, "-NoLaunch")]
    [InlineData("compaq", true, false, true, "-SmokeTest", "-NoLaunch")]
    public void IdeCommand(string display, bool smokeTest, bool usePcem, bool hasDosbox, params string[] flags)
    {
        var tools = new DosToolchain(Runtime, Watcom, Kernel, hasDosbox ? Dosbox : null);
        var command = DosBuildCommands.CreateIdeCommand(Project, Profile(display), tools, smokeTest, usePcem);

        Assert.Equal("powershell.exe", command.FileName);
        Assert.Equal(
            [
                "-NoProfile", "-ExecutionPolicy", "Bypass", "-File", Path.Combine(Runtime, "build-and-run.ps1"),
                "-ProjectDirectory", Project, .. flags,
            ], command.Arguments);
        Assert.Equal("", command.WorkingDirectory);
        var expectedEnvironment = new Dictionary<string, string>
        {
            ["WATCOM"] = Watcom,
            ["FREERTOS_KERNEL"] = Kernel,
            ["FREERTOSX86_DISPLAY"] = display,
        };
        if (hasDosbox)
        {
            expectedEnvironment["DOSBOX_X"] = Dosbox;
        }
        Assert.Equal(expectedEnvironment, command.Environment);
    }

    [Theory]
    [InlineData(null)]
    [InlineData(Kernel)]
    public void MatrixCommand(string? kernel)
    {
        var tools = new DosToolchain(Runtime, Watcom, kernel, Dosbox);
        var command = DosBuildCommands.CreateMatrixCommand(Project, Profile("hercules"), tools);

        Assert.Equal("powershell.exe", command.FileName);
        Assert.Equal(
            [
                "-NoProfile", "-ExecutionPolicy", "Bypass", "-File", Path.Combine(Runtime, "build-and-run.ps1"),
                "-ProjectDirectory", Project, "-NoLaunch",
            ], command.Arguments);
        Assert.Equal(Project, command.WorkingDirectory);
        var expectedEnvironment = new Dictionary<string, string> { ["WATCOM"] = Watcom };
        if (kernel is not null)
        {
            expectedEnvironment["FREERTOS_KERNEL"] = kernel;
        }
        expectedEnvironment["FREERTOSX86_DISPLAY"] = "hercules";
        Assert.Equal(expectedEnvironment, command.Environment);
    }

    [Fact]
    public void ExportCommand()
    {
        var command = DosBuildCommands.CreateExportCommand(Repository, Project, Profile("compaq"));

        Assert.Equal("cmd.exe", command.FileName);
        Assert.Equal(["/c", Path.Combine(Runtime, "build.bat"), Project], command.Arguments);
        Assert.Equal(Project, command.WorkingDirectory);
        Assert.Equal(new Dictionary<string, string> { ["FREERTOSX86_DISPLAY"] = "compaq" }, command.Environment);
    }

    private static TargetProfile Profile(string display) =>
        FreeRTOSx86TargetProfiles.All.Single(profile => profile.GraphicsBackendId == display);
}

public sealed class DosBuildProjectTests : IDisposable
{
    private readonly DirectoryInfo _project = Directory.CreateTempSubdirectory("cms-dos-build-");
    private string Source => Path.Combine(_project.FullName, "src");

    [Theory]
    [InlineData("retro_game_dos.c", true)]
    [InlineData("ss_mac.c", false)]
    [InlineData("ss_dos.c", false)]
    [InlineData("wp_mac.c", false)]
    [InlineData("wp_dos_text.c", false)]
    [InlineData("md_main.c", false)]
    [InlineData("rl_mac.c", false)]
    [InlineData("dosplayer.c", false)]
    [InlineData("ridge_engine.h", false)]
    [InlineData("ridge.hpp", false)]
    [InlineData("retro_gfx_dos.c", false)]
    [InlineData("retro_gfx_mac.c", false)]
    public void StandaloneBackends(string sourceFile, bool matrixStandalone)
    {
        WriteSource(sourceFile);

        Assert.True(DosBuildCommands.IsStandaloneGame(Source));
        Assert.Equal(matrixStandalone, DosBuildCommands.IsMatrixStandaloneGame(_project.FullName));
    }

    [Fact]
    public void MissingAndUnrelatedSourcesAreNotStandalone()
    {
        Assert.False(DosBuildCommands.IsStandaloneGame(Source));
        Assert.False(DosBuildCommands.IsMatrixStandaloneGame(_project.FullName));

        WriteSource("main.c");

        Assert.False(DosBuildCommands.IsStandaloneGame(Source));
        Assert.False(DosBuildCommands.IsMatrixStandaloneGame(_project.FullName));
    }

    [Theory]
    [InlineData("main.c", "FRTOSGUI.EXE")]
    [InlineData("dosplayer.c", "TRACKER.EXE")]
    [InlineData("ridge_engine.h", "RIDGE.EXE")]
    [InlineData("ridge.hpp", "RIDGE.EXE")]
    public void ProgramName(string sourceFile, string expectedName)
    {
        WriteSource(sourceFile);

        Assert.Equal(expectedName, DosBuildCommands.GetProgramName(Source));
    }

    [Fact]
    public void TrackerProgramTakesPrecedence()
    {
        WriteSource("dosplayer.c");
        WriteSource("ridge_engine.h");

        Assert.Equal("TRACKER.EXE", DosBuildCommands.GetProgramName(Source));
    }

    [Fact]
    public void IdeChecksTheSuppliedSourceDirectory()
    {
        var source = _project.CreateSubdirectory("generated").FullName;
        File.WriteAllText(Path.Combine(source, "retro_game_dos.c"), "");
        File.WriteAllText(Path.Combine(source, "ridge_engine.h"), "");

        Assert.True(DosBuildCommands.IsStandaloneGame(source));
        Assert.Equal("RIDGE.EXE", DosBuildCommands.GetProgramName(source));
        Assert.False(DosBuildCommands.IsMatrixStandaloneGame(_project.FullName));
    }

    public void Dispose() => _project.Delete(recursive: true);

    private void WriteSource(string fileName)
    {
        var source = _project.CreateSubdirectory("src");
        File.WriteAllText(Path.Combine(source.FullName, fileName), "");
    }
}
