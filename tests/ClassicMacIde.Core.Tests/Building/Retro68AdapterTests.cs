using System.Buffers.Binary;
using ClassicMacIde.Core.Building;
using ClassicMacIde.Core.Mac;
using ClassicMacIde.Core.Platforms.Retro68;
using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Tests.Building;

public sealed class Retro68AdapterTests : IDisposable
{
    private readonly DirectoryInfo _root = Directory.CreateTempSubdirectory("cms-retro68-adapter-");

    [Theory]
    [InlineData("mac-se-68k", MacEmulator.MiniVmac, true, true, true)]
    [InlineData("mac-plus-68k", MacEmulator.MiniVmac, true, true, false)]
    [InlineData("mac-se-68k", MacEmulator.MiniVmac, true, false, false)]
    [InlineData("mac-se-68k", MacEmulator.MiniVmac, false, true, false)]
    [InlineData("mac-color-classic-68k", MacEmulator.BasiliskII, true, true, false)]
    public void CommandMatchesExistingBootAndBuildDecisions(string profileId, MacEmulator emulator,
        bool hasDisk, bool hasRom, bool guestTest)
    {
        var workspace = _root.FullName;
        var source = Path.Combine(workspace, "src");
        var build = Path.Combine(workspace, "build");
        var images = Path.Combine(workspace, "Mac images");
        var system = profileId == "mac-plus-68k" ? MacBootDisks.SystemSevenZeroOne : MacBootDisks.SystemSevenFiveFive;
        var disk = Path.Combine(images, system);
        var rom = Path.Combine(images, MacBootDisks.DefaultRomRelativePath(profileId)!.Replace('/', Path.DirectorySeparatorChar));
        var media = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        if (hasDisk)
        {
            media.Add(disk);
        }
        if (hasRom)
        {
            media.Add(rom);
        }
        if (!hasDisk)
        {
            media.Add(Path.Combine(images, MacBootDisks.SystemSevenZeroOne));
        }

        foreach (var path in media)
        {
            Touch(path);
        }

        var expectedBoot = MacBootDisks.Select(profileId, images);
        var boot = Retro68BuildAdapter.SelectBootSetup(profileId, images, media);
        Assert.Equal(expectedBoot, boot);
        var profile = MacTargetProfiles.All.Single(profile => profile.Id == profileId);
        Assert.Equal(MacBuildRunCommand.IsSupportedCombination(profile, emulator), Retro68BuildAdapter.SupportsRun(profile, emulator));
        var request = guestTest ? Path.Combine(workspace, "request.txt") : null;
        var telemetry = guestTest ? Path.Combine(workspace, "telemetry.txt") : null;
        var environment = new Dictionary<string, string> { ["MAC_IMAGES_DIR"] = images };
        var distribution = emulator == MacEmulator.MiniVmac ? "Ubuntu" : "Custom Ubuntu";
        const string toolchain = "$HOME/retro68-build/toolchain";
        var expected = MacBuildCommands.CreateIdeCommand(workspace, profile, source, build, toolchain, environment,
            distribution, buildOnly: !expectedBoot.IsComplete, request, telemetry, emulator,
            emulator == MacEmulator.BasiliskII ? "COM3" : null, emulator == MacEmulator.BasiliskII ? "COM4" : null,
            expectedBoot.DiskPath, expectedBoot.RomPath);

        var actual = Retro68BuildAdapter.CreateIdeCommand(workspace, profile, source, build, toolchain, environment,
            distribution, emulator, boot, request, telemetry, "COM3", "COM4");
        Assert.Equal(expected, actual with { Arguments = expected.Arguments });
        Assert.Equal(expected.Arguments, actual.Arguments);
    }

    [Theory]
    [InlineData(MacEmulator.MiniVmac, false, false, true)]
    [InlineData(MacEmulator.MiniVmac, true, false, false)]
    [InlineData(MacEmulator.MiniVmac, false, true, false)]
    [InlineData(MacEmulator.BasiliskII, false, false, false)]
    public void GuestTestingKeepsCurrentIdeRestrictions(MacEmulator emulator, bool standalone, bool lvgl, bool expected) =>
        Assert.Equal(expected, Retro68BuildAdapter.SupportsGuestTest(emulator, standalone, lvgl));

    [Theory]
    [InlineData(false, false)]
    [InlineData(false, true)]
    [InlineData(true, true)]
    public void BuildArtifactFallsBackToLegacyDirectory(bool hasCurrent, bool hasLegacy)
    {
        var project = Path.Combine(_root.FullName, "App.cmideproj");
        var current = Path.Combine(_root.FullName, "build", "DesignerForm.dsk");
        var legacy = Path.Combine(_root.FullName, ".build", "DesignerForm.dsk");
        var existing = new HashSet<string>(StringComparer.Ordinal);
        if (hasCurrent)
        {
            existing.Add(current);
        }
        if (hasLegacy)
        {
            existing.Add(legacy);
        }
        foreach (var path in existing)
        {
            Touch(path);
        }

        Assert.Equal(ProjectDiskImage.FindBuild(project, "mac"), Retro68MediaAdapter.FindBuild(_root.FullName, existing));
    }

