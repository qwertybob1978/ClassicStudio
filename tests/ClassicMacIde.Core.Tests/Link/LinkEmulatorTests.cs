using ClassicMacIde.Core.Platforms.Source;
using Xunit.Abstractions;

namespace ClassicMacIde.Core.Tests.Link;

/// <summary>
/// Two emulators, one null-modem cable over 127.0.0.1: the test builds of a two-machine edition connect, play a
/// scripted match and write what they saw; both must agree. No serial port of the PC is named or opened.
/// Passes without doing anything when the compiler or the emulator is not installed.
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
        if (Basic.BasicTestTools.Cc65 is not { } cc65 || LinkTestTools.Vice() is not { } vice) return;
        var c1541 = Path.Combine(Path.GetDirectoryName(vice)!, "c1541.exe");
        using var relay = new NullModemRelay();
        var sides = new[] { 1, 2 }.Select(role =>
        {
            var folder = LinkTestTools.CreateProject("c64", LinkEditions.Prefix + game, "c64-pal");
            LinkTestTools.MakeTestSide(folder, role);
            var plan = LinkTestTools.BuildSource("c64", "c64-pal", folder);
            var disk = Path.Combine(folder, "log.d64");
            Assert.Equal(0, LinkTestTools.Run(c1541, folder, null, ["-format", "link,01", "d64", disk]).Code);
            return (Folder: folder, plan.ProgramPath, Disk: disk);
        }).ToArray();

        var emulators = sides.Select((side, index) => LinkTestTools.Start(vice, side.Folder, null,
            "-default", "-minimized", "+sound",
            "-acia1", "-acia1base", "0xde00", "-acia1mode", "1", "-acia1irq", "1", "-myaciadev", "0",
            "-rsdev1", "127.0.0.1:" + relay.Port(index), "-rsdev1baud", "9600", "+rsdev1ip232",
            "+drive8truedrive", "-trapdevice8", "-8", side.Disk,
            "-autostartprgmode", "1", "-autostart", side.ProgramPath)).ToArray();
        var results = new string[2];
        try
        {
            var started = DateTime.UtcNow;
            while (results.Any(result => result is null) && DateTime.UtcNow - started < TimeSpan.FromMinutes(5))
            {
                await Task.Delay(5000);
                for (var side = 0; side < 2; side++)
                {
                    var text = Path.Combine(sides[side].Folder, "link.txt");
                    File.Delete(text);
                    LinkTestTools.Run(c1541, sides[side].Folder, null, ["-attach", sides[side].Disk, "-read", "link.log", text], 30);
                    if (File.Exists(text) && File.ReadAllText(text).Contains("LINK=", StringComparison.OrdinalIgnoreCase))
                        results[side] = File.ReadAllText(text).Trim();
                }
            }
        }
        finally
        {
            foreach (var emulator in emulators) LinkTestTools.Stop(emulator);
        }

        log.WriteLine($"{game}: host '{results[0]}', guest '{results[1]}', {relay.Bytes[0]}+{relay.Bytes[1]} bytes");
        Assert.All(results, Assert.NotNull);
        Assert.Equal(StripErrors(results[0]), StripErrors(results[1]));
    }

    /// <summary>The link state and error counts may differ (the first side to finish says goodbye).</summary>
    private static string StripErrors(string result) => result[..result.IndexOf(" link=", StringComparison.OrdinalIgnoreCase)];
}
