using System.Diagnostics;
using System.Text.RegularExpressions;
using ClassicMacIde.Core.Platforms;
using ClassicMacIde.Core.Platforms.Source;
using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Tests.Games;

/// <summary>
/// The C64 graphics layer keeps the screen at $8800, and retro_gfx_open refuses to start a game whose program and BSS
/// reach past it. Such a game still builds, so every C64 example is built here and measured (skipped without cc65).
/// </summary>
public class C64GameMemoryTests
{
    private const int ScreenStart = 0x8800;

    [Theory]
    [InlineData("c64")]
    [InlineData("c64u")]
    public void EveryC64ExampleEndsBelowTheScreen(string platformId)
    {
        var repository = FindRepository();
        Assert.NotNull(repository);
        var platform = DesignerPlatforms.For(platformId);
        var profile = platform.TargetProfiles.First(candidate => PortableGameTemplate.GraphicsAvailable(platformId, candidate.Id));
        var root = Directory.CreateTempSubdirectory("c64memory");
        try
        {
            var failures = new List<string>();
            var measured = 0;
            foreach (var template in PortableGameTemplate.GraphicsTemplatesFor(platformId, profile.Id))
            {
                var directory = Path.Combine(root.FullName, template.Id.Replace("+gfx", ""));
                var project = ExampleGames.Create(platformId, template.Id, directory, profile.Id);
                var plan = SourceBuildPlan.Create(platformId, profile.Id, Path.GetFileNameWithoutExtension(project), directory, repository!);
                if (!plan.CanBuild) return; // cc65 is a local, git-ignored tool.

                // Mars Conquest brings its own graphics file with another memory layout; the limit is the shared layer's.
                var layer = Directory.EnumerateFiles(directory, "retro_gfx_c64.c", SearchOption.AllDirectories).First();
                if (!File.ReadAllText(layer).Contains("> 0x8800u) return -1", StringComparison.Ordinal)) continue;
                measured++;

                Directory.CreateDirectory(Path.Combine(directory, "build"));
                foreach (var copy in plan.Copies) File.Copy(copy.Source, copy.Destination, true);
                foreach (var file in plan.Files) File.WriteAllText(file.Path, file.Content);
                var map = Path.Combine(directory, "build", "memory.map");
                var linked = false;
                foreach (var step in plan.Steps)
                {
                    var link = Path.GetFileNameWithoutExtension(step.FileName).Equals("cl65", StringComparison.OrdinalIgnoreCase);
                    var start = new ProcessStartInfo(step.FileName) { WorkingDirectory = step.WorkingDirectory, RedirectStandardOutput = true, RedirectStandardError = true };
                    if (link) { start.ArgumentList.Add("-m"); start.ArgumentList.Add(map); }
                    foreach (var argument in step.Arguments) start.ArgumentList.Add(argument);
                    foreach (var (key, value) in step.Environment ?? new Dictionary<string, string>()) start.Environment[key] = value;
                    using var process = Process.Start(start)!;
                    var errors = process.StandardError.ReadToEndAsync();
                    var output = process.StandardOutput.ReadToEnd();
                    process.WaitForExit();
                    Assert.True(process.ExitCode == 0, $"{template.Id}: {output}{errors.Result}");
                    if (link) { linked = true; break; }
                }

                Assert.True(linked, $"{template.Id}: no cl65 step");
                var bss = Regex.Match(File.ReadAllText(map), @"^BSS\s+[0-9A-F]+\s+([0-9A-F]+)", RegexOptions.Multiline);
                Assert.True(bss.Success, $"{template.Id}: no BSS segment in the map");
                var end = Convert.ToInt32(bss.Groups[1].Value, 16); // the last byte used
                if (Environment.GetEnvironmentVariable("CMS_MAPS") is { } maps) File.Copy(map, Path.Combine(maps, platformId + "-" + template.Id + ".map"), true);
                if (end >= ScreenStart) failures.Add($"{template.Id} ends at ${end:X4}");
            }

            Assert.True(measured > 5, $"only {measured} games were measured");
            Assert.True(failures.Count == 0, string.Join(Environment.NewLine, failures));
        }
        finally
        {
            root.Delete(true);
        }
    }

    private static string? FindRepository()
    {
        for (var directory = new DirectoryInfo(AppContext.BaseDirectory); directory is not null; directory = directory.Parent)
        {
            if (Directory.Exists(Path.Combine(directory.FullName, "src", "ClassicMacIde.Core"))) return directory.FullName;
        }

        return null;
    }
}
