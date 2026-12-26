using System.Diagnostics;
using System.Text;
using System.Text.RegularExpressions;
using ClassicMacIde.Core.Platforms;
using ClassicMacIde.Core.Testing;

namespace ClassicMacIde.Core;

/// <summary>How <see cref="CodeReview"/> made its preview.</summary>
public enum ReviewMethod
{
    /// <summary>The program was built for this computer and drew a frame.</summary>
    Frame,

    /// <summary>The program was built for this computer and its text output was captured.</summary>
    Output,

    /// <summary>The preview was read from the source code; nothing was run.</summary>
    Sketch,
}

/// <summary>One thing a sketch shows: a window title, a label, a button or a line of text.</summary>
public sealed record ReviewItem(string Kind, string Text, int X, int Y);

public sealed record ReviewResult(
    ReviewMethod Method, string? PicturePath, string Output, IReadOnlyList<ReviewItem> Items, IReadOnlyList<string> Notes);

/// <summary>
/// A read-only preview of what a coded program shows, for targets without a form designer. A game that draws through
/// <c>retro_gfx.h</c> is built with gcc and runs on this computer with scripted keys; a plain C program prints its text;
/// anything else is sketched from the calls and strings in its source. A preview never claims to be the target machine.
/// </summary>
public static partial class CodeReview
{
    /// <summary>The Review pane stands where the Designer would be, for a project that has no form designer.</summary>
    public static bool Applies(EditorLayout layout, ProjectKind kind) => !layout.Designer && kind != ProjectKind.Sound;

    /// <summary>Renders the program in <paramref name="sourceDirectory"/>. <paramref name="keys"/> is a host key script ('.' waits a frame).</summary>
    public static ReviewResult Render(string sourceDirectory, string workDirectory, string keys = "", bool run = true)
    {
        ArgumentNullException.ThrowIfNull(sourceDirectory);
        var sources = Directory.Exists(sourceDirectory)
            ? Directory.EnumerateFiles(sourceDirectory)
                .Where(path => path.EndsWith(".c", StringComparison.OrdinalIgnoreCase) || path.EndsWith(".h", StringComparison.OrdinalIgnoreCase))
                .ToDictionary(path => Path.GetFileName(path), File.ReadAllText)
            : [];
        var notes = new List<string>();
        if (!sources.Keys.Any(name => name.EndsWith(".c", StringComparison.OrdinalIgnoreCase)))
        {
            notes.Add("The project has no C sources to review.");
            return new(ReviewMethod.Sketch, null, "", [], notes);
        }

        if (!run)
        {
            notes.Add("Press Refresh to build the program and run it on this computer.");
        }
        else if (HostGameTestDriver.FindGcc() is null)
        {
            notes.Add("gcc was not found, so nothing was run. Install MinGW-w64 to see real frames and output.");
        }
        else
        {
            var drawn = sources.ContainsKey("main.c") && sources.ContainsKey("retro_gfx.h")
                ? RunFrame(sources, workDirectory, keys, notes)
                : RunOutput(sources, workDirectory, keys, notes);
            if (drawn is not null) return drawn;
        }

        var items = Sketch(sources);
        if (items.Count == 0) notes.Add("No window, label or printed text was found in the sources.");
        return new(ReviewMethod.Sketch, null, "", items, notes);
    }

    private static ReviewResult? RunFrame(Dictionary<string, string> sources, string workDirectory, string keys, List<string> notes)
    {
        var directory = Fresh(workDirectory, "frame");
        try
        {
            var driver = new HostGameTestDriver(sources, directory,
                "#include <stdio.h>\n#include <stdlib.h>\n#define main game_main\n#include \"main.c\"\n#undef main\n" +
                "#include \"retro_gfx_host.h\"\nint main(void) { const char *keys = getenv(\"CMS_REVIEW_KEYS\"); " +
                "retro_gfx_host_script(keys ? keys : \"\"); game_main(); return 0; }\n");
            var exe = driver.Build();
            var picture = Path.Combine(directory, "review.png");
            // Twenty idle frames first: most games draw their board in the first few.
            var (exit, output) = Run(exe, directory, ("CMS_REVIEW_KEYS", keys + new string('.', 20)), ("RETRO_HOST_OUT", picture),
                ("RETRO_HOST_SCALE", "2"));
            if (File.Exists(picture))
            {
                notes.Add("Drawn by the program itself, built for this computer: colours, speed and sound differ on the target.");
                return new(ReviewMethod.Frame, picture, output, [], notes);
            }

            notes.Add("The program ran but drew no picture (exit code " + exit + ").");
        }
        catch (InvalidOperationException error)
        {
            notes.Add("Could not build the program for this computer: " + FirstLines(error.Message));
        }

        return null;
    }

    private static ReviewResult? RunOutput(Dictionary<string, string> sources, string workDirectory, string keys, List<string> notes)
    {
        var directory = Fresh(workDirectory, "output");
        foreach (var (name, content) in sources) File.WriteAllText(Path.Combine(directory, name), content);
        var exe = Path.Combine(directory, OperatingSystem.IsWindows() ? "review.exe" : "review");
        var compile = Run(HostGameTestDriver.FindGcc()!, directory,
            arguments: ["-std=gnu99", "-w", "-o", exe, .. sources.Keys.Where(name => name.EndsWith(".c", StringComparison.OrdinalIgnoreCase))]);
        if (compile.ExitCode != 0 || !File.Exists(exe))
        {
            notes.Add("The program uses the target machine, so it was not run; this is a sketch from the source.");
            return null;
        }

        var (exit, output) = Run(exe, directory, input: keys);
        if (output.Trim().Length == 0) return null;
        notes.Add("Text printed by the program, built for this computer (exit code " + exit + "). The keys are its input.");
        return new(ReviewMethod.Output, null, output.Length > 8000 ? output[..8000] : output, [], notes);
    }

