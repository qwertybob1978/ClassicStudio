using ClassicMacIde.Core.Platforms;
using ClassicMacIde.Core.Platforms.Emulators;
using ClassicMacIde.Core.Platforms.Source;
using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Profiles;
using Xunit.Abstractions;

namespace ClassicMacIde.Core.Tests.Link;

/// <summary>
/// Two emulators, one null-modem cable over 127.0.0.1: the test builds of a two-machine edition connect, play a
/// scripted match and write what they saw; both must agree. No serial port of the PC is named or opened.
/// Passes without doing anything when the compiler or the emulator is not installed. The Atari ST runs in a Linux
/// Hatari inside WSL (HATARI_LINUX names it): Hatari for Windows never receives serial input. The Macintosh is QEMU's
/// Quadra 800 (QEMU_M68K, MAC_IMAGES_DIR): neither Mini vMac nor Basilisk II can join a serial port to TCP.
/// </summary>
[Collection("Emulator")]
public sealed class LinkEmulatorTests(ITestOutputHelper log)
{
    [Theory]
    [InlineData("pong-duel+gfx")]
    [InlineData("flip-fields+gfx")]
    [InlineData("kiln-circuit+gfx")]
    [InlineData("ford-and-ridge")]
    public async Task TwoCommodore64sPlayTheSameMatch(string game)
    {
        if (Basic.BasicTestTools.Cc65 is null || LinkTestTools.Vice() is not { } vice) return;
        using var relay = new NullModemRelay();
        var sides = new[] { 1, 2 }.Select(role => BuildC64(game, role)).ToArray();
        var emulators = sides.Select((side, index) => StartVice(vice, side, relay.Port(index))).ToArray();
        string?[] results;
        try
        {
            results = await WaitForLogs([.. sides.Select(side => Path.Combine(side.Folder, "disk", "LINK.LOG"))]);
        }
        finally
        {
            foreach (var emulator in emulators) LinkTestTools.Stop(emulator);
        }

        log.WriteLine($"{game}: host '{results[0]}', guest '{results[1]}', {relay.Bytes[0]}+{relay.Bytes[1]} bytes");
        Assert.All(results, Assert.NotNull);
        Assert.Equal(StripErrors(results[0]!), StripErrors(results[1]!));
        if (game == "ford-and-ridge")
            Assert.Contains("ford winner=0", results[0]!, StringComparison.OrdinalIgnoreCase);
    }

    /// <summary>A PC and a Commodore 64 play each other: the protocol and the game rules do not depend on the machine.</summary>
    [Theory]
    [InlineData("flip-fields+gfx")]
    [InlineData("pong-duel+gfx")]
    [InlineData("kiln-circuit+gfx")]
    public async Task APcAndACommodore64PlayTheSameMatch(string game)
    {
        if (Basic.BasicTestTools.Cc65 is null || LinkTestTools.Vice() is not { } vice || LinkTestTools.DosBox is null ||
            !File.Exists(Path.Combine(LinkTestTools.Watcom, "binnt64", "wcl.exe"))) return;
        using var relay = new NullModemRelay();
        var folder = LinkTestTools.CreateProject("dos-x86", LinkEditions.Prefix + game, "dos-8088-hercules");
        LinkTestTools.MakeTestSide(folder, 1);
        var program = LinkTestTools.BuildDos(folder, "dos-8088-hercules");
        var c64 = BuildC64(game, 2);
        var emulators = new[] { LinkTestTools.StartDosBox(program, relay.Port(0)), StartVice(vice, c64, relay.Port(1)) };
        string?[] results;
        try
        {
            results = await WaitForLogs([Path.Combine(Path.GetDirectoryName(program)!, "LINK.LOG"), Path.Combine(c64.Folder, "disk", "LINK.LOG")]);
        }
        finally
        {
            foreach (var emulator in emulators) LinkTestTools.Stop(emulator);
        }

        log.WriteLine($"{game}: PC '{results[0]}', C64 '{results[1]}', {relay.Bytes[0]}+{relay.Bytes[1]} bytes");
        Assert.All(results, Assert.NotNull);
        Assert.Equal(StripErrors(results[0]!).ToUpperInvariant(), StripErrors(results[1]!).ToUpperInvariant());
    }

