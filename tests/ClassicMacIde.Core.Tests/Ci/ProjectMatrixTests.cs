using System.Diagnostics;
using System.Text;
using System.Text.Json;
using System.Text.RegularExpressions;
using System.Xml.Linq;
using ClassicMacIde.Core.Basic;
using ClassicMacIde.Core.Building;
using ClassicMacIde.Core.Platforms;
using ClassicMacIde.Core.Platforms.Dos;
using ClassicMacIde.Core.Platforms.Emulators;
using ClassicMacIde.Core.Platforms.Source;
using ClassicMacIde.Core.Platforms.Source.Petwin;
using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Profiles;
using ClassicMacIde.Core.Sound;
using Xunit.Abstractions;

namespace ClassicMacIde.Core.Tests;

/// <summary>
/// The CI check of New Project: creates every template the wizard offers, builds it the way the IDE does and,
/// if asked, starts it in the platform's emulator. It runs only when <c>CMS_PROJECT_MATRIX</c> names a report
/// folder. A failure never stops the run: every combination is reported as passed, failed or skipped.
/// <list type="bullet">
/// <item><c>CMS_PROJECT_MATRIX_ONLY</c>: comma-separated platform ids or <c>platform/profile</c> pairs.</item>
/// <item><c>CMS_PROJECT_MATRIX_RUN=1</c>: try to verify a first frame on supported emulators.</item>
/// <item><c>CMS_PROJECT_MATRIX_ONE_PROFILE=1</c>: the reduced run, one machine profile per platform.</item>
/// <item><c>CMS_PROJECT_MATRIX_SKIP_PASSED</c>: <c>projects.json</c> files of earlier runs, separated by semicolons;
/// what passed there is not run again. Use it to resume an interrupted run.</item>
/// <item><c>CMS_PROJECT_MATRIX_GAMES=1</c>: include only the wizard's game templates.</item>
/// <item><c>CMS_PROJECT_MATRIX_TEMPLATES</c>: comma-separated template ids.</item>
/// <item><c>CMS_PROJECT_MATRIX_INVENTORY=1</c>: list combinations without building them.</item>
/// <item><c>CMS_PROJECT_MATRIX_CAPTURES</c>: optional directory for verified VICE captures.</item>
/// </list>
/// </summary>
public sealed class ProjectMatrixTests(ITestOutputHelper console)
{
    private static readonly TimeSpan BuildLimit = TimeSpan.FromMinutes(15);

    private sealed record Result(string Platform, string Profile, string Template, string Status, string Detail, double Seconds,
        Evidence Evidence);

    private sealed class Evidence
    {
        public string Build { get; set; } = "not tried";
        public string Start { get; set; } = "not tried";
        public string? Size { get; set; }
        public double? StartupFramesPerSecond { get; set; }
    }

    private sealed class Skip(string reason) : Exception(reason);

    internal sealed record Item(IRetroPlatform Platform, string Profile, string Template, RetroSoftwareType Type);

