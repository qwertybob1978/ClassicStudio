using ClassicMacIde.Core.Platforms;
using ClassicMacIde.Core.Platforms.Dos;
using ClassicMacIde.Core.Platforms.Emulators;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Tests;

public sealed class Box86RunnerTests
{
    private static TargetProfile Compaq => FreeRTOSx86TargetProfiles.All.Single(profile => profile.GraphicsBackendId == "compaq");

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
    public void TheCompaqPanelsDesktopRunsIn86Box()
    {
        var profile = DosDesktopRetroPlatform.Profiles.Single(item => item.Id == DosDesktopRetroPlatform.CompaqProfileId);
        Assert.IsType<Box86Runner>(EmulatorRunners.For(profile));
        var version = DesignerPlatforms.For("dos-desktop").Versions[0];
        Assert.Contains(version.Hardware, item => item.Id == profile.Id);
    }

    /// <summary>The settings memory carries the checksum the BIOS verifies, so a new machine boots without a prompt.</summary>
    [Fact]
    public void TheSettingsMemoryIsValid()
    {
        var cmos = Box86Runner.CreateCmos();
        var sum = cmos[0x10..0x2E].Sum(value => value);
        Assert.Equal(sum, (cmos[0x2E] << 8) | cmos[0x2F]);
        Assert.Equal(0x40, cmos[0x10]);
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