    /// <summary>The Apple II editions are text programs (the graphics ones have no room for the link library).</summary>
    [Theory]
    [InlineData("pong-duel")]
    [InlineData("flip-fields")]
    public async Task TwoAppleIIsPlayTheSameMatch(string game)
    {
        if (AppleWinMachine.Find() is not { } applewin) return;
        var sides = new List<string>();
        foreach (var role in new[] { 1, 2 })
        {
            if (BuildApple(game, role) is not { } disk) return;
            sides.Add(disk);
        }

        using var relay = new NullModemRelay(emulatorsListen: true);
        var emulators = sides.Select((disk, index) => applewin.Start(disk, relay.Port(index))).ToArray();
        var results = await WaitForAppleLogs(applewin, sides, emulators);

        log.WriteLine($"{game}: host '{results[0]}', guest '{results[1]}', {relay.Bytes[0]}+{relay.Bytes[1]} bytes");
        Assert.All(results, Assert.NotNull);
        Assert.Equal(StripErrors(results[0]!), StripErrors(results[1]!));
    }

    [Theory]
    [InlineData("pong-duel")]
    [InlineData("flip-fields")]
    public async Task APcAndAnAppleIIPlayTheSameMatch(string game)
    {
        if (AppleWinMachine.Find() is not { } applewin || LinkTestTools.DosBox is null ||
            !File.Exists(Path.Combine(LinkTestTools.Watcom, "binnt64", "wcl.exe"))) return;
        var folder = LinkTestTools.CreateProject("dos-x86", LinkEditions.Prefix + game, "dos-8088-hercules");
        LinkTestTools.MakeTestSide(folder, 1);
        var program = LinkTestTools.BuildDos(folder, "dos-8088-hercules");
        if (BuildApple(game, 2) is not { } disk) return;

        using var relay = new NullModemRelay(emulatorsListen: false, secondListens: true);
        var emulators = new[] { LinkTestTools.StartDosBox(program, relay.Port(0)), applewin.Start(disk, relay.Port(1)) };
        var results = await WaitForAppleLogs(applewin, [disk], [emulators[1]], emulators[0],
            Path.Combine(Path.GetDirectoryName(program)!, "LINK.LOG"));

        log.WriteLine($"{game}: Apple II '{results[0]}', PC '{results[1]}', {relay.Bytes[0]}+{relay.Bytes[1]} bytes");
        Assert.All(results, Assert.NotNull);
        Assert.Equal(StripErrors(results[0]!).ToUpperInvariant(), StripErrors(results[1]!).ToUpperInvariant());
    }

    private static string? BuildApple(string game, int role)
    {
        var folder = LinkTestTools.CreateProject("apple2", LinkEditions.Prefix + game, "apple-iie");
        LinkTestTools.MakeTestSide(folder, role);
        if (!SourceBuildPlan.Create("apple2", "apple-iie", "game", folder, LinkTestTools.Repository).CanBuild) return null;
        return LinkTestTools.BuildSource("apple2", "apple-iie", folder).ProgramPath;
    }

    /// <summary>Waits for LINK.LOG on each Apple II disk (and in one host file), then stops every emulator.</summary>
    private static async Task<string?[]> WaitForAppleLogs(AppleWinMachine applewin, IReadOnlyList<string> disks,
        System.Diagnostics.Process[] emulators, System.Diagnostics.Process? other = null, string? otherLog = null)
    {
        var results = new string?[disks.Count + (otherLog is null ? 0 : 1)];
        var started = DateTime.UtcNow;
        try
        {
            while (results.Any(result => result is null) && DateTime.UtcNow - started < TimeSpan.FromMinutes(8))
            {
                await Task.Delay(5000);
                for (var side = 0; side < results.Length; side++)
                {
                    string? text = null;
                    if (side < disks.Count) text = applewin.ReadLog(disks[side]);
                    else if (File.Exists(otherLog))
                    {
                        using var stream = new FileStream(otherLog!, FileMode.Open, FileAccess.Read, FileShare.ReadWrite);
                        text = new StreamReader(stream).ReadToEnd().Trim();
                    }

                    if (text is not null && text.Contains("link=", StringComparison.OrdinalIgnoreCase) &&
                        text.Contains("errors=", StringComparison.OrdinalIgnoreCase)) results[side] = text;
                }
            }
        }
        finally
        {
            foreach (var emulator in emulators) LinkTestTools.Stop(emulator);
            if (other is not null) LinkTestTools.Stop(other);
        }

        return results;
    }

