using System.Diagnostics;
using System.Globalization;
using System.Text.RegularExpressions;
using ClassicMacIde.Core.Platforms.Emulators;

namespace ClassicMacIde.Core.Tests;

internal static partial class ViceGameStart
{
    public const long CycleLimit = 12_000_000;

    public static double Run(EmulatorLaunch launch, string directory, int address, double cyclesPerSecond, string? capture)
    {
        var commands = Path.Combine(directory, "game-start.mon");
        var trace = Path.Combine(directory, "game-start.trace");
        var emulatorLog = Path.Combine(directory, "game-start.vice.log");
        var image = Path.Combine(directory, "game-start.png");
        File.WriteAllLines(commands, [$"trace exec ${address:x4}", "g"]);
        string[] run = [.. launch.Arguments, "-warp", "-autostartprgmode", "1",
            "-limitcycles", CycleLimit.ToString(CultureInfo.InvariantCulture), "-logtofile", "-logfile", emulatorLog];
        var (code, logs) = RunVice(launch, [.. run, "-moncommands", commands, "-monlogname", trace, "-monlog"]);
        if (File.Exists(emulatorLog)) logs += File.ReadAllText(emulatorLog);
        if (!File.Exists(trace) || !logs.Contains("cycle limit reached", StringComparison.OrdinalIgnoreCase))
        {
            var detail = logs.Split('\n', StringSplitOptions.RemoveEmptyEntries | StringSplitOptions.TrimEntries)
                .Where(line => line.Contains("error", StringComparison.OrdinalIgnoreCase)).TakeLast(2);
            throw new InvalidOperationException(
                $"VICE did not complete its emulated cycle budget (exit {code}). {string.Join(" ", detail)}");
        }
        var frames = FrameCycles(File.ReadLines(trace), address).ToArray();
        if (frames.Length == 0)
            throw new InvalidOperationException("VICE did not reach the game's first frame");

        if (capture is not null)
        {
            // The SDL monitor text would otherwise appear in the screenshot.
            RunVice(launch, [.. run, "-exitscreenshot", image]);
            if (!File.Exists(image)) throw new InvalidOperationException("VICE did not write the requested capture");
            var destination = Path.GetFullPath(capture);
            Directory.CreateDirectory(Path.GetDirectoryName(destination)!);
            File.Copy(image, destination, overwrite: true);
        }

        // Use the entire sample after the first frame, so a game that stops drawing does not
        // get credit for a brief burst at startup. Warp only affects elapsed host time.
        return (frames.Length - 1) * cyclesPerSecond / (CycleLimit - frames[0]);
    }

    private static (int Code, string Logs) RunVice(EmulatorLaunch launch, IEnumerable<string> arguments)
    {
        var start = new ProcessStartInfo(launch.FileName)
        {
            WorkingDirectory = launch.WorkingDirectory,
            UseShellExecute = false,
            CreateNoWindow = true,
            RedirectStandardOutput = true,
            RedirectStandardError = true,
        };
        foreach (var argument in arguments) start.ArgumentList.Add(argument);
        start.Environment["SDL_VIDEODRIVER"] = "dummy";
        start.Environment["SDL_AUDIODRIVER"] = "dummy";

        using var process = Process.Start(start) ?? throw new InvalidOperationException("could not launch VICE");
        var output = process.StandardOutput.ReadToEndAsync();
        var error = process.StandardError.ReadToEndAsync();
        if (!process.WaitForExit(TimeSpan.FromSeconds(45)))
        {
            process.Kill(entireProcessTree: true);
            throw new TimeoutException("VICE did not complete the first-frame test");
        }

        return (process.ExitCode, output.GetAwaiter().GetResult() + error.GetAwaiter().GetResult());
    }

    internal static IEnumerable<long> FrameCycles(IEnumerable<string> lines, int address)
    {
        var hit = false;
        foreach (var line in lines)
        {
            var checkpoint = Checkpoint().Match(line);
            if (checkpoint.Success)
            {
                hit = int.Parse(checkpoint.Groups[1].Value, NumberStyles.HexNumber, CultureInfo.InvariantCulture) == address;
                continue;
            }

            if (!hit) continue;
            var instruction = Instruction().Match(line);
            if (!instruction.Success) continue;
            hit = false;
            if (int.Parse(instruction.Groups[1].Value, NumberStyles.HexNumber, CultureInfo.InvariantCulture) == address)
                yield return long.Parse(instruction.Groups[2].Value, CultureInfo.InvariantCulture);
        }
    }

    [GeneratedRegex(@"^#\d+ \(Trace\s+exec ([0-9a-f]{4})\)", RegexOptions.IgnoreCase)]
    private static partial Regex Checkpoint();

    [GeneratedRegex(@"^\.C:([0-9a-f]{4})\b.*\s(\d+)\s*$", RegexOptions.IgnoreCase)]
    private static partial Regex Instruction();
}