    [Fact]
    public void EveryWizardTemplateCreatesAndBuilds()
    {
        if (Environment.GetEnvironmentVariable("CMS_PROJECT_MATRIX") is not { Length: > 0 } report) return;
        Directory.CreateDirectory(report);
        var root = RetroCompileTests.RepoRoot();
        var only = Environment.GetEnvironmentVariable("CMS_PROJECT_MATRIX_ONLY")?.Split(',', StringSplitOptions.RemoveEmptyEntries);
        var templates = Environment.GetEnvironmentVariable("CMS_PROJECT_MATRIX_TEMPLATES")?.Split(',', StringSplitOptions.RemoveEmptyEntries);
        var games = Environment.GetEnvironmentVariable("CMS_PROJECT_MATRIX_GAMES") == "1";
        var inventory = Environment.GetEnvironmentVariable("CMS_PROJECT_MATRIX_INVENTORY") == "1";
        var launch = Environment.GetEnvironmentVariable("CMS_PROJECT_MATRIX_RUN") == "1";
        var items = Items()
            .Where(item => only is null || only.Contains(item.Platform.Id) || only.Contains($"{item.Platform.Id}/{item.Profile}"))
            .Where(item => !games || item.Type == RetroSoftwareType.Game)
            .Where(item => templates is null || templates.Contains(item.Template))
            .ToList();
        if (Environment.GetEnvironmentVariable("CMS_PROJECT_MATRIX_ONE_PROFILE") == "1") items = OneProfilePerPlatform(items);
        if (Environment.GetEnvironmentVariable("CMS_PROJECT_MATRIX_SKIP_PASSED") is { Length: > 0 } earlier)
        {
            var passed = PassedIn(earlier.Split(';', StringSplitOptions.RemoveEmptyEntries).Select(File.ReadAllText));
            var before = items.Count;
            items = items.Where(item => !passed.Contains((item.Platform.Id, item.Profile, item.Template))).ToList();
            console.WriteLine($"{before - items.Count} of {before} combinations passed in an earlier run and are left out.");
            if (items.Count == 0) return;
        }

        Assert.NotEmpty(items);
        var results = new List<Result>();
        if (inventory)
        {
            Write(report, items.Select(item => new Result(item.Platform.Id, item.Profile, item.Template, "skipped", "inventory", 0,
                new Evidence())).ToArray());
            return;
        }

        foreach (var item in items)
        {
            var work = Directory.CreateTempSubdirectory("cms-matrix-");
            var evidence = new Evidence();
            var clock = Stopwatch.StartNew();
            string status = "passed", detail = string.Empty;
            try
            {
                detail = Check(item, work.FullName, root, launch, evidence);
            }
            catch (Skip skip)
            {
                (status, detail) = ("skipped", skip.Message);
            }
            catch (Exception error)   // one broken template must not hide the others
            {
                (status, detail) = ("failed", error.Message);
                if (evidence.Build == "not tried") evidence.Build = "no";
            }

            results.Add(new(item.Platform.Id, item.Profile, item.Template, status, detail, Math.Round(clock.Elapsed.TotalSeconds, 1), evidence));
            console.WriteLine($"{status,-7} {item.Platform.Id} {item.Profile} {item.Template} {detail}");
            Write(report, results);   // after every item, so a cancelled job still leaves a report
            try { work.Delete(recursive: true); }
            catch (Exception error) when (error is IOException or UnauthorizedAccessException) { }
        }

        Assert.NotEmpty(results);
        var failed = results.Where(result => result.Status == "failed").ToList();
        Assert.True(failed.Count == 0, $"{failed.Count} of {results.Count} templates failed:\n" +
            string.Join("\n", failed.Select(f => $"{f.Platform} {f.Profile} {f.Template}: {f.Detail}")));
    }

    /// <summary>
    /// The reduced run: for each platform the profile that offers the most templates (the first one on a tie), so a
    /// profile the IDE cannot build yet is not the one that is picked.
    /// </summary>
    private static List<Item> OneProfilePerPlatform(IReadOnlyList<Item> items)
    {
        var chosen = items.GroupBy(item => item.Platform.Id)
            .ToDictionary(group => group.Key, group => group.GroupBy(item => item.Profile).MaxBy(profile => profile.Count())!.Key);
        return [.. items.Where(item => chosen[item.Platform.Id] == item.Profile)];
    }

    private static HashSet<(string Platform, string Profile, string Template)> PassedIn(IEnumerable<string> reports) =>
        [.. reports.SelectMany(report => JsonDocument.Parse(report).RootElement.EnumerateArray())
            .Where(result => result.GetProperty("Status").GetString() == "passed")
            .Select(result => (result.GetProperty("Platform").GetString()!, result.GetProperty("Profile").GetString()!,
                result.GetProperty("Template").GetString()!))];

    [Fact]
    public void OnlyWhatPassedEarlierIsLeftOut()
    {
        var passed = PassedIn([
            """
            [{"Platform":"c64","Profile":"c64-pal","Template":"hello","Status":"passed"},
             {"Platform":"c64","Profile":"c64-pal","Template":"blank","Status":"skipped"}]
            """]);

        Assert.Equal([("c64", "c64-pal", "hello")], passed);
    }

