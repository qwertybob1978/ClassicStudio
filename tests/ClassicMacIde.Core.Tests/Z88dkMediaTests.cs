using System.Globalization;
using ClassicMacIde.Core.Platforms;
using ClassicMacIde.Core.Platforms.Emulators;
using ClassicMacIde.Core.Platforms.Source;
using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Platforms.Z88dk;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Tests;

public sealed class Z88dkMediaTests : IDisposable
{
    private readonly DirectoryInfo _root = Directory.CreateTempSubdirectory("cms-z88dk-media-");

    public void Dispose() => _root.Delete(recursive: true);

    [Theory]
    [InlineData("cpc6128", false)]
    [InlineData("cpc464", true)]
    public void CpcUsesTheCompilerDiskAndCapriceLaunch(string profileId, bool executableInProject)
    {
        var plan = Plan(RetroMachines.CpcId, profileId);
        Assert.Equal(plan.RunPath, CpcMedia.RunPath(plan.ProgramPath));
        Assert.Null(ProjectDiskImage.ForPlatform(RetroMachines.CpcId));

        var executable = executableInProject ? "cap32.exe" : Path.Combine(_root.FullName, "caprice32", "cap32.exe");
        var launch = CpcMedia.CreateLaunch(executable, _root.FullName, plan.EmulatorPath,
            MachineArguments(RetroMachines.CpcId, profileId));
        AssertLaunch(LegacyLaunch(executable, plan.EmulatorPath, profileId), launch);
    }

    [Theory]
    [InlineData("sorcerer-32k")]
    [InlineData("sorcerer-48k")]
    public void SorcererQuickloadMatchesThePostBuildFileAndMameLaunch(string profileId)
    {
        var plan = Plan(RetroMachines.SorcererId, profileId);
        var program = new byte[] { 1, 2, 0xFE };
        File.WriteAllBytes(plan.ProgramPath, program);
        File.WriteAllText(Path.ChangeExtension(plan.ProgramPath, ".map"), "__BSS_END_tail = $0200 ; const, public");
        Assert.Single(plan.PostSteps!)();

        Assert.Equal(plan.RunPath, SorcererMedia.RunPath(plan.ProgramPath));
        Assert.Equal(File.ReadAllBytes(plan.EmulatorPath),
            SorcererMedia.CreateQuickload(Path.GetFileNameWithoutExtension(plan.ProgramPath), program));
        Assert.Null(ProjectDiskImage.ForPlatform(RetroMachines.SorcererId));

        var executable = Path.Combine(_root.FullName, "mame", "mame.exe");
        var launch = SorcererMedia.CreateLaunch(executable, _root.FullName, plan.EmulatorPath,
            MachineArguments(RetroMachines.SorcererId, profileId), ToolDirectories.Environment("MAME_ROMS"));
        AssertLaunch(LegacyLaunch(executable, plan.EmulatorPath, profileId), launch);
    }

    [Theory]
    [InlineData("trs80-model4", false)]
    [InlineData("trs80-model4p", true)]
    public void Trs80MatchesBothPostBuildFilesAndRetainsSavedSheets(string profileId, bool hasPreviousDisk)
    {
        var plan = Plan(RetroMachines.Trs80Id, profileId);
        var boot = new byte[] { 0xF3, 0xC3, 0x01, 0x43 };
        var program = Enumerable.Range(0, 257).Select(value => (byte)value).ToArray();
        File.WriteAllBytes(plan.ProgramPath, program);
        File.WriteAllText(Path.ChangeExtension(plan.ProgramPath, ".map"), "__BSS_END_tail = $5000 ; const, public");
        var bootPath = Path.Combine(Path.GetDirectoryName(plan.ProgramPath)!, "trs80m4_boot.boot");
        Assert.Equal(bootPath, Trs80Media.BootPath(Path.GetDirectoryName(plan.ProgramPath)!));
        File.WriteAllBytes(bootPath, boot);

        byte[]? previousDisk = null;
        var sheet = Trs80Disk.HeaderSize + 20 * Trs80Disk.SectorsPerTrack * Trs80Disk.SectorSize;
        if (hasPreviousDisk)
        {
            previousDisk = Trs80Disk.Create(boot, [1]);
            previousDisk[sheet] = 0x46;
            File.WriteAllBytes(plan.EmulatorPath, previousDisk);
        }

        Assert.Single(plan.PostSteps!)();

        var commandPath = Path.ChangeExtension(plan.ProgramPath, ".cmd");
        Assert.Equal(plan.RunPath, Trs80Media.RunPath(plan.ProgramPath));
        Assert.Equal(commandPath, Trs80Media.CommandPath(plan.ProgramPath));
        var (image, command) = Trs80Media.CreateMedia(boot, program, previousDisk);
        Assert.Equal(File.ReadAllBytes(plan.EmulatorPath), image);
        Assert.Equal(File.ReadAllBytes(commandPath), command);
        if (previousDisk is not null)
        {
            Assert.Equal(previousDisk[sheet], image[sheet]);
        }

        var sharedMedium = ProjectDiskImage.ForPlatform(RetroMachines.Trs80Id)!;
        Assert.Equal(sharedMedium, Trs80Media.Medium);
        Assert.Equal(sharedMedium.ToFlux(image), Trs80Media.ToFlux(image));

        const string Executable = "trs80gp.exe";
        var launch = Trs80Media.CreateLaunch(Executable, _root.FullName, plan.EmulatorPath,
            MachineArguments(RetroMachines.Trs80Id, profileId));
        AssertLaunch(LegacyLaunch(Executable, plan.EmulatorPath, profileId), launch);
    }

