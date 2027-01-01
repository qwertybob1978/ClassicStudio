using System.Diagnostics;
using System.Text.RegularExpressions;
using ClassicMacIde.Core.Building;
using ClassicMacIde.Core.Platforms;

namespace ClassicMacIde.Core.Tooling;

/// <summary>The external checkers the IDE can run over a project's own C and C++ files.</summary>
public enum AnalysisTool
{
    /// <summary>Cppcheck: follows values along the paths of the code (bounds, null pointers, overflow).</summary>
    Cppcheck,

    /// <summary>clang-tidy, the lint tool: constructs that are legal but likely wrong.</summary>
    ClangTidy,
}

/// <summary>One run of a checker.</summary>
public sealed record AnalysisStep(string FileName, IReadOnlyList<string> Arguments, string WorkingDirectory);

/// <summary>
/// Builds and runs the checker command lines. Both tools are told to write compiler-style lines, so
/// <see cref="BuildDiagnosticParser"/> lists them in Problems like build messages.
/// </summary>
public static partial class CodeAnalysis
{
    /// <summary>Platforms whose compiler has a 32-bit int; all others are checked with a 16-bit int.</summary>
    private static readonly HashSet<string> WideInt = new(StringComparer.OrdinalIgnoreCase)
    {
        "mac", "amiga", "amiga-desktop", "atari-st", "archimedes", "riscpc", "dos-desktop",
    };

    // A platform module says this itself.
    private static bool HasWideInt(string platformId) => Platforms.Source.SourceRetroPlatform.Registered.Any(platform =>
        platform.HasWideInt && platform.Id.Equals(platformId, StringComparison.OrdinalIgnoreCase));

    /// <summary>The checks clang-tidy runs when the project has no <c>.clang-tidy</c> file of its own.</summary>
    public const string DefaultLintChecks =
        "-*,clang-analyzer-*,bugprone-*,-bugprone-easily-swappable-parameters,-bugprone-narrowing-conversions," +
        "-bugprone-reserved-identifier,-bugprone-multi-level-implicit-pointer-conversion,-bugprone-signed-bitwise,-clang-analyzer-security.insecureAPI.*";

    public static string ToolId(AnalysisTool tool) => tool == AnalysisTool.Cppcheck ? "cppcheck" : "clang-tidy";

    /// <summary>The executable from Tools &gt; Options or the usual install folders, or null when the tool is not installed.</summary>
    public static string? Locate(AnalysisTool tool, string? repositoryRoot = null)
    {
        var folder = ToolDirectories.CreateResolver(repositoryRoot).Resolve(ToolId(tool)).Path;
        if (string.IsNullOrEmpty(folder)) return null;
        var executable = Path.Combine(folder, ToolId(tool) + ".exe");
        return File.Exists(executable) ? executable : null;
    }

    /// <summary>The user's C and C++ files: the runtime libraries and generated files are left out.</summary>
    public static IReadOnlyList<string> SourceFiles(string sourceDirectory) =>
        !Directory.Exists(sourceDirectory) ? [] : [.. Directory.EnumerateFiles(sourceDirectory, "*", SearchOption.AllDirectories)
            .Where(path => Path.GetExtension(path).ToLowerInvariant() is ".c" or ".cpp" or ".cc")
            .Where(path => Path.GetFileName(path) is var name &&
                !name.StartsWith("retro_", StringComparison.OrdinalIgnoreCase) &&
                !name.StartsWith("cslink", StringComparison.OrdinalIgnoreCase) &&
                name is not ("designer_form.c" or "gui_task.c" or "petwin_form.c" or "gfxwin_form.c"))
            .Order(StringComparer.OrdinalIgnoreCase)];

    /// <summary>The command lines for one project: one for Cppcheck, one per language for clang-tidy.</summary>
    public static IReadOnlyList<AnalysisStep> Plan(AnalysisTool tool, string executable, string projectDirectory,
        string sourceDirectory, string platformId)
    {
        var files = SourceFiles(sourceDirectory);
        if (files.Count == 0) return [];
        if (tool == AnalysisTool.Cppcheck)
        {
            var arguments = new List<string>
            {
                "--enable=warning,style,performance,portability", "--inline-suppr", "--quiet", "--max-configs=4",
                "--suppress=missingIncludeSystem", "--template={file}:{line}:{column}: {severity}: {message} [{id}]",
                "--std=c99", "--std=c++03",
            };
            if (!WideInt.Contains(platformId) && !HasWideInt(platformId) && SixteenBitPlatform(executable) is { } platform)
                arguments.Add("--platform=" + platform);
            arguments.AddRange(["-I", sourceDirectory]);
            arguments.AddRange(files);
            return [new(executable, arguments, projectDirectory)];
        }

        var ownChecks = File.Exists(Path.Combine(projectDirectory, ".clang-tidy"));
        return [.. files.GroupBy(file => Path.GetExtension(file).Equals(".c", StringComparison.OrdinalIgnoreCase))
            .Select(group =>
            {
                var arguments = new List<string>(group) { "--quiet" };
                if (!ownChecks) arguments.Add("--checks=" + DefaultLintChecks);
                arguments.AddRange(["--", "-I", sourceDirectory, group.Key ? "-std=c99" : "-std=c++98"]);
                return new AnalysisStep(executable, arguments, projectDirectory);
            })];
    }

    /// <summary>The description of a 16-bit int that ships with Cppcheck (beside it, or under share in MSYS2).</summary>
    private static string? SixteenBitPlatform(string executable)
    {
        var folder = Path.GetDirectoryName(executable) ?? string.Empty;
        return new[]
        {
            Path.Combine(folder, "platforms", "avr8.xml"),
            Path.GetFullPath(Path.Combine(folder, "..", "share", "cppcheck", "platforms", "avr8.xml")),
        }.FirstOrDefault(File.Exists);
    }

    [GeneratedRegex(@"(?m)(?<=:\d+:\d+: )(style|performance|portability|information)(?=: )")]
    private static partial Regex OtherSeverity();

    /// <summary>Cppcheck's extra severities become the ones the Problems list knows.</summary>
    public static string Normalise(string output) =>
        OtherSeverity().Replace(output, match => match.Value == "information" ? "note" : "warning");

    /// <summary>Runs the steps and returns their combined, normalised output. Cancelling stops the running tool.</summary>
    public static async Task<string> RunAsync(IReadOnlyList<AnalysisStep> steps, CancellationToken cancellation = default)
    {
        var text = new System.Text.StringBuilder();
        foreach (var step in steps)
        {
            var start = new ProcessStartInfo(step.FileName)
            {
                WorkingDirectory = step.WorkingDirectory,
                UseShellExecute = false,
                CreateNoWindow = true,
                RedirectStandardOutput = true,
                RedirectStandardError = true,
            };
            foreach (var argument in step.Arguments) start.ArgumentList.Add(argument);
            using var process = Process.Start(start) ?? throw new InvalidOperationException("Could not start " + step.FileName);
            var output = process.StandardOutput.ReadToEndAsync(cancellation);
            var errors = process.StandardError.ReadToEndAsync(cancellation);
            try
            {
                await process.WaitForExitAsync(cancellation);
            }
            catch (OperationCanceledException)
            {
                process.Kill(entireProcessTree: true);
                throw;
            }

            text.Append(await output).Append(await errors);
        }

        return Normalise(text.ToString());
    }
}
