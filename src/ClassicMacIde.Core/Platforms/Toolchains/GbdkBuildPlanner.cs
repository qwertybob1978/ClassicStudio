using ClassicMacIde.Core.Platforms.Source;

namespace ClassicMacIde.Core.Platforms.Toolchains;

internal sealed class GbdkBuildPlanner : ISourceBuildPlanner
{
    /// <summary>
    /// The build of a profile: the cartridge ROM, then the programmer images of its board profile in <c>build/eprom</c>.
    /// Returns the ROM path.
    /// </summary>
    public string Plan(
        string profileId, string name, IReadOnlyList<string> sources, string projectDirectory, string repositoryRoot,
        Func<string, string?>? environment, List<string> missing,
        List<BuildFile> files, List<ToolCommand> steps, List<Action> post)
    {
        var program = Path.Combine(projectDirectory, "build", name.ToLowerInvariant() + (GameBoy.IsColor(profileId) ? ".gbc" : ".gb"));
        if (GbdkToolchain.Locate(repositoryRoot, environment) is not { } gbdk)
        {
            missing.Add("GBDK-2020 (extract it to .local-tools/gbdk or set GBDK_HOME)");
            return program;
        }

        var banked = sources.Any(path => File.ReadAllText(path).Contains("#pragma bank", StringComparison.Ordinal));
        var game = sources.Any(path => Path.GetFileName(path) == "retro_gb.c");
        steps.Add(gbdk.CreateBuild(sources, program, projectDirectory, GameBoy.CartridgeTitle(name), GameBoy.IsColor(profileId), banked, game));
        post.Add(() => GameBoyCartridge.ExportEprom(program, Path.Combine(projectDirectory, "build", "eprom")));
        return program;
    }
}
