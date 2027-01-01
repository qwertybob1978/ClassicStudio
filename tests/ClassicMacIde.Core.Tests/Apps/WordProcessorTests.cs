using System.Diagnostics;
using ClassicMacIde.Core.Designer;
using ClassicMacIde.Core.Platforms;
using ClassicMacIde.Core.Platforms.Source;
using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Tests.Apps;

/// <summary>
/// The word processor wizard templates, workspaces and control layouts.
/// </summary>
public sealed class WordProcessorTests : WordProcessorWorkspace
{
    [Fact]
    public void EveryPlatformOffersTheWordProcessorAsADesktopTemplate()
    {
        foreach (var platformId in WordProcessorTemplate.PlatformIds)
        {
            var platform = DesignerPlatforms.For(platformId);
            var profile = platform.TargetProfiles.First(item => item.Id == WordProcessorTemplate.DefaultProfileId(platformId));
            IRetroPlatform catalog = platform;
            var hardware = catalog.Versions.SelectMany(version => version.Hardware).First(item => item.Id == profile.Id);
            var version = catalog.Versions.First(item => item.Hardware.Contains(hardware));
            var templates = catalog.GetTemplates(version, hardware, RetroSoftwareType.Desktop);
            Assert.Contains(templates, template => template.Id == WordProcessorTemplate.TemplateId);
        }
    }

    [Theory]
    [InlineData("mac")]
    [InlineData("dos-x86")]
    [InlineData("amiga")]
    [InlineData("c64")]
    [InlineData("apple2")]
    [InlineData("cpm-z80")]
    public void TheTemplateCreatesACompleteWorkspace(string platformId)
    {
        var project = WordProcessorTemplate.CreateWorkspace(platformId, WordProcessorTemplate.TemplateId, Path.Combine(WorkDirectory, platformId));
        var directory = Path.GetDirectoryName(project)!;
        var source = Path.Combine(directory, GameWorkspace.SourceFolder);
        Assert.True(File.Exists(project));
        Assert.True(File.Exists(Path.Combine(source, "wp_core.c")));
        Assert.True(File.Exists(Path.Combine(source, "wp_core.h")));
        Assert.True(File.Exists(Path.Combine(source, "wp_config.h")));
        Assert.True(File.Exists(Path.Combine(source, "welcome.wps")));
        foreach (var folder in new[] { "docs", "build" })
        {
            Assert.True(Directory.Exists(Path.Combine(directory, folder)));
        }

        var loaded = StudioProjectSerializer.Load(project, DesignerPlatforms.For(platformId).CreateWidgetRegistry());
        Assert.Equal(platformId == "c64" || platformId == "dos-x86" || platformId == "amiga", loaded.Controls.Count > 0);
    }

    [Theory]
    [InlineData("dos-x86", "dos-8088-hercules", 9, 12)]
    [InlineData("dos-x86", "dos-8088-cga-640", 9, 12)]
    [InlineData("amiga", "amiga-1200", 9, 8)]
    [InlineData("amiga", "amiga-500", 9, 8)]
    [InlineData("amiga", "amiga-a1200-hires-lace-256", 10, 8)]
    [InlineData("c64", "c64-pal", 8, 16)]
    [InlineData("c64", "c128-native-80", 8, 16)]
    public void ToolbarLabelsFitTheirButtons(string platformId, string profileId, int characterWidth, int padding)
    {
        // The widest glyph of the platform font times the label length plus the button padding must fit the button, and
        // every control must lie inside the screen, so no label is clipped or overflows.
        var project = WordProcessorTemplate.CreateWorkspace(platformId, WordProcessorTemplate.TemplateId,
            Path.Combine(WorkDirectory, "fit-" + profileId), profileId);
        var platform = DesignerPlatforms.For(platformId);
        var profile = platform.TargetProfiles.First(item => item.Id == profileId);
        var loaded = StudioProjectSerializer.Load(project, platform.CreateWidgetRegistry());
        var buttons = loaded.Controls.Where(control => control.WidgetTypeId is "button" or "pw-button").ToList();
        Assert.True(buttons.Count >= 9, string.Join(",", loaded.Controls.Select(c => c.Id + ":" + c.WidgetTypeId)));
        foreach (var button in buttons)
        {
            Assert.True(button.Text.Length * characterWidth + padding <= button.Width,
                $"{button.Id} '{button.Text}' needs {button.Text.Length * characterWidth + padding}px but is {button.Width}px wide");
            Assert.True(button.X >= 0 && button.X + button.Width <= profile.ScreenWidth, $"{button.Id} leaves the screen");
        }

        for (var i = 0; i < buttons.Count; i++)
        {
            for (var j = i + 1; j < buttons.Count; j++)
            {
                var (a, b) = (buttons[i], buttons[j]);
                var overlap = a.X < b.X + b.Width && b.X < a.X + a.Width && a.Y < b.Y + b.Height && b.Y < a.Y + a.Height;
                Assert.False(overlap, $"{a.Id} overlaps {b.Id}");
            }
        }
    }
}

