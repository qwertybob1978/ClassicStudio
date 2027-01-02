using ClassicMacIde.Core.Platforms.Dos;
using ClassicMacIde.Core.Sound;

namespace ClassicMacIde.Core.Platforms.Toolchains;

/// <summary>The build of an MS-DOS Panels project, which its PowerShell script does.</summary>
internal static class WatcomDesktopBuild
{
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
}