    [Fact]
    public void TheReducedRunKeepsOneProfileAndEveryPlatform()
    {
        var all = Items().ToList();
        var reduced = OneProfilePerPlatform(all);

        Assert.Equal(all.Select(item => item.Platform.Id).Distinct(), reduced.Select(item => item.Platform.Id).Distinct());
        Assert.All(reduced.GroupBy(item => item.Platform.Id), platform => Assert.Single(platform.Select(item => item.Profile).Distinct()));
        Assert.Equal("c64-pal", reduced.First(item => item.Platform.Id == "c64").Profile);
    }

    [Fact]
    public void TheFullPipelineRunCoversEveryPlatform()
    {
        var pipeline = File.ReadAllText(Path.Combine(RetroCompileTests.RepoRoot(), ".gitlab-ci.yml"));
        var listed = Regex.Match(pipeline, @"PLATFORM:\s*\[(?<ids>[^\]]*)\]").Groups["ids"].Value
            .Split(',', StringSplitOptions.RemoveEmptyEntries | StringSplitOptions.TrimEntries);

        Assert.Equal(Items().Select(item => item.Platform.Id).Distinct().Order(), listed.Order());
    }

    internal static IEnumerable<Item> Items()
    {
        var seen = new HashSet<string>();
        foreach (var platform in RetroPlatformCatalog.CreateDefault().All)
            foreach (var version in platform.Versions)
                foreach (var hardware in version.Hardware)
                    foreach (var type in platform.GetSoftwareTypes(hardware))
                        foreach (var template in platform.GetTemplates(version, hardware, type))
                        {
                            if (seen.Add($"{platform.Id}|{hardware.Id}|{template.Id}"))
                                yield return new(platform, hardware.Id, template.Id, type);
                        }
    }

    /// <summary>Creates and builds one combination; returns a note for the report.</summary>
    private static string Check(Item item, string work, string root, bool launch, Evidence evidence)
    {
        if (item.Platform is not IDesignerPlatform platform) throw new Skip("the platform cannot create projects yet");
        var profile = platform.TargetProfiles.FirstOrDefault(p => p.Id == item.Profile) ?? TargetProfileCatalog.Find(item.Profile)
            ?? throw new Skip("no target profile");
        var file = Path.Combine(work, "Probe", "Probe.cmideproj");
        Directory.CreateDirectory(Path.GetDirectoryName(file)!);
        file = SoundTutorialProject.IsTrackerTemplate(item.Template)
            ? SoundTutorialWorkspace.CreateAt(file, SoundTutorialProject.Songs[0].Id, profile.Id)
            : GameWorkspace.CreateProject(platform, item.Template, profile, file);
        var directory = Path.GetDirectoryName(file)!;
        var source = Path.Combine(directory, GameWorkspace.SourceFolder);
        var language = JsonDocument.Parse(File.ReadAllText(file)).RootElement.EnumerateObject()
            .FirstOrDefault(p => p.Name.Equals("language", StringComparison.OrdinalIgnoreCase));
        var basic = language.Value.ValueKind == JsonValueKind.String &&
                    language.Value.GetString() == StudioProject.BasicLanguage;

        if (!basic && platform.Id is ("mac" or "dos-x86"))
        {
            var detail = platform.Id == "mac" ? BuildMac(directory, source, root) : BuildDos(directory, profile);
            evidence.Build = "yes";
            return detail;
        }

        SourceBuildPlan plan;
        if (basic)
        {
            var result = BasicBuild.Create(platform.Id, profile.Id, "Probe", directory, root);
            plan = result.Plan ?? throw new InvalidOperationException(
                result.Problem ?? string.Join(" | ", result.Diagnostics.Take(3)));
        }
        else
        {
            plan = SourceBuildPlan.Create(platform.Id, profile.Id, "Probe", directory, root);
        }

        if (!plan.CanBuild) throw new Skip("toolchain missing: " + string.Join("; ", plan.Missing));
        var runner = new MatrixProcessRunner(item.Type == RetroSoftwareType.Game, VicMemoryStart(profile, source, item.Template), evidence);
        var build = new BuildPlanExecutor(runner).ExecuteAsync(plan, directory).GetAwaiter().GetResult();
        if (build.FailedStep is { } failedStep)
        {
            throw BuildFailure(failedStep.FileName, build.ExitCode, runner.Output);
        }

        if (!File.Exists(plan.ProgramPath)) throw new InvalidOperationException("no program was produced");
        evidence.Build = "yes";
        if (!launch) return "built";
        if (plan.RunnerPlatformId is null) return "built (the IDE has no emulator for it)";
        return Launch(plan, profile, directory, root, item.Template, runner.Linker, evidence);
    }

