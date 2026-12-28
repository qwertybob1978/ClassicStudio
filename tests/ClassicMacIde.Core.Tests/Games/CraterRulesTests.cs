using System.Diagnostics;
using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Platforms.Source;
using ClassicMacIde.Core.Testing;

namespace ClassicMacIde.Core.Tests.Games;

public sealed class CraterRulesTests
{
    [Fact]
    public void TheDefaultTerrainExportsAndAnOverhangIsRejected()
    {
        var source = GameTestGames.TemplateSources(CraterProjectAssets.Id);
        var level = LevelDocument.FromJson(source[CraterProjectAssets.LevelFile]);
        var original = CraterProjectAssets.LandscapeHeader(level);
        var x = 0;
        var topOfGround = Enumerable.Range(0, level.Height).First(y => level.Cells[y * level.Width + x] == 1);
        level.Cells[(topOfGround - 1) * level.Width + x] = 1;
        Assert.NotEqual(original, CraterProjectAssets.LandscapeHeader(level));
        level.Cells[x] = 1;
        Assert.Throws<InvalidDataException>(() => CraterProjectAssets.LandscapeHeader(level));
    }

    [Fact]
    public void ThePlayerInterfaceReachesEveryEnding()
    {
        if (HostGameTestDriver.FindGcc() is null)
        {
            Assert.NotEqual("1", Environment.GetEnvironmentVariable("CMS_REQUIRE_GCC"));
            return;
        }
        var game = GameTestGames.Find(CraterProjectAssets.Id)!;
        var sources = GameTestGames.TemplateSources(game.Id);
        var scripts = GameTestGenerator.ForGame(game, sources);
        Assert.Equal(game.Endings.Count, scripts.Count);
        var work = Directory.CreateTempSubdirectory("cms-crater-endings-");
        try
        {
            var driver = new HostGameTestDriver(sources, work.FullName);
            foreach (var script in scripts)
            {
                var result = GameTestRunner.Run(script, driver);
                Assert.True(result.Status == GameTestStatus.Passed, $"{script.Name} {result.Message}");
            }
        }
        finally
        {
            work.Delete(recursive: true);
        }
    }

    [Fact]
    public async Task TrajectoriesDamageShopAndMatchRules()
    {
        var compiler = HostGameTestDriver.FindGcc();
        if (compiler is null)
        {
            Assert.NotEqual("1", Environment.GetEnvironmentVariable("CMS_REQUIRE_GCC"));
            return;
        }

        var source = Path.Combine(RetroCompileTests.RepoRoot(), "src", "ClassicMacIde.Core", "Platforms", "Source", "Games");
        var probe = Path.Combine(RetroCompileTests.RepoRoot(), "tests", "ClassicMacIde.Core.Tests", "Games", "CraterRulesProbe.c");
        var work = Directory.CreateTempSubdirectory("cms-crater-");
        try
        {
            var exe = Path.Combine(work.FullName, OperatingSystem.IsWindows() ? "crater.exe" : "crater");
            var compilerDirectory = Path.GetDirectoryName(compiler)!;
            await Run(compiler, work.FullName, compilerDirectory, "-std=c99", "-Wall", "-Wextra", "-Werror", "-pedantic", "-I", source,
                Path.Combine(source, "crater_engine.c"), probe, "-o", exe);
            await Run(exe, work.FullName, compilerDirectory);
        }
        finally
        {
            work.Delete(recursive: true);
        }
    }

    private static async Task Run(string executable, string directory, string compilerDirectory, params string[] arguments)
    {
        var start = new ProcessStartInfo(executable)
        {
            WorkingDirectory = directory,
            UseShellExecute = false,
            RedirectStandardOutput = true,
            RedirectStandardError = true,
            CreateNoWindow = true,
        };
        start.Environment["PATH"] = compilerDirectory + Path.PathSeparator + start.Environment["PATH"];
        foreach (var argument in arguments) start.ArgumentList.Add(argument);
        using var process = Process.Start(start)!;
        var output = process.StandardOutput.ReadToEndAsync();
        var error = process.StandardError.ReadToEndAsync();
        using var timeout = new CancellationTokenSource(TimeSpan.FromSeconds(30));
        try
        {
            await process.WaitForExitAsync(timeout.Token);
        }
        catch (OperationCanceledException)
        {
            if (!process.HasExited) process.Kill(entireProcessTree: true);
            throw;
        }
        Assert.True(process.ExitCode == 0, $"{Path.GetFileName(executable)} exited with {process.ExitCode}\n{await output}{await error}");
    }
}
