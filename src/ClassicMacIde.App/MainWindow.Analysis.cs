using System.IO;
using System.Windows;
using ClassicMacIde.Core;
using ClassicMacIde.Core.Building;
using ClassicMacIde.Core.Tooling;

namespace ClassicMacIde.App;

/// <summary>Run &gt; Analyze Code (Cppcheck) and Lint Code (clang-tidy).</summary>
public partial class MainWindow
{
    private bool _analysing;

    private async void AnalyzeCode_Click(object sender, RoutedEventArgs e) =>
        await RunAnalysisAsync(AnalysisTool.Cppcheck, "Analyze Code");

    private async void LintCode_Click(object sender, RoutedEventArgs e) =>
        await RunAnalysisAsync(AnalysisTool.ClangTidy, "Lint Code");

    private async Task RunAnalysisAsync(AnalysisTool tool, string title)
    {
        if (_analysing) return;
        if (ProjectFolder is not { } folder)
        {
            StatusText.Text = "Save the project first so its source files can be checked.";
            return;
        }

        if (_codeFileDirty && !SaveCurrentCodeFile()) return;

        BuildOutput.Clear();
        SetBuildOutputVisible(true);
        var name = CodeAnalysis.ToolId(tool);
        _analysing = true;
        try
        {
            var executable = CodeAnalysis.Locate(tool, FindWorkspaceRoot());
            if (executable is null)
            {
                AppendBuildOutput($"{name} was not found. Install it with Help > Install tools (component {name}), " +
                                  $"or set its folder in Tools > Options > {name}.");
                StatusText.Text = $"{title}: {name} is not installed.";
                return;
            }

            var sources = Path.Combine(folder, ProjectSourceFolder);
            var steps = CodeAnalysis.Plan(tool, executable, folder, sources, _platform.Id);
            if (steps.Count == 0)
            {
                StatusText.Text = $"{title}: this project has no C or C++ files of its own.";
                return;
            }

            StatusText.Text = $"{title}: running {name}...";
            var output = await CodeAnalysis.RunAsync(steps);
            AppendBuildOutput(output.Trim());
            var found = BuildDiagnosticParser.Parse(output).Where(d => d.Severity != BuildDiagnosticSeverity.Note).ToArray();
            ShowProblems(found, showWhenEmpty: true);
            StatusText.Text = found.Length == 0
                ? $"{title}: {name} reported no problems."
                : $"{title}: {found.Length} finding{(found.Length == 1 ? string.Empty : "s")} (see Problems).";
        }
        catch (Exception error) when (error is IOException or InvalidOperationException or System.ComponentModel.Win32Exception)
        {
            AppendBuildOutput(error.Message);
            StatusText.Text = $"{title} failed. See Output.";
        }
        finally
        {
            _analysing = false;
        }
    }
}
