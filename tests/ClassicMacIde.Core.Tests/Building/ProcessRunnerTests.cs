using ClassicMacIde.Core.Building;
using ClassicMacIde.Core.Platforms.Toolchains;

namespace ClassicMacIde.Core.Tests.Building;

public sealed class ProcessRunnerTests
{
    [Fact]
    public async Task CloseStandardInputSendsEofWithoutAnInputFile()
    {
        // Both tools read until EOF and return 1 when no line matches.
        var command = OperatingSystem.IsWindows()
            ? new ToolCommand(Path.Combine(Environment.SystemDirectory, "findstr.exe"), ["/r", "."], "")
            : new ToolCommand("grep", ["."], "");

        var result = await ProcessRunner.RunWithFailureOutputAsync(
            command, closeStandardInput: true, exitTimeout: TimeSpan.FromSeconds(10));

        Assert.Equal(1, result.ExitCode);
        Assert.Empty(result.StandardOutput);
        Assert.Empty(result.StandardError);
    }
}