public sealed class WordProcessorHostTests : WordProcessorWorkspace
{
    [Fact]
    public void CoreUnitTestsPassOnTheHostWithStrictC89()
    {
        if (FindGcc() is not { } gcc) { return; }
        Directory.CreateDirectory(WorkDirectory);
        var exe = Path.Combine(WorkDirectory, "wp_core_test.exe");
        var apps = AppsSource();
        var test = Path.Combine(WordProcessorBuildTools.RepoRoot(), "tests", "ClassicMacIde.Core.Tests", "Apps", "wp_core_test.c");
        var (code, output) = WordProcessorBuildTools.Run(gcc, ["-std=c89", "-pedantic", "-Wall", "-Wextra", "-Werror", "-I" + apps,
            Path.Combine(apps, "wp_core.c"), test, "-o", exe]);
        Assert.True(code == 0, output);
        (code, output) = WordProcessorBuildTools.Run(exe, [], WorkDirectory);
        Assert.True(code == 0, output);
        Assert.Contains("0 failures", output, StringComparison.Ordinal);
    }

    [Fact]
    public void CpmEditorRunsOnTheHostAndSavesWithWordStarKeys()
    {
        if (FindGcc() is not { } gcc) { return; }
        var dir = Path.Combine(WorkDirectory, "cpm-host");
        Directory.CreateDirectory(dir);
        File.WriteAllText(Path.Combine(dir, "wp_config.h"), "#define WP_CAPACITY 5000\n");
        var apps = AppsSource();
        var exe = Path.Combine(dir, "cpm.exe");
        var (code, output) = WordProcessorBuildTools.Run(gcc, ["-DWP_HOST", "-I" + dir, "-I" + apps, Path.Combine(apps, "wp_cpm_main.c"),
            Path.Combine(apps, "wp_core.c"), "-o", exe]);
        Assert.True(code == 0, output);
        // "Hi", Ctrl+K S (save), the file name, Return, Ctrl+K X (exit).
        (code, output) = WordProcessorBuildTools.Run(exe, [], dir, System.Text.Encoding.ASCII.GetBytes("Hi\u000bsout.wps\r\u000bx"));
        Assert.True(code == 0, output);
        var saved = File.ReadAllText(Path.Combine(dir, "out.wps"));
        Assert.StartsWith("Hi", saved, StringComparison.Ordinal);
        Assert.Contains("Word Processor", saved, StringComparison.Ordinal);
    }

    private static string? FindGcc()
    {
        foreach (var candidate in new[] { @"C:\msys64\mingw64\bin\gcc.exe", @"C:\msys64\ucrt64\bin\gcc.exe", "/usr/bin/gcc" })
        {
            if (File.Exists(candidate)) return candidate;
        }

        foreach (var directory in (Environment.GetEnvironmentVariable("PATH") ?? "").Split(Path.PathSeparator))
        {
            foreach (var name in new[] { "gcc.exe", "gcc" })
            {
                var path = Path.Combine(directory, name);
                if (File.Exists(path)) return path;
            }
        }

        return null;
    }

    private static string AppsSource() => Path.Combine(WordProcessorBuildTools.RepoRoot(), "src", "ClassicMacIde.Core", "Platforms", "Source", "Apps");
}