    private sealed class MatrixProcessRunner(bool measureGame, int? vicMemoryStart, Evidence evidence) : IProcessRunner
    {
        private readonly ProcessRunner _runner = new();
        private readonly List<string> _output = [];
        private readonly List<string> _errors = [];

        public Cc65GameEvidence? Linker { get; private set; }

        public IEnumerable<string> Output => _output.Concat(_errors);

        public async Task<int> RunAsync(
            ToolCommand command,
            Action<string, ProcessOutputStream>? reportOutput,
            CancellationToken cancellationToken)
        {
            _output.Clear();
            _errors.Clear();
            var (step, map) = measureGame ? Cc65GameEvidence.AddTo(command) : (command, null);
            using var timeout = CancellationTokenSource.CreateLinkedTokenSource(cancellationToken);
            timeout.CancelAfter(BuildLimit);
            int exitCode;
            try
            {
                exitCode = await _runner.RunAsync(step, (line, stream) =>
                {
                    (stream == ProcessOutputStream.StandardOutput ? _output : _errors).Add(line);
                    reportOutput?.Invoke(line, stream);
                }, timeout.Token).ConfigureAwait(false);
            }
            catch (OperationCanceledException) when (!cancellationToken.IsCancellationRequested && timeout.IsCancellationRequested)
            {
                throw BuildTimeout(step.FileName);
            }

            if (exitCode == 0 && map is not null)
            {
                evidence.Size = "no";
                evidence.Size = map.CheckSize(vicMemoryStart);
                Linker = map;
            }

            return exitCode;
        }
    }

    private static int? VicMemoryStart(TargetProfile profile, string source, string template)
    {
        if (!File.Exists(Path.Combine(source, "retro_gfx_c64.c"))) return null;
        if (template == MarsProjectAssets.LargeTemplateId) return 0xc800;
        // The small Mars renderer has a different character/sprite layout and rejects the exact
        // reservation address too, so count one fewer byte than its first reserved address.
        if (File.Exists(Path.Combine(source, "mars_edition.h")))
        {
            if (profile.PlatformId == PlatformFamily.UltimateId) return 0xc33f;
            return C128Native.IsNative(profile.Id) ? 0xaf7f : 0x9fff;
        }
        return 0x8800;
    }

