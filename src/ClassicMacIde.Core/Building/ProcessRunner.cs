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
        var start = new ProcessStartInfo(command.FileName)
        {
            WorkingDirectory = command.WorkingDirectory,
            UseShellExecute = false,
            CreateNoWindow = true,
            RedirectStandardOutput = true,
            RedirectStandardError = true,
            RedirectStandardInput = command.StdinFile is not null,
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

        using var inputFile = command.StdinFile is null ? null : File.OpenRead(command.StdinFile);
        using var process = Process.Start(start) ?? throw new InvalidOperationException("could not start " + command.FileName);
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
            try
            {
                if (!process.HasExited) process.Kill(entireProcessTree: true);
            }
            catch (InvalidOperationException)
            {
                // The process exited before it could be killed.
            }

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
}
