using ClassicMacIde.Core.Building;
using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Profiles;
using ClassicMacIde.Core.Sound;

namespace ClassicMacIde.Core.Platforms.Dos;

internal static class WatcomBuildAdapter
{
    internal static (ToolCommand? Command, IReadOnlyList<string> Missing, string? ExternalRunnerId) PlanIdeBuild(
        string projectDirectory, TargetProfile profile, DosToolchain tools, bool standalone, bool smokeTest, bool usePcem)
    {
        var missing = tools.GetMissing(requiresKernel: !standalone);
        if (missing.Count > 0)
        {
            return (null, missing, null);
        }

        var command = DosBuildCommands.CreateIdeCommand(projectDirectory, profile, tools, smokeTest, usePcem);
        var runner = SelectRunner(profile, usePcem);
        return (command, missing, smokeTest || runner == "dosbox-x" ? null : runner);
    }

    internal static string SelectRunner(TargetProfile profile, bool usePcem) =>
        profile.GraphicsBackendId == "compaq" ? "86box" : usePcem ? "pcem" : "dosbox-x";

    internal static string DesktopScriptPath(string repositoryRoot) =>
        Path.Combine(repositoryRoot, "platforms", "dos", "desktop", "build-desktop.ps1");

    // The script builds the programs selected in apps.cfg, including projects with no local C sources.
    internal static SourceBuildPlan PlanDesktopBuild(string profileId, string projectDirectory, string buildDirectory,
        string scriptPath, DosToolchain tools, bool scriptExists)
    {
        var missing = tools.GetMissing(requiresKernel: true).ToList();
        if (!scriptExists)
        {
            missing.Add("the DOS desktop runtime (platforms/dos/desktop)");
        }

        var steps = new List<ToolCommand>();
        if (missing.Count == 0)
        {
            string[] processor = profileId == DosDesktopRetroPlatform.ProtectedProfileId ? ["-Cpu", "386"] : [];
            steps.Add(new ToolCommand("powershell.exe",
                ["-NoProfile", "-ExecutionPolicy", "Bypass", "-File", scriptPath, "-ProjectDirectory", projectDirectory,
                    "-Display", profileId == DosDesktopRetroPlatform.CgaProfileId ? "cga640" : "hercules", .. processor],
                projectDirectory,
                new Dictionary<string, string> { ["WATCOM"] = tools.WatcomDirectory!, ["FREERTOS_KERNEL"] = tools.KernelDirectory! }));
        }

        return new SourceBuildPlan([], [], steps, Path.Combine(buildDirectory, DosPanelsMusic.ProgramName),
            "dos-x86", missing, PostSteps: []);
    }

    internal static NativePreviewRequest CreateNativePreviewRequest(string projectDirectory, string runtimeDirectory,
        string localAppData, TargetProfile profile, string gccPath) =>
        new(projectDirectory, runtimeDirectory, Path.Combine(Path.GetDirectoryName(runtimeDirectory)!, "preview"),
            Path.Combine(localAppData, "ClassicStudio", "native-preview"), profile.ScreenWidth, profile.ScreenHeight, gccPath);
}