    private static string Launch(SourceBuildPlan plan, TargetProfile profile, string directory, string root,
        string template, Cc65GameEvidence? linker, Evidence evidence)
    {
        var runner = EmulatorRunners.All.FirstOrDefault(r => r.PlatformId == plan.RunnerPlatformId && r.Supports(profile));
        var executable = runner?.Locate(root);
        if (runner is null || executable is null) return "built; not started: no emulator";
        var command = runner.CreateLaunch(executable, new EmulatorRunRequest(directory, plan.EmulatorPath, profile,
            plan.SystemDiskPath, CartridgePath: plan.CartridgePath));
        var textFord = LinkEditions.BaseTemplate(template) == FordProjectAssets.Id;
        if (runner is ViceRunner && profile.PlatformId is ("c64" or "c64u") &&
            command.Arguments.Contains("-autostart") && plan.EmulatorPath.EndsWith(".prg", StringComparison.OrdinalIgnoreCase) &&
            linker?.Label(textFord ? "_retro_text" : "_retro_gfx_present") is { } frame)
        {
            evidence.Start = "no";
            var cyclesPerSecond = C64Graphics.VicModelForProfile(profile.Id) switch
            {
                "6567" or "6567r56a" or "8562" => 1_022_727.0,
                "6572" => 1_023_440.0,
                _ => 985_248.0,
            };
            var captures = Environment.GetEnvironmentVariable("CMS_PROJECT_MATRIX_CAPTURES");
            var image = string.IsNullOrWhiteSpace(captures) ? null : Path.Combine(captures, $"{profile.Id}-{template}.png");
            var rate = ViceGameStart.Run(command, directory, frame, cyclesPerSecond, image);
            evidence.Start = $"yes, {runner.DisplayName}, {DateTime.UtcNow:yyyy-MM-dd}";
            if (textFord) return $"built; first text screen in {runner.DisplayName}";
            evidence.StartupFramesPerSecond = Math.Round(rate, 2);
            return $"built; first frame in {runner.DisplayName}, {evidence.StartupFramesPerSecond} frames/s during startup sample";
        }

        if (linker is not null)
            return $"built; {runner.DisplayName} first-frame check unavailable for this edition";

        var start = new ProcessStartInfo(command.FileName) { WorkingDirectory = command.WorkingDirectory, UseShellExecute = false };
        foreach (var argument in command.Arguments) start.ArgumentList.Add(argument);
        using var process = Process.Start(start) ?? throw new InvalidOperationException("the emulator did not start");
        try
        {
            if (process.WaitForExit(TimeSpan.FromSeconds(8)) && process.ExitCode != 0)
                throw new InvalidOperationException($"{runner.DisplayName} exited with code {process.ExitCode}");
            return $"built; {runner.DisplayName} process launched (first frame unverified)";
        }
        finally
        {
            // Only the process tree this test started.
            if (!process.HasExited) process.Kill(entireProcessTree: true);
        }
    }

    private static string BuildDos(string directory, TargetProfile profile)
    {
        var tools = DosToolchain.Locate([AppContext.BaseDirectory]);
        var standalone = File.Exists(Path.Combine(directory, "src", "retro_game_dos.c"));
        if (!profile.BuildSupported && !standalone) throw new Skip("the IDE has no build toolchain for this target");
        var missing = tools.GetMissing(requiresKernel: !standalone);
        if (missing.Count > 0) throw new Skip("toolchain missing: " + string.Join("; ", missing));
        var start = new ProcessStartInfo("powershell.exe") { WorkingDirectory = directory };
        foreach (var argument in new[]
                 {
                     "-NoProfile", "-ExecutionPolicy", "Bypass", "-File",
                     Path.Combine(tools.RuntimeDirectory!, "build-and-run.ps1"), "-ProjectDirectory", directory, "-NoLaunch",
                 })
        {
            start.ArgumentList.Add(argument);
        }

        start.Environment["WATCOM"] = tools.WatcomDirectory!;
        if (tools.KernelDirectory is not null) start.Environment["FREERTOS_KERNEL"] = tools.KernelDirectory;
        start.Environment["FREERTOSX86_DISPLAY"] = PcemInstall.DisplayBackendFor(profile);
        Run(start);
        return "built";
    }

    private static string BuildMac(string directory, string source, string root)
    {
        var cmake = Path.Combine(source, "CMakeLists.txt");
        if (!File.Exists(cmake)) throw new Skip("built from the form designer by the IDE only; not covered here");
        var name = Regex.Match(File.ReadAllText(cmake), @"add_application\s*\(\s*(\w+)") is { Success: true } match
            ? match.Groups[1].Value
            : "DesignerForm";
        var build = Path.Combine(directory, "build", "mac");
        var start = new ProcessStartInfo("wsl.exe") { WorkingDirectory = directory };
        foreach (var argument in new[]
                 {
                     "-d", ToolDirectories.WslDistribution, "-e", "bash", Linux(Path.Combine(root, "scripts", "wsl", "build-hello-mac.sh")),
                     Linux(source), Linux(build), name, ToolDirectories.Retro68Toolchain,
                 })
        {
            start.ArgumentList.Add(argument);
        }

        Run(start);
        return "built";

        static string Linux(string path) =>
            "/mnt/" + char.ToLowerInvariant(path[0]) + path[2..].Replace('\\', '/');
    }

