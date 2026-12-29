using ClassicMacIde.Core.Platforms.Source;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Platforms.Emulators;

/// <summary>
/// SameBoy (MIT). It comes with its own free boot ROMs, so no Nintendo files are needed. On its first start it asks
/// whether to take over the .gb file association; answer as you like, it asks once.
/// </summary>
public sealed class SameBoyRunner : IEmulatorRunner
{
    public string Id => GameBoy.EmulatorId;

    public string DisplayName => GameBoy.EmulatorName;

    public string PlatformId => GameBoy.Id;

    public string? Locate(string repositoryRoot, Func<string, string?>? environment = null)
    {
        environment ??= ToolDirectories.Environment;
        return new[] { environment(GameBoy.EmulatorEnvironment), Path.Combine(repositoryRoot, ".local-tools", GameBoy.EmulatorId, GameBoy.EmulatorExecutable) }
            .FirstOrDefault(candidate => !string.IsNullOrWhiteSpace(candidate) && File.Exists(candidate));
    }

    public bool Supports(TargetProfile profile) => profile.PlatformId == PlatformId;

    public EmulatorLaunch CreateLaunch(string executable, EmulatorRunRequest request) =>
        new(executable, ["--model", GameBoy.EmulatorModel(request.Profile.Id), request.ProgramPath], request.ProjectDirectory);
}
