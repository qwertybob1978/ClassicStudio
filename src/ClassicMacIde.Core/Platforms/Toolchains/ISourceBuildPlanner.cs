namespace ClassicMacIde.Core.Platforms.Toolchains;

/// <summary>Contributes generated files and build steps and returns the program path.</summary>
public interface ISourceBuildPlanner
{
    string Plan(
        string profileId, string name, IReadOnlyList<string> sources, string projectDirectory, string repositoryRoot,
        Func<string, string?>? environment, List<string> missing, List<BuildFile> files, List<ToolCommand> steps, List<Action> post);
}