    /// <summary>Runs a build step; a non-zero exit or a hang fails with the lines that name an error.</summary>
    private static void Run(ProcessStartInfo start)
    {
        start.UseShellExecute = false;
        start.CreateNoWindow = true;
        start.RedirectStandardOutput = true;
        start.RedirectStandardError = true;
        using var process = Process.Start(start) ?? throw new InvalidOperationException("could not start " + start.FileName);
        var output = process.StandardOutput.ReadToEndAsync();
        var errors = process.StandardError.ReadToEndAsync();
        if (!process.WaitForExit(BuildLimit))
        {
            process.Kill(entireProcessTree: true);
            throw BuildTimeout(start.FileName);
        }

        if (process.ExitCode != 0)
        {
            throw BuildFailure(start.FileName, process.ExitCode, (output.Result + "\n" + errors.Result).Split('\n'));
        }
    }

    private static TimeoutException BuildTimeout(string fileName) =>
        new($"{Path.GetFileName(fileName)} did not finish in {BuildLimit.TotalMinutes} minutes");

    private static InvalidOperationException BuildFailure(string fileName, int exitCode, IEnumerable<string> output)
    {
        var lines = output.Select(line => line.Trim()).Where(line => line.Length != 0).ToArray();
        var telling = lines.Where(l => Regex.IsMatch(l, "error|overflow|not found|missing", RegexOptions.IgnoreCase)).Take(5).ToArray();
        return new InvalidOperationException($"{Path.GetFileName(fileName)} exit {exitCode}: " +
            string.Join(" | ", telling.Length > 0 ? telling : lines.TakeLast(5)));
    }

    private static void Write(string folder, IReadOnlyList<Result> results)
    {
        File.WriteAllText(Path.Combine(folder, "projects.json"),
            JsonSerializer.Serialize(results, new JsonSerializerOptions { WriteIndented = true }));
        var suite = new XElement("testsuite",
            new XAttribute("name", "New Project templates"),
            new XAttribute("tests", results.Count),
            new XAttribute("failures", results.Count(r => r.Status == "failed")),
            new XAttribute("skipped", results.Count(r => r.Status == "skipped")),
            results.Select(r => new XElement("testcase",
                new XAttribute("classname", $"{r.Platform}.{r.Profile}"),
                new XAttribute("name", r.Template),
                new XAttribute("time", r.Seconds),
                r.Status == "failed" ? new XElement("failure", new XAttribute("message", Clean(r.Detail))) : null,
                r.Status == "skipped" ? new XElement("skipped", new XAttribute("message", Clean(r.Detail))) : null)));
        new XDocument(new XElement("testsuites", suite)).Save(Path.Combine(folder, "projects.junit.xml"));
        var text = new StringBuilder("# New Project templates\n\n| Platform | Profile | Template | Result | Build | Start | Size | Startup frames/s | Detail |\n|---|---|---|---|---|---|---|---|---|\n");
        foreach (var r in results.OrderBy(r => r.Status == "failed" ? 0 : r.Status == "skipped" ? 1 : 2))
            text.Append(FormattableString.Invariant(
                $"| {r.Platform} | {r.Profile} | {r.Template} | {r.Status} | {r.Evidence.Build} | {r.Evidence.Start} | {r.Evidence.Size ?? "not tried"} | {r.Evidence.StartupFramesPerSecond} | {Clean(r.Detail).Replace("|", "/")} |\n"));
        File.WriteAllText(Path.Combine(folder, "projects.md"), text.ToString());

        static string Clean(string value) =>
            new(value.Replace('\n', ' ').Replace('\r', ' ').Where(c => c >= ' ').ToArray());
    }
}