    [Theory]
    [InlineData("cpc6128", 0xA6FC)]
    [InlineData("sorcerer-32k", 0x7E00)]
    [InlineData("sorcerer-48k", 0xBE00)]
    [InlineData("trs80-model4", 0xF000)]
    [InlineData("osborne1-sd", 0xD000)]
    public void MapChecksMatchTheSharedMemoryBoundsAndDiagnostics(string profileId, int memoryTop)
    {
        var profile = TargetProfileCatalog.Find(profileId)!;
        var ram = RetroMachines.Find(profile.PlatformId)!.Profile(profileId).RamKilobytes;
        var mapPath = Path.Combine(_root.FullName, "probe.map");
        Action legacyCheck = profile.PlatformId switch
        {
            RetroMachines.CpcId => () => RetroMachines.CheckCpcSize(mapPath),
            RetroMachines.SorcererId => () => RetroMachines.CheckSorcererSize(mapPath, profileId),
            RetroMachines.Trs80Id => () => Trs80Disk.CheckSize(mapPath),
            _ => () => RetroMachines.CheckOsborneSize(mapPath),
        };
        Action<IEnumerable<string>> check = profile.PlatformId switch
        {
            RetroMachines.CpcId => CpcMedia.CheckSize,
            RetroMachines.SorcererId => lines => SorcererMedia.CheckSize(lines, ram),
            RetroMachines.Trs80Id => Trs80Media.CheckSize,
            _ => OsborneMedia.CheckSize,
        };

        string[] ignored = ["other_symbol = $FFFF ; const, public"];
        File.WriteAllLines(mapPath, ignored);
        legacyCheck();
        check(ignored);

        string[] atLimit = [.. ignored, MapLine(memoryTop)];
        File.WriteAllLines(mapPath, atLimit);
        legacyCheck();
        check(atLimit);

        string[] tooLarge = [.. ignored, MapLine(memoryTop + 1)];
        File.WriteAllLines(mapPath, tooLarge);
        Assert.Equal(Assert.Throws<InvalidDataException>(legacyCheck).Message,
            Assert.Throws<InvalidDataException>(() => check(tooLarge)).Message);
    }

    [Theory]
    [InlineData(false, true)]
    [InlineData(true, false)]
    [InlineData(true, true)]
    public void CpmMatchesThePlanAndWritesTheSameDataDisk(bool hasCompiler, bool hasSystemDisk)
    {
        var compiler = _root.CreateSubdirectory("z88dk");
        if (hasCompiler)
        {
            compiler.CreateSubdirectory("lib/config");
            compiler.CreateSubdirectory("bin");
        }

        var system = Path.Combine(_root.FullName, "system.d71");
        if (hasSystemDisk)
        {
            File.WriteAllBytes(system, [1]);
        }

        const string PlatformId = "cpm-z80";
        const string ProfileId = "c128-cpm";
        const string ProjectName = "Long CP/M Name";
        var plan = Plan(PlatformId, ProfileId, ProjectName, variable => variable switch
        {
            "Z88DK_HOME" => compiler.FullName,
            "CPM128_SYSTEM_DISK" => system,
            _ => null,
        });

        var selectedSystem = hasCompiler && hasSystemDisk ? system : null;
        var paths = CpmMedia.SelectRunMedia(plan.ProgramPath, selectedSystem);
        Assert.Equal((plan.RunPath, plan.SystemDiskPath, plan.RunnerPlatformId), paths);

        if (paths.RunPath is null)
        {
            Assert.Null(plan.RunnerPlatformId);
            Assert.Empty(plan.PostSteps!);
            return;
        }

        var bytes = new byte[] { 0xC9, 0xAB };
        File.WriteAllBytes(plan.ProgramPath, bytes);
        Assert.Single(plan.PostSteps!)();
        var disk = CpmMedia.CreateDisk(SourceBuildPlan.ProgramNameFor(ProjectName), bytes);
        Assert.Equal(File.ReadAllBytes(plan.EmulatorPath), disk);
        Assert.Equal(ProjectDiskImage.Create(PlatformId, plan.ProgramPath).Data, disk);
        Assert.Equal(ProjectDiskImage.ForPlatform(PlatformId), CpmMedia.Medium);
    }

