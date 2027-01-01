using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Sound;

namespace ClassicMacIde.Core.Platforms.Source;

internal static class AmigaPanelsModule
{
    internal const string RunnerPlatformId = "amiga";

    internal static SourceModuleBuild Build { get; } = new(Plan, AllowsEmptySources: true);

    internal static DiskSupport Disk { get; } = new(
        AmigaMediaAdapter.Medium, ".adf", static (_, _, _, data) => data,
        "A bootable disk: insert the `.adf` as DF0: and reset.");

    private static ModuleBuildResult Plan(SourceBuildPlan.BuildRequest request, SourceBuildPlan.BuildActions actions)
    {
        var compiler = AmigaGccToolchain.Locate(request.Environment);
        var (commands, _, compiledProgram) = AmigaBuildAdapter.PlanPanels(compiler, request.Name, request.ProjectDirectory,
            request.RepositoryRoot, Directory.Exists(Path.Combine(request.SourceDirectory, DosPanelsMusic.SourceSubfolder)));
        commands.AddTo(actions);
        if (compiledProgram is not null)
        {
            actions.Post.Add(() => File.WriteAllBytes(commands.ProgramPath,
                CreateFloppy(File.ReadAllBytes(compiledProgram), request.ProjectDirectory)));
        }

        return new(commands.ProgramPath, RunnerPlatformId: RunnerPlatformId);
    }

    internal static byte[] CreateFloppy(byte[] program, string projectDirectory)
    {
        ArgumentNullException.ThrowIfNull(program);
        var settingsPath = Path.Combine(projectDirectory, AmigaPanelsPlatform.SettingsFile);
        var settings = File.Exists(settingsPath) ? File.ReadAllText(settingsPath) : null;
        var build = Path.Combine(projectDirectory, "build");
        var songs = DosPanelsMusic.IsMusicProject(Path.Combine(projectDirectory, "src")) && Directory.Exists(build)
            ? Directory.EnumerateFiles(build, "*.CTS").Select(static path => new FileInfo(path))
            : [];
        return AmigaMediaAdapter.CreatePanelsFloppy(program, settings, songs);
    }
}
