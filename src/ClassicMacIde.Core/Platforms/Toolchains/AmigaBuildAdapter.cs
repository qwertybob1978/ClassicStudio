using ClassicMacIde.Core.Platforms.Source;

namespace ClassicMacIde.Core.Platforms.Toolchains;

internal static class AmigaBuildAdapter
{
    private const string MissingCompiler =
        "amiga-gcc in WSL (run .local-tools/amiga-build.sh to build it into ~/amiga/opt)";

    public static string ProgramPath(string buildDirectory, string projectName) =>
        Path.Combine(buildDirectory, SourceBuildPlan.ProgramNameFor(projectName).ToLowerInvariant());

    public static string PanelsFloppyPath(string buildDirectory, string projectName) =>
        ProgramPath(buildDirectory, projectName) + ".adf";

    public static GccBuildCommands Plan(AmigaGccToolchain? compiler, string projectName, string profileId, string projectDirectory,
        string repositoryRoot, IReadOnlyList<string> sources, bool graphics, bool fps, bool blitterTiles,
        bool usesLvgl, bool hasLvglBuildScript)
    {
        var program = ProgramPath(Path.Combine(projectDirectory, "build"), projectName);
        if (compiler is null)
        {
            return new(program, [], [], [MissingCompiler]);
        }

        var command = usesLvgl && hasLvglBuildScript
            ? compiler.CreateLvglBuild(AmigaGccToolchain.LvglRuntimeDirectory(repositoryRoot), projectDirectory, program,
                kickstart13: profileId == AmigaWorkbench.A500)
            : compiler.CreateBuild(sources, program, projectDirectory, graphics,
                kickstart13: !AmigaGraphics.MachineForProfile(profileId).BootsFromFolder, fps, blitterTiles: graphics && blitterTiles);
        return new(program, [command], [], []);
    }

    public static (GccBuildCommands Commands, string Runner, string? CompiledProgramPath) PlanPanels(
        AmigaGccToolchain? compiler, string projectName, string projectDirectory, string repositoryRoot, bool hasPlayersDirectory)
    {
        var buildDirectory = Path.Combine(projectDirectory, "build");
        var floppy = PanelsFloppyPath(buildDirectory, projectName);
        if (compiler is null)
        {
            return (new(floppy, [], [], [MissingCompiler]), "amiga", null);
        }

        var objects = Path.Combine(buildDirectory, "panels");
        var script = Path.Combine(repositoryRoot, "platforms", "amiga", "panels", "build.sh");
        var players = Path.Combine(projectDirectory, "src", Sound.DosPanelsMusic.SourceSubfolder);
        var environment = hasPlayersDirectory ? $"export PLAYERS={WslShell.Path(players)} && " : "";
        var command = new ToolCommand("wsl.exe",
            ["-e", "bash", "-lc",
                $"{environment}export AMIGA_GCC_PREFIX={compiler.WslPrefix} && mkdir -p {WslShell.Path(objects)} && " +
                $"bash {WslShell.Path(script)} {WslShell.Path(objects)}"],
            repositoryRoot);
        return (new(floppy, [command], [], []), "amiga", Path.Combine(objects, "Panels"));
    }
}
