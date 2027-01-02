using System.Reflection;
using System.Text;
using ClassicMacIde.Core.Testing;

namespace ClassicMacIde.Core.Tests.Snapshots;

public sealed class HostGameDriverRawSnapshotTests
{
    [Fact]
    public void DefaultHostDriverMatchesRawRecord() => GeneratorRawRecord.Verify("host-game-driver", Capture);

    private static IEnumerable<string> Capture(string root)
    {
        // The driver stages this exact field before invoking the compiler. Read it without building a game.
        var field = typeof(HostGameTestDriver).GetField("DriverSource", BindingFlags.Static | BindingFlags.NonPublic);
        Assert.NotNull(field);
        var source = Assert.IsType<string>(field.GetValue(null));
        return [GeneratorRawRecord.Bytes("cms_test_driver.c", Encoding.UTF8.GetBytes(source))];
    }
}