    private static (string Folder, string Program) BuildC64(string game, int role)
    {
        var folder = LinkTestTools.CreateProject("c64", LinkEditions.Prefix + game, "c64-pal");
        LinkTestTools.MakeTestSide(folder, role);
        Directory.CreateDirectory(Path.Combine(folder, "disk"));
        return (folder, LinkTestTools.BuildSource("c64", "c64-pal", folder).ProgramPath);
    }

    /// <summary>Drive 8 is a host folder, so the log is there as soon as the program closes it.</summary>
    private static System.Diagnostics.Process StartVice(string vice, (string Folder, string Program) side, int port) =>
        LinkTestTools.Start(vice, side.Folder, null,
        [
            "-default", "-minimized", "+sound", "-warp",
            "-acia1", "-acia1base", "0xde00", "-acia1mode", "1", "-acia1irq", "1", "-myaciadev", "0",
            "-rsdev1", "127.0.0.1:" + port, "-rsdev1baud", "9600", "+rsdev1ip232",
            "+drive8truedrive", "-devicebackend8", "1", "-trapdevice8", "-fs8", Path.Combine(side.Folder, "disk"),
            "-autostartprgmode", "1", "-autostart", side.Program,
        ]);

    internal static async Task<string?[]> WaitForLogs(string[] files)
    {
        var results = new string?[files.Length];
        var started = DateTime.UtcNow;
        while (results.Any(result => result is null) && DateTime.UtcNow - started < TimeSpan.FromMinutes(8))
        {
            await Task.Delay(3000);
            for (var side = 0; side < files.Length; side++)
            {
                if (!File.Exists(files[side])) continue;
                try
                {
                    using var stream = new FileStream(files[side], FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete);
                    var text = new StreamReader(stream).ReadToEnd().Trim();
                    if (text.Contains("errors=", StringComparison.OrdinalIgnoreCase) && text.Contains("link=", StringComparison.OrdinalIgnoreCase)) results[side] = text;
                }
                catch (IOException)
                {
                }
            }
        }

        return results;
    }

    /// <summary>The link state and error counts may differ (the first side to finish says goodbye).</summary>
    internal static string StripErrors(string result) => result[..result.IndexOf(" link=", StringComparison.OrdinalIgnoreCase)];
}

[Collection("Emulator")]
public sealed class DosLinkEmulatorTests(ITestOutputHelper log)
{
    [Theory]
    [InlineData("pong-duel")]
    [InlineData("flip-fields")]
    [InlineData("kiln-circuit+gfx")]
    [InlineData("pong-duel+gfx")]
    [InlineData("mars-conquest+gfx")]
    public async Task TwoDosMachinesPlayTheSameMatch(string game)
    {
        if (LinkTestTools.DosBox is null || !File.Exists(Path.Combine(LinkTestTools.Watcom, "binnt64", "wcl.exe"))) return;
        using var relay = new NullModemRelay();
        var sides = new[] { 1, 2 }.Select(role =>
        {
            var folder = LinkTestTools.CreateProject("dos-x86", LinkEditions.Prefix + game, "dos-8088-hercules");
            LinkTestTools.MakeTestSide(folder, role);
            return LinkTestTools.BuildDos(folder, "dos-8088-hercules");
        }).ToArray();

        var emulators = sides.Select((program, index) => LinkTestTools.StartDosBox(program, relay.Port(index))).ToArray();
        try
        {
            using var limit = new CancellationTokenSource(TimeSpan.FromSeconds(300));
            foreach (var emulator in emulators) await emulator.WaitForExitAsync(limit.Token);
        }
        finally
        {
            foreach (var emulator in emulators) LinkTestTools.Stop(emulator);
        }

        var results = sides.Select(program => File.ReadAllText(Path.Combine(Path.GetDirectoryName(program)!, "LINK.LOG")).Trim()).ToArray();
        log.WriteLine($"{game}: host '{results[0]}', guest '{results[1]}', {relay.Bytes[0]}+{relay.Bytes[1]} bytes");
        Assert.Equal(LinkEmulatorTests.StripErrors(results[0]), LinkEmulatorTests.StripErrors(results[1]));
        Assert.Contains("link=", results[0]);
    }

