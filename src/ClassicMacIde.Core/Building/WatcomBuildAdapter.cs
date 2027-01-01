using ClassicMacIde.Core.Platforms.Dos;
using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Building;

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

    internal static NativePreviewRequest CreateNativePreviewRequest(string projectDirectory, string runtimeDirectory,
        string localAppData, TargetProfile profile, string gccPath) =>
        new(projectDirectory, runtimeDirectory, Path.Combine(Path.GetDirectoryName(runtimeDirectory)!, "preview"),
            Path.Combine(localAppData, "ClassicStudio", "native-preview"), profile.ScreenWidth, profile.ScreenHeight, gccPath);
}
