namespace ClassicMacIde.Core.Platforms.Toolchains;

/// <summary>Plans the toolchain-specific build steps and returns the program path.</summary>
public interface ISourceBuildPlanner
{
    string Plan(
        string profileId, string name, IReadOnlyList<string> sources, string projectDirectory, string repositoryRoot,
        Func<string, string?>? environment, List<string> missing, List<ToolCommand> steps, List<Action> post);
}
