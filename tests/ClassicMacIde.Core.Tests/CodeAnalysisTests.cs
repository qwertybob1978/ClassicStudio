using ClassicMacIde.Core.Building;
using ClassicMacIde.Core.Tooling;

namespace ClassicMacIde.Core.Tests;

public sealed class CodeAnalysisTests : IDisposable
{
    private readonly DirectoryInfo _root = Directory.CreateTempSubdirectory("cms-analysis");
    private readonly string _src;

    public CodeAnalysisTests()
    {
        _src = Directory.CreateDirectory(Path.Combine(_root.FullName, "src")).FullName;
    }

    public void Dispose() => _root.Delete(recursive: true);

    private void Write(string name, string text = "int main(void) { return 0; }\n") => File.WriteAllText(Path.Combine(_src, name), text);

    [Fact]
    public void ChecksTheProjectsOwnFilesOnly()
    {
        foreach (var name in new[] { "main.c", "rules.cpp", "retro_gfx_c64.c", "cslink.c", "designer_form.c", "game.h" }) Write(name);

        Assert.Equal(["main.c", "rules.cpp"], CodeAnalysis.SourceFiles(_src).Select(Path.GetFileName));
    }

    [Fact]
    public void LintRunsOncePerLanguageAndRespectsTheProjectsOwnChecks()
    {
        Write("main.c");
        Write("rules.cpp");

        var steps = CodeAnalysis.Plan(AnalysisTool.ClangTidy, "clang-tidy.exe", _root.FullName, _src, "c64");
        Assert.Equal(2, steps.Count);
        Assert.Contains("--checks=" + CodeAnalysis.DefaultLintChecks, steps[0].Arguments);
        Assert.Contains("-std=c99", steps[0].Arguments);
        Assert.Contains("-std=c++98", steps[1].Arguments);

        File.WriteAllText(Path.Combine(_root.FullName, ".clang-tidy"), "Checks: '-*,bugprone-*'\n");
        Assert.DoesNotContain(CodeAnalysis.Plan(AnalysisTool.ClangTidy, "clang-tidy.exe", _root.FullName, _src, "c64"),
            step => step.Arguments.Any(argument => argument.StartsWith("--checks", StringComparison.Ordinal)));
    }

    [Fact]
    public void EveryFindingBecomesAProblem()
    {
        var output = CodeAnalysis.Normalise("main.c:3:5: style: Condition is always true [x]\nmain.c:4:1: error: Null pointer [y]\n");

        Assert.Equal([BuildDiagnosticSeverity.Warning, BuildDiagnosticSeverity.Error],
            BuildDiagnosticParser.Parse(output).Select(d => d.Severity));
    }

    [Fact]
    public async Task TheRealToolsReportAFault()
    {
        Write("main.c", "int main(void)\n{\n    int a[4];\n    int i;\n    for (i = 0; i <= 4; i++) a[i] = i;\n    if (i = 3) return a[0];\n    return 0;\n}\n");
        foreach (var tool in new[] { AnalysisTool.Cppcheck, AnalysisTool.ClangTidy })
        {
            if (CodeAnalysis.Locate(tool) is not { } executable) continue; // both tools are optional

            var output = await CodeAnalysis.RunAsync(CodeAnalysis.Plan(tool, executable, _root.FullName, _src, "c64"));

            Assert.Contains(BuildDiagnosticParser.Parse(output), d => d.File!.EndsWith("main.c", StringComparison.Ordinal) && d.Line is 5 or 6);
        }
    }
}