public sealed class WordProcessorDosBuildTests
{
    [Theory]
    [InlineData("dos-8088-hercules", "hercules")]
    [InlineData("dos-8088-cga-640", "cga640")]
    public void DosWorkspaceCompilesWithOpenWatcom(string profileId, string display)
    {
        var root = WordProcessorBuildTools.RepoRoot();
        var tools = Core.Platforms.Dos.DosToolchain.Locate([root]);
        if (!OperatingSystem.IsWindows() || !tools.CanBuild) { return; } // Open Watcom or FreeRTOS not installed: skipped
        var directory = Path.Combine(root, ".local-tools", "compile-tests", "wp-" + profileId);
        if (Directory.Exists(directory)) Directory.Delete(directory, true);
        WordProcessorTemplate.CreateWorkspace("dos-x86", WordProcessorTemplate.TemplateId, directory, profileId);
        var (code, output) = WordProcessorBuildTools.Run(Environment.GetEnvironmentVariable("ComSpec") ?? "cmd.exe",
            ["/d", "/c", Path.Combine(tools.RuntimeDirectory!, "build.bat"), directory], directory, null,
            new Dictionary<string, string>
            {
                ["WATCOM"] = tools.WatcomDirectory!,
                ["FREERTOS_KERNEL"] = tools.KernelDirectory!,
                ["FREERTOSX86_DISPLAY"] = display,
            }, 900_000);
        Assert.True(code == 0 && File.Exists(Path.Combine(directory, "build", "FRTOSGUI.EXE")), output);
    }

    [Fact]
    public void DosTextModeWorkspaceCompilesWithOpenWatcom()
    {
        var root = WordProcessorBuildTools.RepoRoot();
        var tools = Core.Platforms.Dos.DosToolchain.Locate([root]);
        if (!OperatingSystem.IsWindows() || tools.WatcomDirectory is null || !tools.CanBuild) { return; }
        var directory = Path.Combine(root, ".local-tools", "compile-tests", "wp-dos-text");
        if (Directory.Exists(directory)) Directory.Delete(directory, true);
        WordProcessorTemplate.CreateWorkspace("dos-x86", WordProcessorTemplate.TextTemplateId, directory, "dos-8088-hercules");
        var (code, output) = WordProcessorBuildTools.Run(Environment.GetEnvironmentVariable("ComSpec") ?? "cmd.exe",
            ["/d", "/c", Path.Combine(tools.RuntimeDirectory!, "build.bat"), directory], directory, null,
            new Dictionary<string, string> { ["WATCOM"] = tools.WatcomDirectory!, ["FREERTOS_KERNEL"] = tools.KernelDirectory! }, 300_000);
        Assert.True(code == 0 && File.Exists(Path.Combine(directory, "build", "FRTOSGUI.EXE")), output);
    }
}

public sealed class WordProcessorMacBuildTests
{
    [RetroFact]
    public void MacWorkspaceCompilesWithRetro68()
    {
        var root = WordProcessorBuildTools.RepoRoot();
        var directory = Path.Combine(root, ".local-tools", "compile-tests", "wp-mac");
        if (Directory.Exists(directory)) Directory.Delete(directory, true);
        var project = WordProcessorTemplate.CreateWorkspace("mac", WordProcessorTemplate.TemplateId, directory);
        DesignerPlatforms.For("mac").WriteGeneratedSources(
            StudioProjectSerializer.Load(project, DesignerPlatforms.For("mac").CreateWidgetRegistry()), directory);
        var source = Path.Combine(directory, "src");
        var build = Path.Combine(directory, "build");
        Assert.True(File.Exists(Path.Combine(source, "CMakeLists.txt")));
        var (code, output) = RetroToolchain.Bash(
            "set -e; cmake -S '" + RetroToolchain.ToWslPath(source) + "' -B '" + RetroToolchain.ToWslPath(build) +
            "' -DCMAKE_TOOLCHAIN_FILE=$HOME/retro68-build/toolchain/m68k-apple-macos/cmake/retro68.toolchain.cmake" +
            " && cmake --build '" + RetroToolchain.ToWslPath(build) + "' --parallel");
        Assert.True(code == 0 && Directory.GetFiles(build, "*.APPL").Length + Directory.GetFiles(build, "*.dsk").Length > 0, output);
    }
}

