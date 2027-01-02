using ClassicMacIde.Core.Platforms;
using ClassicMacIde.Core.Platforms.Emulators;
using ClassicMacIde.Core.Platforms.Source;
using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Platforms.Z88dk;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Tests;

[CollectionDefinition("Osborne tool settings", DisableParallelization = true)]
public sealed class OsborneToolSettings;

[Collection("Osborne tool settings")]
public sealed class Z88dkOsborneMediaTests : IDisposable
{
    private readonly DirectoryInfo _root = Directory.CreateTempSubdirectory("cms-osborne-media-");

    public void Dispose() => _root.Delete(recursive: true);

    [Theory]
    [InlineData("osborne1-sd", false)]
    [InlineData("osborne1-dd", true)]
    public void ImdPackagingAndMameDriveSelectionMatchTheSharedCode(string profileId, bool doubleDensity)
    {
        var media = doubleDensity ? OsborneMedia.DoubleDensity : OsborneMedia.SingleDensity;
        var sharedMedia = ProjectDiskImage.ChoicesForPlatform(RetroMachines.OsborneId);
        Assert.Equal([OsborneMedia.SingleDensity, OsborneMedia.DoubleDensity], sharedMedia);
        Assert.Equal(doubleDensity, OsborneMedia.IsDoubleDensity(profileId));

        var systemPath = Path.Combine(_root.FullName, "owner.img");
        var rawSystem = new byte[media.RawSize];
        rawSystem[0] = 0xC3;
        File.WriteAllBytes(systemPath, rawSystem);
        var savedSettings = ToolDirectories.Settings;
        ToolDirectories.Configure(new Dictionary<string, string>(savedSettings, StringComparer.Ordinal)
        {
            ["osborne-system-disk"] = systemPath,
        });

        try
        {
            var profile = TargetProfileCatalog.Find(profileId)!;
            var machine = RetroMachines.Find(RetroMachines.OsborneId)!;
            var sources = _root.CreateSubdirectory("src");
            File.WriteAllText(Path.Combine(sources.FullName, "main.c"), "int main(void) { return 0; }");
            _root.CreateSubdirectory("build");
            var plan = SourceBuildPlan.Create(machine.PlatformId, profileId, "Long Program Name",
                _root.FullName, _root.FullName, _ => null);
            var program = new byte[] { 1, 2, 0xC9 };
            File.WriteAllBytes(plan.ProgramPath, program);
            File.WriteAllText(Path.ChangeExtension(plan.ProgramPath, ".map"), "__BSS_END_tail = $0200 ; const, public");
            Assert.Single(plan.PostSteps!)();

            Assert.Equal(plan.RunPath, OsborneMedia.RunPath(plan.ProgramPath));
            var systemTracks = OsborneDisk.ReadSystemTracks(systemPath, doubleDensity);
            var name = Path.GetFileNameWithoutExtension(plan.ProgramPath);
            var bootable = OsborneMedia.CreateDisk(name, program, doubleDensity, systemTracks);
            Assert.Equal(File.ReadAllBytes(plan.EmulatorPath), bootable);
            var medium = sharedMedia[doubleDensity ? 1 : 0];
            Assert.Equal(ProjectDiskImage.Create(machine.PlatformId, plan.ProgramPath, medium).Data, bootable);
            Assert.Equal(medium.ToFlux(bootable), OsborneMedia.ToFlux(bootable));

            CompareLaunch(bootable);
            var dataDisk = OsborneMedia.CreateDisk(name, program, doubleDensity, systemTracks: null);
            Assert.Equal(OsborneDisk.Create(name, program, doubleDensity), dataDisk);
            File.WriteAllBytes(plan.EmulatorPath, dataDisk);
            CompareLaunch(dataDisk);

            File.Delete(plan.EmulatorPath);
            CompareLaunch(null);

            void CompareLaunch(byte[]? image)
            {
                var executable = Path.Combine(_root.FullName, "mame", "mame.exe");
                var request = new EmulatorRunRequest(_root.FullName, plan.EmulatorPath, profile);
                var sharedLaunch = EmulatorRunners.For(profile)!.CreateLaunch(executable, request);
                var launch = OsborneMedia.CreateLaunch(executable, _root.FullName, plan.EmulatorPath,
                    machine.Profile(profileId).EmulatorArguments, ToolDirectories.Environment("MAME_ROMS"), systemPath, image);
                Assert.Equal(sharedLaunch.FileName, launch.FileName);
                Assert.Equal(sharedLaunch.Arguments, launch.Arguments);
                Assert.Equal(sharedLaunch.WorkingDirectory, launch.WorkingDirectory);
            }
        }
        finally
        {
            ToolDirectories.Configure(savedSettings);
        }
    }
}
