using ClassicMacIde.Core.Platforms;
using ClassicMacIde.Core.Platforms.Toolchains;

namespace ClassicMacIde.Core.Tests.Snapshots;

public sealed class StandaloneStarterRawSnapshotTests
{
    [Fact]
    public void BbcStarterAndStagedFilesMatchRawRecord() => GeneratorRawRecord.Verify("bbc-starter", CaptureBbc);

    [Fact]
    public void MsxStarterAndStagedFilesMatchRawRecord() => GeneratorRawRecord.Verify("msx-starter", CaptureMsx);

    private static IEnumerable<string> CaptureMsx(string root)
    {
        var tool = Path.Combine(root, "fake-z88dk");
        Directory.CreateDirectory(Path.Combine(tool, "bin"));
        Directory.CreateDirectory(Path.Combine(tool, "lib", "config"));
        return Capture(root, "msx", "text-screen", "Z88DK_HOME", tool);
    }

    private static IEnumerable<string> CaptureBbc(string root)
    {
        var tool = Path.Combine(root, "fake-cc65");
        Directory.CreateDirectory(Path.Combine(tool, "bin"));
        File.WriteAllBytes(Path.Combine(tool, "bin", OperatingSystem.IsWindows() ? "cl65.exe" : "cl65"), []);
        return Capture(root, "bbc", "text-screen", "CC65_HOME", tool);
    }

    private static IEnumerable<string> Capture(string root, string platformId, string template, string toolVariable, string toolPath)
    {
        var platform = DesignerPlatforms.For(platformId);
        foreach (var profile in platform.TargetProfiles)
        {
            foreach (var name in new[] { "Hello", "Studio - Raw & Example" })
            {
                var prefix = profile.Id + "/" + name;
                var directory = Path.Combine(root, profile.Id, name);
                GameWorkspace.CreateProject(platform, template, profile, Path.Combine(directory, name + ".cmideproj"));
                var plan = SourceBuildPlan.Create(platformId, profile.Id, name, directory, root,
                    key => key == toolVariable ? toolPath : null);
                if (platformId == "bbc")
                {
                    Assert.Contains(plan.Files, file => Path.GetFileName(file.Path) == "bbc_crt0.s");
                    Assert.Contains(plan.Files, file => Path.GetFileName(file.Path) == "bbc.cfg");
                }

                // Stage only the renderer's files. Build commands and post-steps are never executed.
                foreach (var file in plan.Files)
                {
                    Directory.CreateDirectory(Path.GetDirectoryName(file.Path)!);
                    File.WriteAllText(file.Path, file.Content);
                }

                foreach (var line in GeneratorRawRecord.Files(directory, prefix))
                {
                    yield return line;
                }
            }
        }
    }
}