public sealed class WordProcessorSourceBuildTests
{
    [Theory]
    [InlineData("c64", "c64-pal")]
    [InlineData("c64", "c128-native-80")]
    [InlineData("apple2", "apple-iie")]
    [InlineData("cpm-z80", "c128-cpm")]
    [InlineData("amiga", "amiga-1200")]
    [InlineData("amiga", "amiga-500")]
    [InlineData("amiga", "amiga-a1200-hires-lace-256")]
    public void SourcePlatformWorkspacesCompileWithTheirToolchain(string platformId, string profileId)
    {
        var root = WordProcessorBuildTools.RepoRoot();
        var directory = Path.Combine(root, ".local-tools", "compile-tests", "wp-" + profileId);
        if (Directory.Exists(directory)) Directory.Delete(directory, true);
        var project = WordProcessorTemplate.CreateWorkspace(platformId, WordProcessorTemplate.TemplateId, directory, profileId);
        var plan = SourceBuildPlan.Create(platformId, profileId, Path.GetFileNameWithoutExtension(project), directory, root);
        if (!plan.CanBuild) { return; } // toolchain not installed: skipped
        Assert.True(Built(plan, directory, out var output), output);
    }

    private static bool Built(SourceBuildPlan plan, string directory, out string output)
    {
        Directory.CreateDirectory(Path.Combine(directory, "build"));
        foreach (var copy in plan.Copies) File.Copy(copy.Source, copy.Destination, true);
        foreach (var file in plan.Files) File.WriteAllText(file.Path, file.Content);
        output = "";
        foreach (var step in plan.Steps)
        {
            var (code, text) = WordProcessorBuildTools.Run(step.FileName, step.Arguments, step.WorkingDirectory,
                step.StdinFile is null ? null : File.ReadAllBytes(step.StdinFile), step.Environment?.ToDictionary(p => p.Key, p => p.Value), timeoutMilliseconds: 900_000);
            output += text;
            if (code != 0) return false;
        }

        return File.Exists(plan.ProgramPath);
    }
}

public abstract class WordProcessorWorkspace : IDisposable
{
    protected string WorkDirectory { get; } = Path.Combine(Path.GetTempPath(), "cms-wp-" + Guid.NewGuid().ToString("N"));

    public void Dispose()
    {
        try { Directory.Delete(WorkDirectory, true); } catch (IOException) { }
        GC.SuppressFinalize(this);
    }
}

internal static class WordProcessorBuildTools
{
    internal static (int Code, string Output) Run(string file, IEnumerable<string> arguments, string? workingDirectory = null,
        byte[]? input = null, IDictionary<string, string>? environment = null, int timeoutMilliseconds = 120_000)
    {
        var start = new ProcessStartInfo(file)
        {
            RedirectStandardOutput = true,
            RedirectStandardError = true,
            RedirectStandardInput = input is not null,
            UseShellExecute = false,
            CreateNoWindow = true,
            WorkingDirectory = workingDirectory ?? "",
        };
        foreach (var argument in arguments) start.ArgumentList.Add(argument);
        foreach (var (key, value) in environment ?? new Dictionary<string, string>()) start.Environment[key] = value;
        if (Path.GetDirectoryName(file) is { Length: > 0 } bin) start.Environment["PATH"] = bin + Path.PathSeparator + start.Environment["PATH"];
        using var process = Process.Start(start)!;
        if (input is not null)
        {
            process.StandardInput.BaseStream.Write(input);
            process.StandardInput.Close();
        }

        var output = process.StandardOutput.ReadToEndAsync();
        var error = process.StandardError.ReadToEndAsync();
        if (!process.WaitForExit(timeoutMilliseconds)) { process.Kill(true); return (-1, "timed out"); }
        return (process.ExitCode, output.Result + error.Result);
    }

    internal static string RepoRoot()
    {
        var directory = new DirectoryInfo(AppContext.BaseDirectory);
        while (directory is not null && !File.Exists(Path.Combine(directory.FullName, "ClassicMacIde.slnx")))
        {
            directory = directory.Parent;
        }

        return directory?.FullName ?? throw new DirectoryNotFoundException("Repository root not found.");
    }
}
