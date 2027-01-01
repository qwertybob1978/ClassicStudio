using ClassicMacIde.Core.Platforms.Dos;
using ClassicMacIde.Core.Platforms.Toolchains;

namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>The hooks of MS-DOS Panels (<see cref="DosDesktopRetroPlatform"/>).</summary>
internal static class DosDesktopModule
{
    // The desktop lists its programs in apps.cfg.
    internal static SourceModuleBuild Build { get; } = new(Plan, AllowsEmptySources: true);

    internal static DiskSupport Disk { get; } = DosMedia.Create((output, _) => Path.Combine(output, Sound.DosPanelsMusic.ProgramName));

    internal static DesignerModule Create() => new(DosDesktopRetroPlatform.PlatformId)
    {
        ChoosesDosEmulator = true,
    };

    private static ModuleBuildResult Plan(SourceBuildPlan.BuildRequest request, SourceBuildPlan.BuildActions actions)
    {
        var script = WatcomDesktopBuild.DesktopScriptPath(request.RepositoryRoot);
        var tools = DosToolchain.Locate([request.RepositoryRoot], request.Environment);
        var plan = WatcomDesktopBuild.PlanDesktopBuild(request.ProfileId, request.ProjectDirectory, request.BuildDirectory,
            script, tools, File.Exists(script));
        actions.Missing.AddRange(plan.Missing);
        actions.Steps.AddRange(plan.Steps);
        return new(plan.ProgramPath, RunnerPlatformId: plan.RunnerPlatformId);
    }
}
