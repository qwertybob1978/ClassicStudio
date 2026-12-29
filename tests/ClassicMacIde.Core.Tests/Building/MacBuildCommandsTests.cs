using ClassicMacIde.Core.Building;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Tests.Building;

public sealed class MacBuildCommandsTests
{
    private const string Repository = @"D:\classic mac";
    private const string Project = @"C:\my project";
    private const string Source = @"C:\my project\src";
    private const string Build = @"C:\my project\build\mac";
    private const string Retro68 = "$HOME/retro68-build/toolchain";

    [Theory]
    [InlineData(false)]
    [InlineData(true)]
    public void IdeMiniVmacCommand(bool runTests)
    {
        var profile = MacTargetProfiles.All.Single(profile => profile.Id == "mac-se-68k");
        var environment = new Dictionary<string, string> { ["MINIVMAC_DIR"] = @"C:\Mini vMac" };
        var command = MacBuildCommands.CreateIdeCommand(Repository, profile, Source, Build, Retro68, environment,
            wslDistribution: "Ubuntu", testRequestPath: runTests ? @"C:\bridge\request.txt" : null,
            telemetryPath: runTests ? @"C:\bridge\telemetry.txt" : null);

        string[] mailbox = runTests ? ["-TestRequestPath", @"C:\bridge\request.txt", "-TelemetryPath", @"C:\bridge\telemetry.txt"] : [];
        Assert.Equal("powershell.exe", command.FileName);
        Assert.Equal(
            [
                "-NoProfile", "-ExecutionPolicy", "Bypass", "-File",
                Path.Combine(Repository, "scripts", "windows", "build-and-run-mac-se.ps1"),
                "-TargetProfileId", "mac-se-68k", "-Emulator", "MiniVmac", "-GuestScreenWidth", "512", "-GuestScreenHeight", "342",
                "-SourceDirectory", Source, "-BuildDirectory", Build, "-AppName", "DesignerForm",
                .. mailbox, "-Retro68Toolchain", Retro68,
            ], command.Arguments);
        Assert.Equal(Repository, command.WorkingDirectory);
        Assert.Same(environment, command.Environment);
    }

    [Theory]
    [InlineData(false)]
    [InlineData(true)]
    public void IdeBasiliskCommand(bool buildOnly)
    {
        var profile = MacTargetProfiles.All.Single(profile => profile.Id == "mac-color-classic-68k");
        var environment = new Dictionary<string, string> { ["BASILISK_DIR"] = @"C:\Basilisk II" };
        var command = MacBuildCommands.CreateIdeCommand(Repository, profile, Source, Build, Retro68, environment,
            wslDistribution: "Custom Ubuntu", buildOnly: buildOnly, emulator: MacEmulator.BasiliskII,
            basiliskSerialA: "COM3", basiliskSerialB: "COM4", diskImagePath: @"C:\Mac images\System.dsk",
            romImagePath: @"C:\Mac images\Mac.rom");

        string[] buildFlag = buildOnly ? ["-BuildOnly"] : [];
        Assert.Equal("powershell.exe", command.FileName);
        Assert.Equal(
            [
                "-NoProfile", "-ExecutionPolicy", "Bypass", "-File",
                Path.Combine(Repository, "scripts", "windows", "build-and-run-mac-se.ps1"),
                "-TargetProfileId", "mac-color-classic-68k", "-Emulator", "BasiliskII",
                "-GuestScreenWidth", "512", "-GuestScreenHeight", "384",
                "-DiskImagePath", @"C:\Mac images\System.dsk", "-RomImagePath", @"C:\Mac images\Mac.rom",
                "-BasiliskSerialA", "COM3", "-BasiliskSerialB", "COM4",
                "-SourceDirectory", Source, "-BuildDirectory", Build, "-AppName", "DesignerForm",
                .. buildFlag, "-WslDistribution", "Custom Ubuntu", "-Retro68Toolchain", Retro68,
            ], command.Arguments);
        Assert.Equal(Repository, command.WorkingDirectory);
        Assert.Same(environment, command.Environment);
    }

    [Fact]
    public void ExportCommand()
    {
        var profile = MacTargetProfiles.All.Single(profile => profile.Id == "mac-color-classic-68k");
        var environment = new Dictionary<string, string> { ["MAC_IMAGES_DIR"] = @"C:\Mac images" };
        var command = MacBuildCommands.CreateExportCommand(Repository, Project, profile, Retro68, environment);

        Assert.Equal("powershell.exe", command.FileName);
        Assert.Equal(
            [
                "-NoProfile", "-ExecutionPolicy", "Bypass", "-File",
                Path.Combine(Repository, "scripts", "windows", "build-and-run-mac-se.ps1"),
                "-TargetProfileId", "mac-color-classic-68k", "-SourceDirectory", Path.Combine(Project, "src"),
                "-BuildDirectory", Path.Combine(Project, "build"), "-AppName", "DesignerForm",
                "-Retro68Toolchain", Retro68, "-BuildOnly",
            ], command.Arguments);
        Assert.Equal(Project, command.WorkingDirectory);
        Assert.Same(environment, command.Environment);
    }

    [Theory]
    [InlineData("add_application (\n  My_App2 main.c)", "My_App2")]
    [InlineData("project(OtherApp)", "DesignerForm")]
    public void MatrixCommand(string cmakeContents, string appName)
    {
        var name = MacBuildCommands.GetAppName(cmakeContents);
        var command = MacBuildCommands.CreateMatrixCommand(Repository, Project, Source, name, "Custom Ubuntu", Retro68);

        Assert.Equal("wsl.exe", command.FileName);
        Assert.Equal(
            [
                "-d", "Custom Ubuntu", "-e", "bash", "/mnt/d/classic mac/scripts/wsl/build-hello-mac.sh",
                "/mnt/c/my project/src", "/mnt/c/my project/build/mac", appName, Retro68,
            ], command.Arguments);
        Assert.Equal(Project, command.WorkingDirectory);
        Assert.Null(command.Environment);
    }
}
