using System.Collections.Concurrent;
using System.Security.Cryptography;
using System.Text;
using System.Text.Json;
using ClassicMacIde.Core.Basic;
using ClassicMacIde.Core.Platforms;
using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Profiles;
using ClassicMacIde.Core.Sound;

namespace ClassicMacIde.Core.Tests.Snapshots;

/// <summary>
/// A before and after check of the build plans, for a change that must not alter any build command. Plans name the
/// tools of this machine, so the record is not committed: <c>CMS_PLAN_SNAPSHOT</c> names a folder; a platform without
/// a record there is written, one with a record is compared. It runs one profile of each line of the project record.
/// The Macintosh and DOS C builds do not use <see cref="SourceBuildPlan"/> and are not covered.
/// </summary>
public class BuildPlanSnapshotTests
{
    public static IEnumerable<object[]> Platforms() => ProjectSnapshotTests.Platforms();

    [Theory]
    [MemberData(nameof(Platforms))]
    public void BuildPlansAreUnchanged(string platformId)
    {
        if (Environment.GetEnvironmentVariable("CMS_PLAN_SNAPSHOT") is not { Length: > 0 } folder) return;
        var root = RetroCompileTests.RepoRoot();
        var sample = File.ReadLines(Path.Combine(root, "tests", "ClassicMacIde.Core.Tests", "Snapshots", "projects", platformId + ".txt"))
            .Select(line => line.Split(' '))
            .Select(parts => (Template: parts[0], Profile: parts[2].Split(',')[0]))
            .ToList();

        var plans = new ConcurrentDictionary<string, string>();
        Parallel.ForEach(sample, new ParallelOptions { MaxDegreeOfParallelism = 8 },
            item => plans[$"{item.Template} {item.Profile}"] = Describe(platformId, item.Profile, item.Template, root));

        var actual = plans.OrderBy(plan => plan.Key, StringComparer.Ordinal)
            .Select(plan => $"## {plan.Key}\n{plan.Value}").ToList();
        var record = Path.Combine(folder, platformId + ".txt");
        if (!File.Exists(record))
        {
            Directory.CreateDirectory(folder);
            File.WriteAllText(record, string.Concat(actual));
            return;
        }

        var before = File.ReadAllText(record).Split("## ", StringSplitOptions.RemoveEmptyEntries).Select(block => "## " + block).ToHashSet();
        var changed = actual.Where(block => !before.Contains(block)).ToList();
        if (changed.Count > 0) File.WriteAllText(record + ".actual", string.Concat(actual));
        Assert.True(changed.Count == 0 && actual.Count == before.Count,
            $"{changed.Count} build plans of {platformId} changed ({before.Count} before, {actual.Count} now):\n{string.Join("", changed.Take(3))}");
    }

    private static string Describe(string platformId, string profileId, string templateId, string root)
    {
        var platform = (IDesignerPlatform)RetroPlatformCatalog.CreateDefault().All.First(p => p.Id == platformId);
        var profile = platform.TargetProfiles.FirstOrDefault(p => p.Id == profileId) ?? TargetProfileCatalog.Find(profileId)!;
        var work = Directory.CreateTempSubdirectory("cms-plan-");
        try
        {
            var file = Path.Combine(work.FullName, "Probe", "Probe.cmideproj");
            Directory.CreateDirectory(Path.GetDirectoryName(file)!);
            if (SoundTutorialProject.IsTrackerTemplate(templateId))
                file = SoundTutorialWorkspace.CreateAt(file, SoundTutorialProject.Songs[0].Id, profile.Id);
            else
                file = GameWorkspace.CreateProject(platform, templateId, profile, file);
            var directory = Path.GetDirectoryName(file)!;
            var basic = JsonDocument.Parse(File.ReadAllText(file)).RootElement.EnumerateObject().Any(property =>
                property.Name.Equals("language", StringComparison.OrdinalIgnoreCase) &&
                property.Value.GetString() == StudioProject.BasicLanguage);
            if (!basic && platformId is "mac" or "dos-x86") return "(another build path)\n";

            SourceBuildPlan plan;
            if (basic)
            {
                var result = BasicBuild.Create(platformId, profile.Id, "Probe", directory, root);
                if (result.Plan is null) return $"problem: {result.Problem}\n";
                plan = result.Plan;
            }
            else
            {
                plan = SourceBuildPlan.Create(platformId, profile.Id, "Probe", directory, root);
            }

            var text = new StringBuilder();
            foreach (var copy in plan.Copies) text.Append($"copy {copy.Source} -> {copy.Destination}\n");
            foreach (var content in plan.Files)
                text.Append($"file {content.Path} {Convert.ToHexString(SHA256.HashData(Encoding.UTF8.GetBytes(content.Content.Replace("\r", "").Replace(work.Name, "{work}"))))[..16]}\n");
            foreach (var step in plan.Steps)
            {
                text.Append($"step {step.FileName} [{string.Join("] [", step.Arguments)}] in {step.WorkingDirectory} < {step.StdinFile}\n");
                foreach (var (key, value) in (step.Environment ?? new Dictionary<string, string>()).OrderBy(pair => pair.Key, StringComparer.Ordinal))
                    text.Append($"  env {key}={value}\n");
            }

            text.Append($"program {plan.ProgramPath}\nrun {plan.RunPath}\nrunner {plan.RunnerPlatformId}\n")
                .Append($"system {plan.SystemDiskPath}\ncartridge {plan.CartridgePath}\npost {plan.PostSteps?.Count ?? 0}\n")
                .Append($"missing {string.Join(" | ", plan.Missing)}\n");

            // The project folder is new on every run; in a WSL script it appears with forward slashes.
            // The inherited search path differs from one shell to the next; only what a plan puts before it counts.
            var inherited = Environment.GetEnvironmentVariable("PATH")!.Replace('\\', '/');
            return text.ToString().Replace('\\', '/').Replace(inherited, "{PATH}").Replace(work.Name, "{work}");
        }
        catch (Exception error)
        {
            return $"error: {error.GetType().Name}\n";
        }
        finally
        {
            try { work.Delete(recursive: true); }
            catch (Exception error) when (error is IOException or UnauthorizedAccessException) { }
        }
    }
}