    [Fact]
    public void CpmSystemDiskSelectionMatchesConfiguredAndLocalLookup()
    {
        var configured = Path.Combine(_root.FullName, "configured.d71");
        var local = _root.CreateSubdirectory(".local-tools/cpm128");
        var first = Path.Combine(local.FullName, "a-system.d71");
        var second = Path.Combine(local.FullName, "B-system.d71");
        string[] candidates = [second, first];
        File.WriteAllBytes(second, [1]);
        File.WriteAllBytes(first, [2]);

        Assert.Equal(SourceBuildPlan.LocateCpmSystemDisk(_root.FullName, _ => configured),
            CpmMedia.SelectSystemDisk(null, candidates));

        File.WriteAllBytes(configured, [3]);
        Assert.Equal(SourceBuildPlan.LocateCpmSystemDisk(_root.FullName, _ => configured),
            CpmMedia.SelectSystemDisk(configured, candidates));
    }

    [Theory]
    [InlineData("c128-cpm")]
    [InlineData("c128-dcr-ntsc-vdcmono")]
    public void CpmDataDiskLaunchMatchesVice(string profileId)
    {
        var profile = TargetProfileCatalog.Find(profileId)!;
        var vice = new ViceRunner("c128");
        Assert.True(vice.Supports(profile));
        Assert.Equal(vice.Supports(profile), CpmMedia.Supports(profile));
        var request = new EmulatorRunRequest(_root.FullName, "program.D81", profile, "system.d71");
        var launch = CpmMedia.TryCreateLaunch("x128.exe", request, C128Graphics.OptionsForProfile(request.Profile.Id));
        Assert.NotNull(launch);
        AssertLaunch(vice.CreateLaunch("x128.exe", request), launch);

        Assert.Null(CpmMedia.TryCreateLaunch("x128.exe", request with { SystemDiskPath = null }, C128Graphics.OptionsForProfile(request.Profile.Id)));
        Assert.Null(CpmMedia.TryCreateLaunch("x128.exe", request with { ProgramPath = "program.com" }, C128Graphics.OptionsForProfile(request.Profile.Id)));
    }

    [Theory]
    [InlineData("c128-cpm")]
    [InlineData("c128-dcr-ntsc-vdcmono")]
    public void CpmSystemImageBootsByItselfAsTheSharedRunnerDoes(string profileId)
    {
        var profile = TargetProfileCatalog.Find(profileId)!;
        var request = new EmulatorRunRequest(_root.FullName, "cpm.D71", profile);
        var launch = CpmMedia.TryCreateLaunch("x128.exe", request, C128Graphics.OptionsForProfile(profileId));

        Assert.NotNull(launch);
        Assert.Equal(
            ["-default", .. C128Graphics.OptionsForProfile(profileId), "-8", "cpm.D71", "-drive8type", "1571", "-drive8truedrive",
                "-keybuf", "boot\n"],
            launch.Arguments);
        AssertLaunch(new ViceRunner("c128").CreateLaunch("x128.exe", request), launch);
    }

    private SourceBuildPlan Plan(string platformId, string profileId, string name = "Probe",
        Func<string, string?>? environment = null)
    {
        var sources = _root.CreateSubdirectory("src");
        File.WriteAllText(Path.Combine(sources.FullName, "main.c"), "int main(void) { return 0; }");
        _root.CreateSubdirectory("build");
        return SourceBuildPlan.Create(platformId, profileId, name, _root.FullName, _root.FullName, environment ?? (_ => null));
    }

    private EmulatorLaunch LegacyLaunch(string executable, string mediaPath, string profileId)
    {
        var profile = TargetProfileCatalog.Find(profileId)!;
        return EmulatorRunners.For(profile)!.CreateLaunch(executable, new EmulatorRunRequest(_root.FullName, mediaPath, profile));
    }

    private static IReadOnlyList<string> MachineArguments(string platformId, string profileId) =>
        RetroMachines.Find(platformId)!.Profile(profileId).EmulatorArguments;

    private static string MapLine(int address) =>
        string.Create(CultureInfo.InvariantCulture, $"__BSS_END_tail = ${address:X} ; const, public");

    private static void AssertLaunch(EmulatorLaunch expected, EmulatorLaunch actual)
    {
        Assert.Equal(expected.FileName, actual.FileName);
        Assert.Equal(expected.Arguments, actual.Arguments);
        Assert.Equal(expected.WorkingDirectory, actual.WorkingDirectory);
    }
}