    /// <summary>
    /// A C edition and a C++ edition play each other: every step compares a hash of the game, so the two agree on the
    /// rules as well as on the protocol.
    /// </summary>
    [Theory]
    [InlineData("pong-duel")]
    [InlineData("flip-fields")]
    [InlineData("pong-duel+gfx")]
    [InlineData("flip-fields+gfx")]
    [InlineData("kiln-circuit+gfx")]
    [InlineData("mars-conquest+gfx")]
    public async Task ACAndACppEditionPlayTheSameMatch(string game)
    {
        if (LinkTestTools.DosBox is null || !File.Exists(Path.Combine(LinkTestTools.Watcom, "binnt64", "wcl.exe"))) return;
        using var relay = new NullModemRelay();
        var sides = new[] { 1, 2 }.Select(role =>
        {
            var template = (role == 1 ? "" : CppEditions.Prefix) + LinkEditions.Prefix + game;
            var folder = LinkTestTools.CreateProject("dos-x86", template, "dos-8088-hercules");
            LinkTestTools.MakeTestSide(folder, role);
            return LinkTestTools.BuildDos(folder, "dos-8088-hercules");
        }).ToArray();

        var emulators = sides.Select((program, index) => LinkTestTools.StartDosBox(program, relay.Port(index))).ToArray();
        try
        {
            using var limit = new CancellationTokenSource(TimeSpan.FromSeconds(300));
            foreach (var emulator in emulators) await emulator.WaitForExitAsync(limit.Token);
        }
        finally
        {
            foreach (var emulator in emulators) LinkTestTools.Stop(emulator);
        }

        var results = sides.Select(program => File.ReadAllText(Path.Combine(Path.GetDirectoryName(program)!, "LINK.LOG")).Trim()).ToArray();
        log.WriteLine($"{game}: C '{results[0]}', C++ '{results[1]}', {relay.Bytes[0]}+{relay.Bytes[1]} bytes");
        Assert.Equal(LinkEmulatorTests.StripErrors(results[0]), LinkEmulatorTests.StripErrors(results[1]));
        Assert.Contains("link=", results[0]);
    }
}