    /// <summary>Window titles, labels, buttons and printed strings, in source order.</summary>
    public static IReadOnlyList<ReviewItem> Sketch(IReadOnlyDictionary<string, string> sources)
    {
        var items = new List<ReviewItem>();
        var row = 0;
        foreach (var (_, text) in sources.Where(pair => pair.Key.EndsWith(".c", StringComparison.OrdinalIgnoreCase))
                     .OrderBy(pair => pair.Key, StringComparer.Ordinal))
        {
            foreach (Match match in CallPattern().Matches(CommentPattern().Replace(text, " ")))
            {
                var name = match.Groups["call"].Value;
                var value = Unescape(match.Groups["text"].Value);
                if (value.Trim().Length == 0) continue;
                var numbers = NumberPattern().Matches(match.Groups["before"].Value).Select(number => int.Parse(number.Value)).ToArray();
                var kind = name.Contains("open", StringComparison.OrdinalIgnoreCase) || name.Contains("window", StringComparison.OrdinalIgnoreCase) ? "window"
                    : name.Contains("button", StringComparison.OrdinalIgnoreCase) ? "button"
                    : name.Contains("label", StringComparison.OrdinalIgnoreCase) ? "label"
                    : "text";
                var positioned = numbers.Length >= 2;
                items.Add(new(kind, value.TrimEnd('\n', '\r'), positioned ? numbers[^2] : 0, positioned ? numbers[^1] : row));
                if (!positioned && kind != "window") row++;
                if (items.Count >= 200) return items;
            }
        }

        return items;
    }

    /// <summary>The C escapes a preview cares about; any other escaped character stands for itself.</summary>
    private static string Unescape(string literal) => EscapePattern().Replace(literal, match => match.Groups[1].Value switch
    {
        "n" or "r" => "\n",
        "t" => "    ",
        "\\" => "\\",
        "\"" => "\"",
        "'" => "'",
        _ => "",
    });

    [GeneratedRegex(@"\\([0-7]{1,3}|x[0-9A-Fa-f]{1,2}|.)")]
    private static partial Regex EscapePattern();

    private static string FirstLines(string message) => string.Join(" ", message.Split('\n').Take(4)).Trim();

    private static string Fresh(string workDirectory, string name)
    {
        var directory = Path.Combine(workDirectory, name);
        if (Directory.Exists(directory)) Directory.Delete(directory, recursive: true);
        Directory.CreateDirectory(directory);
        return directory;
    }

    private static (int ExitCode, string Output) Run(string file, string directory, params (string Name, string Value)[] variables) =>
        Start(file, directory, variables, [], "");

    private static (int ExitCode, string Output) Run(string file, string directory, string[] arguments) =>
        Start(file, directory, [], arguments, "");

    private static (int ExitCode, string Output) Run(string file, string directory, string input) =>
        Start(file, directory, [], [], input);

    private static (int ExitCode, string Output) Start(string file, string directory, (string Name, string Value)[] variables,
        string[] arguments, string input)
    {
        var info = new ProcessStartInfo(file)
        {
            WorkingDirectory = directory,
            RedirectStandardInput = true,
            RedirectStandardOutput = true,
            RedirectStandardError = true,
            UseShellExecute = false,
            CreateNoWindow = true,
        };
        foreach (var argument in arguments) info.ArgumentList.Add(argument);
        foreach (var (name, value) in variables) info.Environment[name] = value;
        if (HostGameTestDriver.FindGcc() is { } gcc && Path.GetDirectoryName(gcc) is { Length: > 0 } bin)
        {
            info.Environment["PATH"] = bin + Path.PathSeparator + info.Environment["PATH"];
        }

        using var process = Process.Start(info)!;
        var output = new StringBuilder();
        process.OutputDataReceived += (_, e) => { if (e.Data is not null && output.Length < 16000) output.AppendLine(e.Data); };
        process.ErrorDataReceived += (_, _) => { };
        process.BeginOutputReadLine();
        process.BeginErrorReadLine();
        process.StandardInput.Write(input);
        process.StandardInput.Close();
        // A program that waits for a key for ever is stopped; what it printed so far is still shown.
        if (!process.WaitForExit(file.EndsWith("gcc.exe", StringComparison.OrdinalIgnoreCase) ? 60_000 : 5_000))
        {
            process.Kill(entireProcessTree: true);
        }

        process.WaitForExit();
        return (process.ExitCode, output.ToString());
    }

    [GeneratedRegex(@"/\*.*?\*/|//[^\n]*", RegexOptions.Singleline)]
    private static partial Regex CommentPattern();

    [GeneratedRegex(@"(?<call>\b\w*(?:label|button|open|window|puts|printf|print|text|cputs)\w*)\s*\((?<before>[^;""]*?)""(?<text>(?:[^""\\\n]|\\.)*)""",
        RegexOptions.IgnoreCase)]
    private static partial Regex CallPattern();

    [GeneratedRegex(@"(?<![\w.])\d+(?![\w.])")]
    private static partial Regex NumberPattern();
}
