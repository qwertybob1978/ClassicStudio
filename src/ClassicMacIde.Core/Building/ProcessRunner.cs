using System.Diagnostics;
using ClassicMacIde.Core.Platforms.Toolchains;

namespace ClassicMacIde.Core.Building;

public sealed class ProcessRunner : IProcessRunner
{
    public async Task<int> RunAsync(
        ToolCommand command,
        Action<string, ProcessOutputStream>? reportOutput = null,
        CancellationToken cancellationToken = default)
    {
        cancellationToken.ThrowIfCancellationRequested();
        var start = CreateStartInfo(command);
        using var inputFile = command.StdinFile is null ? null : File.OpenRead(command.StdinFile);
        using var process = Start(start);
        try
        {
            var output = ReadLinesAsync(process.StandardOutput, ProcessOutputStream.StandardOutput);
            var errors = ReadLinesAsync(process.StandardError, ProcessOutputStream.StandardError);
            var input = inputFile is null ? Task.CompletedTask : CopyInputAsync(inputFile, process.StandardInput);
            await process.WaitForExitAsync(cancellationToken).ConfigureAwait(false);
            await Task.WhenAll(output, errors).WaitAsync(cancellationToken).ConfigureAwait(false);
            try
            {
                await input.WaitAsync(cancellationToken).ConfigureAwait(false);
            }
            catch (IOException) when (process.ExitCode != 0)
            {
                // A failed tool can close its input pipe before consuming the whole file.
            }

            cancellationToken.ThrowIfCancellationRequested();
            return process.ExitCode;
        }
        catch
        {
            Kill(process);
            throw;
        }

        async Task ReadLinesAsync(StreamReader reader, ProcessOutputStream stream)
        {
            while (await reader.ReadLineAsync(cancellationToken).ConfigureAwait(false) is { } line)
            {
                reportOutput?.Invoke(line, stream);
            }
        }

        async Task CopyInputAsync(Stream source, StreamWriter writer)
        {
            using (writer)
            {
                await source.CopyToAsync(writer.BaseStream, cancellationToken).ConfigureAwait(false);
            }
        }
    }

    /// <summary>
    /// Runs a command and captures the original stdout and stderr text if it fails.
    /// Closing standard input sends EOF after any file is copied, or immediately if no file is supplied.
    /// The optional exit timeout starts after standard input is handled.
    /// </summary>
    public static async Task<(int ExitCode, string StandardOutput, string StandardError)> RunWithFailureOutputAsync(
        ToolCommand command,
        bool closeStandardInput = false,
        TimeSpan? exitTimeout = null,
        CancellationToken cancellationToken = default)
    {
        cancellationToken.ThrowIfCancellationRequested();
        var start = CreateStartInfo(command, closeStandardInput);
        using var process = Start(start);
        // The exit deadline does not truncate diagnostics from a process that has already exited.
        var output = process.StandardOutput.ReadToEndAsync(CancellationToken.None);
        var errors = process.StandardError.ReadToEndAsync(CancellationToken.None);
        try
        {
            if (command.StdinFile is { } path)
            {
                using var input = File.OpenRead(path);
                await input.CopyToAsync(process.StandardInput.BaseStream, cancellationToken).ConfigureAwait(false);
            }

            if (start.RedirectStandardInput)
            {
                process.StandardInput.Close();
            }

            await process.WaitForExitAsync(cancellationToken)
                .WaitAsync(exitTimeout ?? Timeout.InfiniteTimeSpan, cancellationToken).ConfigureAwait(false);
        }
        catch (Exception error) when (error is OperationCanceledException or TimeoutException)
        {
            Kill(process);
            throw;
        }

        var exitCode = process.ExitCode;
        return exitCode == 0
            ? (exitCode, string.Empty, string.Empty)
            : (exitCode, await output.ConfigureAwait(false), await errors.ConfigureAwait(false));
    }

    private static ProcessStartInfo CreateStartInfo(ToolCommand command, bool closeStandardInput = false)
    {
        var start = new ProcessStartInfo(command.FileName)
        {
            WorkingDirectory = command.WorkingDirectory,
            UseShellExecute = false,
            CreateNoWindow = true,
            RedirectStandardOutput = true,
            RedirectStandardError = true,
            RedirectStandardInput = closeStandardInput || command.StdinFile is not null,
        };
        foreach (var argument in command.Arguments)
        {
            start.ArgumentList.Add(argument);
        }

        if (command.Environment is not null)
        {
            foreach (var (key, value) in command.Environment)
            {
                start.Environment[key] = value;
            }
        }

        return start;
    }

    private static Process Start(ProcessStartInfo start) =>
        Process.Start(start) ?? throw new InvalidOperationException("could not start " + start.FileName);

    private static void Kill(Process process)
    {
        try
        {
            if (!process.HasExited) process.Kill(entireProcessTree: true);
        }
        catch (InvalidOperationException)
        {
            // The process exited before it could be killed.
        }
    }
}