[Collection("Emulator")]
public sealed class AmigaLinkEmulatorTests(ITestOutputHelper log)
{
    [Theory]
    [InlineData("pong-duel+gfx")]
    [InlineData("flip-fields+gfx")]
    [InlineData("kiln-circuit+gfx")]
    [InlineData("mars-conquest+gfx")]
    public async Task TwoAmigasPlayTheSameMatch(string game)
    {
        var winuae = new WinUaeRunner();
        if (winuae.Locate(LinkTestTools.Repository) is not { } emulator || WinUaeRunner.LocateFilesFolder() is null) return;
        var profile = DesignerPlatforms.For("amiga").TargetProfiles.First(item => item.Id == "amiga-1200");
        var sides = new[] { 1, 2 }.Select(role =>
        {
            var folder = LinkTestTools.CreateProject("amiga", LinkEditions.Prefix + game, profile.Id);
            LinkTestTools.MakeTestSide(folder, role);
            if (!SourceBuildPlan.Create("amiga", profile.Id, "game", folder, LinkTestTools.Repository).CanBuild) return default;
            return (Folder: folder, Program: LinkTestTools.BuildSource("amiga", profile.Id, folder).ProgramPath);
        }).ToArray();
        if (sides.Any(side => side.Folder is null)) return;

        using var relay = new NullModemRelay(emulatorsListen: true);
        var emulators = sides.Select((side, index) => StartWinUae(winuae, emulator, profile, side.Folder, side.Program, relay.Port(index))).ToArray();
        string?[] results;
        try
        {
            results = await LinkEmulatorTests.WaitForLogs([.. sides.Select(side => Path.Combine(Path.GetDirectoryName(side.Program)!, "LINK.LOG"))]);
        }
        finally
        {
            foreach (var process in emulators) LinkTestTools.Stop(process);
        }

        log.WriteLine($"{game}: host '{results[0]}', guest '{results[1]}', {relay.Bytes[0]}+{relay.Bytes[1]} bytes");
        Assert.All(results, Assert.NotNull);
        Assert.Equal(LinkEmulatorTests.StripErrors(results[0]!), LinkEmulatorTests.StripErrors(results[1]!));
    }

    /// <summary>A PC (16 bit int) and an Amiga (32 bit int) play each other.</summary>
    [Theory]
    [InlineData("flip-fields+gfx")]
    [InlineData("pong-duel+gfx")]
    [InlineData("kiln-circuit+gfx")]
    [InlineData("mars-conquest+gfx")]
    public async Task APcAndAnAmigaPlayTheSameMatch(string game)
    {
        var winuae = new WinUaeRunner();
        if (winuae.Locate(LinkTestTools.Repository) is not { } amiga || WinUaeRunner.LocateFilesFolder() is null ||
            LinkTestTools.DosBox is null || !File.Exists(Path.Combine(LinkTestTools.Watcom, "binnt64", "wcl.exe"))) return;
        var profile = DesignerPlatforms.For("amiga").TargetProfiles.First(item => item.Id == "amiga-1200");
        var dosFolder = LinkTestTools.CreateProject("dos-x86", LinkEditions.Prefix + game, "dos-8088-hercules");
        LinkTestTools.MakeTestSide(dosFolder, 1);
        var program = LinkTestTools.BuildDos(dosFolder, "dos-8088-hercules");
        var folder = LinkTestTools.CreateProject("amiga", LinkEditions.Prefix + game, profile.Id);
        LinkTestTools.MakeTestSide(folder, 2);
        if (!SourceBuildPlan.Create("amiga", profile.Id, "game", folder, LinkTestTools.Repository).CanBuild) return;
        var built = LinkTestTools.BuildSource("amiga", profile.Id, folder).ProgramPath;

        using var relay = new NullModemRelay(emulatorsListen: false, secondListens: true);
        var emulators = new[] { LinkTestTools.StartDosBox(program, relay.Port(0)), StartWinUae(winuae, amiga, profile, folder, built, relay.Port(1)) };
        string?[] results;
        try
        {
            results = await LinkEmulatorTests.WaitForLogs([Path.Combine(Path.GetDirectoryName(program)!, "LINK.LOG"), Path.Combine(Path.GetDirectoryName(built)!, "LINK.LOG")]);
        }
        finally
        {
            foreach (var emulator in emulators) LinkTestTools.Stop(emulator);
        }

        log.WriteLine($"{game}: PC '{results[0]}', Amiga '{results[1]}', {relay.Bytes[0]}+{relay.Bytes[1]} bytes");
        Assert.All(results, Assert.NotNull);
        Assert.Equal(LinkEmulatorTests.StripErrors(results[0]!), LinkEmulatorTests.StripErrors(results[1]!));
    }

