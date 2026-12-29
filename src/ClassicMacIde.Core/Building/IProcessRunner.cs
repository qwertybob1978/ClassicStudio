using ClassicMacIde.Core.Platforms.Toolchains;

namespace ClassicMacIde.Core.Building;

public enum ProcessOutputStream
{
    StandardOutput,
    StandardError,
}

public interface IProcessRunner
{
    /// <summary>
    /// Runs one command and returns its exit code. The optional callback receives lines from both streams and
    /// may be called concurrently. Cancelling terminates the process tree and throws <see cref="OperationCanceledException"/>.
    /// </summary>
    Task<int> RunAsync(
        ToolCommand command,
        Action<string, ProcessOutputStream>? reportOutput = null,
        CancellationToken cancellationToken = default);
}
