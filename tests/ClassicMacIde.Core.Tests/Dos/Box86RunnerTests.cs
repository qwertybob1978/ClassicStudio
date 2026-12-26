using ClassicMacIde.Core.Platforms.Dos;
using ClassicMacIde.Core.Platforms.Emulators;

namespace ClassicMacIde.Core.Tests;

public sealed class Box86RunnerTests
{
    private static MacTargetProfile Compaq => FreeRTOSx86TargetProfiles.All.Single(profile => profile.GraphicsBackendId == "compaq");

    [Fact]
    public void OnlyTheCompaqRunsIn86Box()
    {
        Assert.IsType<Box86Runner>(EmulatorRunners.For(Compaq));
        Assert.DoesNotContain(FreeRTOSx86TargetProfiles.All.Where(profile => profile.GraphicsBackendId != "compaq"), new Box86Runner().Supports);
    }

    [Fact]
    public void TheMachineIsAPortable386BootingItsFloppy()
    {
        var config = Box86Runner.CreateConfig();
        Assert.Contains("machine = portableiii386", config);
        Assert.Contains("fdd_01_fn = boot.img", config);
    }

    [Fact]
    public void MissingRomsAreNamed()
    {
        var folder = Directory.CreateTempSubdirectory("cms-86box-");
        try
        {
            var request = new EmulatorRunRequest(folder.FullName, Path.Combine(folder.FullName, "GAME.EXE"), Compaq);
            var error = Assert.Throws<InvalidOperationException>(() => new Box86Runner().CreateLaunch(Path.Combine(folder.FullName, "86Box.exe"), request));
            Assert.Contains("portableiii", error.Message);
        }
        finally
        {
            folder.Delete(recursive: true);
        }
    }
}