    private static System.Diagnostics.Process StartWinUae(WinUaeRunner winuae, string emulator, TargetProfile profile,
        string folder, string program, int port)
    {
        var launch = winuae.CreateLaunch(emulator, new EmulatorRunRequest(folder, program, profile));
        // The test windows start minimized and are not in front; WinUAE must go on emulating then.
        File.AppendAllText(Path.Combine(folder, "build", "winuae-run.uae"),
            $"win32.serial_port=TCP://127.0.0.1:{port}\r\nwin32.iconified_pause=false\r\nwin32.inactive_pause=false\r\n");
        return LinkTestTools.Start(launch.FileName, launch.WorkingDirectory, null, [.. launch.Arguments]);
    }
}

[Collection("Emulator")]
public sealed class AtariStLinkEmulatorTests(ITestOutputHelper log)
{
    [Theory]
    [InlineData("pong-duel+gfx")]
    [InlineData("flip-fields+gfx")]
    [InlineData("kiln-circuit+gfx")]
    [InlineData("mars-conquest+gfx")]
    public async Task TwoAtariStsPlayTheSameMatch(string game)
    {
        if (LinkTestTools.HatariInWsl() is not { } hatari) return;
        var sides = new List<(string Folder, string Program)>();
        foreach (var role in new[] { 1, 2 })
        {
            if (BuildSt(game, role) is not { } side) return;
            sides.Add(side);
        }

        using var relay = new NullModemRelay();
        var emulators = sides.Select((side, index) => hatari.Start(side.Program, relay.Port(index))).ToArray();
        string?[] results;
        try
        {
            results = await LinkEmulatorTests.WaitForLogs([.. sides.Select(side => Path.Combine(Path.GetDirectoryName(side.Program)!, "LINK.LOG"))]);
        }
        finally
        {
            foreach (var emulator in emulators) emulator.Dispose();
        }

        log.WriteLine($"{game}: host '{results[0]}', guest '{results[1]}', {relay.Bytes[0]}+{relay.Bytes[1]} bytes");
        Assert.All(results, Assert.NotNull);
        Assert.Equal(LinkEmulatorTests.StripErrors(results[0]!), LinkEmulatorTests.StripErrors(results[1]!));
    }

    /// <summary>A PC and an Atari ST play each other.</summary>
    [Theory]
    [InlineData("flip-fields+gfx")]
    [InlineData("pong-duel+gfx")]
    [InlineData("kiln-circuit+gfx")]
    [InlineData("mars-conquest+gfx")]
    public async Task APcAndAnAtariStPlayTheSameMatch(string game)
    {
        if (LinkTestTools.HatariInWsl() is not { } hatari || LinkTestTools.DosBox is null ||
            !File.Exists(Path.Combine(LinkTestTools.Watcom, "binnt64", "wcl.exe"))) return;
        var folder = LinkTestTools.CreateProject("dos-x86", LinkEditions.Prefix + game, "dos-8088-hercules");
        LinkTestTools.MakeTestSide(folder, 1);
        var program = LinkTestTools.BuildDos(folder, "dos-8088-hercules");
        if (BuildSt(game, 2) is not { } st) return;

        using var relay = new NullModemRelay();
        var pc = LinkTestTools.StartDosBox(program, relay.Port(0));
        using var emulator = hatari.Start(st.Program, relay.Port(1));
        string?[] results;
        try
        {
            results = await LinkEmulatorTests.WaitForLogs([Path.Combine(Path.GetDirectoryName(program)!, "LINK.LOG"), Path.Combine(Path.GetDirectoryName(st.Program)!, "LINK.LOG")]);
        }
        finally
        {
            LinkTestTools.Stop(pc);
        }

        log.WriteLine($"{game}: PC '{results[0]}', Atari ST '{results[1]}', {relay.Bytes[0]}+{relay.Bytes[1]} bytes");
        Assert.All(results, Assert.NotNull);
        Assert.Equal(LinkEmulatorTests.StripErrors(results[0]!), LinkEmulatorTests.StripErrors(results[1]!));
    }

