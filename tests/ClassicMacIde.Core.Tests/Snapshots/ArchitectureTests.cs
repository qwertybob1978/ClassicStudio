using System.Text.RegularExpressions;
using ClassicMacIde.Core.Platforms;

namespace ClassicMacIde.Core.Tests.Snapshots;

/// <summary>
/// Limits that only go down while the code is being restructured. When a refactoring lowers a count, lower the limit
/// here in the same commit; never raise one.
/// </summary>
public class ArchitectureTests
{
    private const int MainWindowFiles = 85;
    private const int PlatformIdComparisons = 385;

    [Fact]
    public void TheMainWindowGetsNoNewPartialFiles()
    {
        var count = Directory.EnumerateFiles(Source("ClassicMacIde.App"), "MainWindow*.cs", SearchOption.AllDirectories)
            .Count(path => !IsBuildOutput(path));

        Assert.True(count <= MainWindowFiles,
            $"{count} MainWindow files, the limit is {MainWindowFiles}: put the new feature in its own class.");
    }

    [Fact]
    public void PlatformIdsAreNotComparedInMorePlaces()
    {
        var ids = string.Join('|', RetroPlatformCatalog.CreateDefault().All.Select(platform => Regex.Escape(platform.Id)));
        var comparison = new Regex($"(?:==|!=|\\bis|\\bor|\\bcase)\\s+\"(?:{ids})\"");
        var count = Directory.EnumerateFiles(Source(), "*.cs", SearchOption.AllDirectories)
            .Where(path => !IsBuildOutput(path))
            .Sum(path => comparison.Count(File.ReadAllText(path)));

        Assert.True(count <= PlatformIdComparisons,
            $"{count} comparisons with a platform id, the limit is {PlatformIdComparisons}: ask the platform instead.");
    }

    private static string Source(string project = "") => Path.Combine(RetroCompileTests.RepoRoot(), "src", project);

    private static bool IsBuildOutput(string path) =>
        path.Split(Path.DirectorySeparatorChar, Path.AltDirectorySeparatorChar).Any(part => part is "bin" or "obj");
}
