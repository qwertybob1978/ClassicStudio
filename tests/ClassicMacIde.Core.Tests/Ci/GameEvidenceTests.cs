namespace ClassicMacIde.Core.Tests;

public sealed class GameEvidenceTests
{
    [Fact]
    public void ViceMonitorOnlyCountsExecutedFrameCheckpoints()
    {
        string[] trace =
        [
            "TRACE: 1  C:$0840  (Trace exec)",
            "#1 (Stop on  exec fce2)    0/$000,   6/$06",
            ".C:fce2  A2 FF       LDX #$FF       - A:00 X:00 Y:00 SP:00 ..-..IZ.          6",
            "#1 (Trace  exec 0840)  172/$0ac,  11/$0b",
            ".C:0840  A2 00       LDX #$00       - A:00 X:00 Y:04 SP:f4 ..-....C    3077183",
            ".C:0840  A2 00       LDX #$00       - A:00 X:00 Y:04 SP:f4 ..-....C    3077184",
            "#1 (Trace  exec 0840)  172/$0ac,  11/$0b",
            ".C:0840  A2 00       LDX #$00       - A:00 X:00 Y:04 SP:f4 ..-....C    3097183",
        ];
        Assert.Equal([3077183L, 3097183L], ViceGameStart.FrameCycles(trace, 0x0840));
        Assert.Empty(ViceGameStart.FrameCycles(trace, 0x0842));
    }

    [Theory]
    [InlineData(0x0400, 0x8c00, 0x87ff, 1)]
    [InlineData(0x0300, 0x8800, 0x8500, 0)]
    [InlineData(0x0300, 0x8800, 0x8501, -1)]
    [InlineData(0x0800, 0xd000, 0x8801, -1)]
    public void VicBankSizeIncludesBssAndAnyStackBelowIt(int stack, int himem, int bssEnd, int remaining)
    {
        var folder = Directory.CreateTempSubdirectory("cms-map-");
        try
        {
            var map = Path.Combine(folder.FullName, "game.map");
            File.WriteAllText(map, $"""
                Exports list by name:
                ---------------------
                __BSS_RUN__               008000 RLA    __BSS_SIZE__              {bssEnd - 0x8000:X6} REA
                __HIMEM__                 {himem:X6} REA    __STACKSIZE__             {stack:X6} REA
                Exports list by value:
                """);
            var evidence = new Cc65GameEvidence(map, map + ".lbl");
            if (remaining < 0)
                Assert.Throws<InvalidOperationException>(() => evidence.CheckSize(vicMemoryStart: 0x8800));
            else
                Assert.StartsWith($"{remaining} bytes", evidence.CheckSize(vicMemoryStart: 0x8800), StringComparison.Ordinal);
        }
        finally
        {
            folder.Delete(recursive: true);
        }
    }
}