    private static (string Folder, string Program)? BuildSt(string game, int role)
    {
        var folder = LinkTestTools.CreateProject("atari-st", LinkEditions.Prefix + game, AtariSt.StColor);
        LinkTestTools.MakeTestSide(folder, role);
        if (!SourceBuildPlan.Create("atari-st", AtariSt.StColor, "game", folder, LinkTestTools.Repository).CanBuild) return null;
        return (folder, LinkTestTools.BuildSource("atari-st", AtariSt.StColor, folder).ProgramPath);
    }
}

[Collection("Emulator")]
public sealed class MacLinkEmulatorTests(ITestOutputHelper log)
{
    [Theory]
    [InlineData("pong-duel+gfx")]
    [InlineData("flip-fields+gfx")]
    [InlineData("kiln-circuit+gfx")]
    [InlineData("mars-conquest+gfx")]
    public async Task TwoMacintoshesPlayTheSameMatch(string game)
    {
        if (QemuMacintosh.Find() is not { } qemu || LinkTestTools.BuildMac(game, 1) is not { } host ||
            LinkTestTools.BuildMac(game, 2) is not { } guest) return;
        using var relay = new NullModemRelay();
        using var first = qemu.Start(host, relay.Port(0));
        using var second = qemu.Start(guest, relay.Port(1));
        await WaitForGoodbye(relay);
        var results = new[] { first.StopAndReadLog(), second.StopAndReadLog() };

        log.WriteLine($"{game}: host '{results[0]}', guest '{results[1]}', {relay.Bytes[0]}+{relay.Bytes[1]} bytes");
        Assert.All(results, Assert.NotNull);
        Assert.Equal(LinkEmulatorTests.StripErrors(results[0]!), LinkEmulatorTests.StripErrors(results[1]!));
    }

    /// <summary>A PC and a Macintosh play each other.</summary>
    [Theory]
    [InlineData("flip-fields+gfx")]
    [InlineData("pong-duel+gfx")]
    [InlineData("kiln-circuit+gfx")]
    [InlineData("mars-conquest+gfx")]
    public async Task APcAndAMacintoshPlayTheSameMatch(string game)
    {
        if (QemuMacintosh.Find() is not { } qemu || LinkTestTools.DosBox is null ||
            !File.Exists(Path.Combine(LinkTestTools.Watcom, "binnt64", "wcl.exe"))) return;
        var folder = LinkTestTools.CreateProject("dos-x86", LinkEditions.Prefix + game, "dos-8088-hercules");
        LinkTestTools.MakeTestSide(folder, 1);
        var program = LinkTestTools.BuildDos(folder, "dos-8088-hercules");
        if (LinkTestTools.BuildMac(game, 2) is not { } mac) return;

        using var relay = new NullModemRelay();
        using var machine = qemu.Start(mac, relay.Port(1));
        // The PC starts in a second, the Macintosh boots for half a minute; the link waits for it.
        var pc = LinkTestTools.StartDosBox(program, relay.Port(0));
        string? macLog;
        try
        {
            await WaitForGoodbye(relay);
            macLog = machine.StopAndReadLog();
        }
        finally
        {
            LinkTestTools.Stop(pc);
        }

        var pcLog = Path.Combine(Path.GetDirectoryName(program)!, "LINK.LOG");
        var results = new[] { File.Exists(pcLog) ? File.ReadAllText(pcLog).Trim() : null, macLog };
        log.WriteLine($"{game}: PC '{results[0]}', Macintosh '{results[1]}', {relay.Bytes[0]}+{relay.Bytes[1]} bytes");
        Assert.All(results, Assert.NotNull);
        Assert.Equal(LinkEmulatorTests.StripErrors(results[0]!), LinkEmulatorTests.StripErrors(results[1]!));
    }

    private async Task WaitForGoodbye(NullModemRelay relay)
    {
        var started = DateTime.UtcNow;
        while (!relay.SaidGoodbye && DateTime.UtcNow - started < TimeSpan.FromMinutes(8)) await Task.Delay(1000);
        log.WriteLine($"Match ended after {(DateTime.UtcNow - started).TotalSeconds:0} s");
        // The other side finishes the same step and writes its log.
        await Task.Delay(TimeSpan.FromSeconds(15));
    }
}
