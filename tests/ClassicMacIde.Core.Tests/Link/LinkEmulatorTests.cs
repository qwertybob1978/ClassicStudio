using ClassicMacIde.Core.Platforms;
using ClassicMacIde.Core.Platforms.Emulators;
using ClassicMacIde.Core.Platforms.Source;
using ClassicMacIde.Core.Platforms.Toolchains;
using Xunit.Abstractions;

namespace ClassicMacIde.Core.Tests.Link;

/// <summary>
/// Two emulators, one null-modem cable over 127.0.0.1: the test builds of a two-machine edition connect, play a
/// scripted match and write what they saw; both must agree. No serial port of the PC is named or opened.
/// Passes without doing anything when the compiler or the emulator is not installed. There is no Atari ST test: Hatari
/// for Windows sends serial output to a file but never receives (it polls its input with select(), which Windows
/// only has for sockets).
/// </summary>
public sealed class LinkEmulatorTests(ITestOutputHelper log)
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
        Assert.Equal(StripErrors(results[0]), StripErrors(results[1]));
        Assert.Contains("link=", results[0]);
    }

    [Theory]
    [InlineData("pong-duel+gfx")]
    [InlineData("flip-fields+gfx")]
    [InlineData("kiln-circuit+gfx")]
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
            results = await WaitForLogs([.. sides.Select(side => Path.Combine(Path.GetDirectoryName(side.Program)!, "LINK.LOG"))]);
        }
        finally
        {
            foreach (var process in emulators) LinkTestTools.Stop(process);
        }

        log.WriteLine($"{game}: host '{results[0]}', guest '{results[1]}', {relay.Bytes[0]}+{relay.Bytes[1]} bytes");
        Assert.All(results, Assert.NotNull);
        Assert.Equal(StripErrors(results[0]!), StripErrors(results[1]!));
    }

    /// <summary>A PC (16 bit int) and an Amiga (32 bit int) play each other. Mars Conquest is not here: the DOS edition
    /// has the small map and the Amiga the large one, and the link refuses such a pair.</summary>
    [Theory]
    [InlineData("flip-fields+gfx")]
    [InlineData("pong-duel+gfx")]
    [InlineData("kiln-circuit+gfx")]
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
            results = await WaitForLogs([Path.Combine(Path.GetDirectoryName(program)!, "LINK.LOG"), Path.Combine(Path.GetDirectoryName(built)!, "LINK.LOG")]);
        }
        finally
        {
            foreach (var emulator in emulators) LinkTestTools.Stop(emulator);
        }

        log.WriteLine($"{game}: PC '{results[0]}', Amiga '{results[1]}', {relay.Bytes[0]}+{relay.Bytes[1]} bytes");
        Assert.All(results, Assert.NotNull);
        Assert.Equal(StripErrors(results[0]!), StripErrors(results[1]!));
    }

    private static System.Diagnostics.Process StartWinUae(WinUaeRunner winuae, string emulator, MacTargetProfile profile,
        string folder, string program, int port)
    {
        var launch = winuae.CreateLaunch(emulator, new EmulatorRunRequest(folder, program, profile));
        // The test windows start minimized and are not in front; WinUAE must go on emulating then.
        File.AppendAllText(Path.Combine(folder, "build", "winuae-run.uae"),
            $"win32.serial_port=TCP://127.0.0.1:{port}\r\nwin32.iconified_pause=false\r\nwin32.inactive_pause=false\r\n");
        return LinkTestTools.Start(launch.FileName, launch.WorkingDirectory, null, [.. launch.Arguments]);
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

    private static async Task<string?[]> WaitForLogs(string[] files)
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
    private static string StripErrors(string result) => result[..result.IndexOf(" link=", StringComparison.OrdinalIgnoreCase)];
}