    [Theory]
    [InlineData(0)]
    [InlineData(1)]
    [InlineData(2)]
    public void RawHfsValidationMatchesSharedMedia(int format)
    {
        Assert.Equal(ProjectDiskImage.ForPlatform("mac"), Retro68MediaAdapter.DefaultMedium);
        Assert.Equal(ProjectDiskImage.ChoicesForPlatform("mac"), Retro68MediaAdapter.Choices);
        var medium = Retro68MediaAdapter.Choices[format];
        var image = Path.Combine(_root.FullName, "Application.dsk");
        var data = new byte[medium.Size];
        "BD"u8.CopyTo(data.AsSpan(1024));
        File.WriteAllBytes(image, data);

        Assert.True(Retro68MediaAdapter.IsRawHfsImage(medium, ProjectDiskImage.Create("mac", image, medium).Data));

        File.WriteAllBytes(image, data[..^1]);
        Assert.Throws<InvalidDataException>(() => ProjectDiskImage.Create("mac", image, medium));
        Assert.False(Retro68MediaAdapter.IsRawHfsImage(medium, data.AsSpan(0, data.Length - 1)));

        data[1025] = 0;
        File.WriteAllBytes(image, data);
        Assert.Throws<InvalidDataException>(() => ProjectDiskImage.Create("mac", image, medium));
        Assert.False(Retro68MediaAdapter.IsRawHfsImage(medium, data));
    }

    [Theory]
    [InlineData(false)]
    [InlineData(true)]
    public async Task CompactFloppyMatchesSharedConversion(bool hasDataAtTail)
    {
        var data = new byte[819_200];
        "BD"u8.CopyTo(data.AsSpan(1024));
        BinaryPrimitives.WriteUInt16BigEndian(data.AsSpan(1024 + 14), 3);
        BinaryPrimitives.WriteUInt16BigEndian(data.AsSpan(1024 + 16), 1000);
        BinaryPrimitives.WriteUInt16BigEndian(data.AsSpan(1024 + 18), 1594);
        BinaryPrimitives.WriteInt32BigEndian(data.AsSpan(1024 + 20), 512);
        BinaryPrimitives.WriteUInt16BigEndian(data.AsSpan(1024 + 28), 4);
        BinaryPrimitives.WriteUInt16BigEndian(data.AsSpan(1024 + 34), hasDataAtTail ? (ushort)1592 : (ushort)1593);
        data[1536] = 0x80;
        if (hasDataAtTail)
        {
            data[1536 + 1000 / 8] = 0x80;
        }

        var path = Path.Combine(_root.FullName, "My Application.dsk");
        File.WriteAllBytes(path, data);
        var original = ProjectDiskImage.Create("mac", path);
        if (hasDataAtTail)
        {
            var expectedError = await Assert.ThrowsAsync<InvalidDataException>(() =>
                ProjectDiskImage.CreateFromBuildAsync("mac", path, ProjectDiskImage.Macintosh400));
            var actualError = Assert.Throws<InvalidDataException>(() => Retro68MediaAdapter.CompactFloppy(original));
            Assert.Equal(expectedError.Message, actualError.Message);
            return;
        }

        var expected = await ProjectDiskImage.CreateFromBuildAsync("mac", path, ProjectDiskImage.Macintosh400);
        var actual = Retro68MediaAdapter.CompactFloppy(original);
        Assert.Equal(expected, actual with { Data = expected.Data });
        Assert.Equal(expected.Data, actual.Data);
    }

    [Fact]
    public async Task SuperDrivePlanUsesTheMacBinaryRequiredByTheSharedPath()
    {
        var disk = Path.Combine(_root.FullName, "My Application.dsk");
        var expected = await Assert.ThrowsAsync<FileNotFoundException>(() =>
            ProjectDiskImage.CreateFromBuildAsync("mac", disk, ProjectDiskImage.Macintosh1440));
        var actual = Retro68MediaAdapter.PlanSuperDriveImage(disk, Retro68MediaAdapter.SuperDriveMedium);
        Assert.Equal(expected.FileName, actual.MacBinaryPath);
        Assert.Equal("Application.dsk", actual.ImageFileName);
        Assert.Equal(ProjectDiskImage.Macintosh1440.Size / 1024, actual.SizeKb);
    }

    [Theory]
    [InlineData(false)]
    [InlineData(true)]
    public void DeploymentUsesNewestApplicationFromTheFirstUsableBuildDirectory(bool hasCurrentApp)
    {
        var project = Path.Combine(_root.FullName, "App.cmideproj");
        var current = MacBuildCleaner.BuildDirectoryFor(project);
        var legacy = Path.Combine(_root.FullName, ".build");
        var date = new DateTime(2020, 1, 1, 0, 0, 0, DateTimeKind.Utc);
        foreach (var (directory, name, age) in new (string, string, int)[]
        {
            (current, "Unused.code.bin", 5), (current, "Unused.rsrc.bin", 4), (legacy, "Fallback.bin", 3),
        })
        {
            WriteCandidate(directory, name, date.AddDays(age));
        }

        if (hasCurrentApp)
        {
            WriteCandidate(current, "Preferred.bin", date.AddDays(2));
            WriteCandidate(current, "Earlier.bin", date.AddDays(1));
        }

        var expected = HfsImageDeployer.FindMacBinary(current) ?? HfsImageDeployer.FindMacBinary(legacy);
        Assert.Equal(new[] { current, legacy }, Retro68MediaAdapter.BuildDirectories(_root.FullName));
        Assert.Equal(expected, Retro68MediaAdapter.FindDeploymentBinary(Candidates(current), Candidates(legacy)));
    }

    private static IEnumerable<(string Path, DateTime LastWriteTimeUtc)> Candidates(string directory) =>
        new DirectoryInfo(directory).EnumerateFiles("*.bin").Select(file => (file.FullName, file.LastWriteTimeUtc));

    private static void WriteCandidate(string directory, string name, DateTime timestamp)
    {
        var path = Path.Combine(directory, name);
        Touch(path);
        File.SetLastWriteTimeUtc(path, timestamp);
    }

    private static void Touch(string path)
    {
        Directory.CreateDirectory(Path.GetDirectoryName(path)!);
        File.WriteAllText(path, "");
    }

    public void Dispose() => _root.Delete(recursive: true);
}
