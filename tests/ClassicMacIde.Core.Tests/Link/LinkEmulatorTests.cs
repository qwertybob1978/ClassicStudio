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

    /// <summary>The link state and error counts may differ (the first side to finish says goodbye).</summary>
    private static string StripErrors(string result) => result[..result.IndexOf(" link=", StringComparison.Ordinal)];
}
