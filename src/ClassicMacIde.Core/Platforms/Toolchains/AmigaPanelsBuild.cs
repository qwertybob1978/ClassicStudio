namespace ClassicMacIde.Core.Platforms.Toolchains;

public static class AmigaPanelsBuild
{
    /// <summary>The WSL step that runs <c>platforms/amiga/panels/build.sh</c>, which leaves <c>Panels</c> in the output folder.</summary>
    public static ToolCommand CreateBuild(AmigaGccToolchain compiler, string repositoryRoot, string outputDirectory,
        string? projectDirectory = null)
    {
        ArgumentNullException.ThrowIfNull(compiler);
        var script = Path.Combine(repositoryRoot, "platforms", "amiga", "panels", "build.sh");
        var players = projectDirectory is null ? null : Path.Combine(projectDirectory, "src", Sound.DosPanelsMusic.SourceSubfolder);
        var environment = players is not null && Directory.Exists(players) ? $"export PLAYERS={WslShell.Path(players)} && " : "";
        return new ToolCommand("wsl.exe",
            ["-e", "bash", "-lc",
                $"{environment}export AMIGA_GCC_PREFIX={compiler.WslPrefix} && mkdir -p {WslShell.Path(outputDirectory)} && " +
                $"bash {WslShell.Path(script)} {WslShell.Path(outputDirectory)}"],
            repositoryRoot);
    }
}
