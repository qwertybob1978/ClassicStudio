using ClassicMacIde.Core.Platforms.Source;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Platforms.Emulators;

/// <summary>
/// Runs a cartridge in its platform's libretro core inside RetroArch.
/// </summary>
public sealed class RetroArchRunner : IEmulatorRunner
{
    private readonly RetroArchCore _core;

    public const string CoreFile = Lynx.EmulatorCoreFile;

    /// <summary>Creates a runner for the Handy core.</summary>
    public RetroArchRunner() : this(Lynx.EmulatorCore) { }

    internal RetroArchRunner(RetroArchCore core) => _core = core;

    public string Id => _core.Id;

    public string DisplayName => _core.DisplayName;

    public string PlatformId => _core.PlatformId;

    /// <summary>The Handy core beside a RetroArch program.</summary>
    public static string CorePath(string executable) => CorePath(executable, CoreFile);

    private static string CorePath(string executable, string coreFile) =>
        Path.Combine(Path.GetDirectoryName(executable) ?? ".", "cores", coreFile);

    public string? Locate(string repositoryRoot, Func<string, string?>? environment = null)
    {
        environment ??= ToolDirectories.Environment;
        return new[] { environment("RETROARCH"), Path.Combine(repositoryRoot, ".local-tools", "retroarch", "retroarch.exe") }
            .FirstOrDefault(candidate => !string.IsNullOrWhiteSpace(candidate) && File.Exists(candidate) && File.Exists(CorePath(candidate, _core.CoreFile)));
    }

    public bool Supports(TargetProfile profile) => profile.PlatformId == PlatformId;

    public EmulatorLaunch CreateLaunch(string executable, EmulatorRunRequest request) =>
        new(executable, ["-L", CorePath(executable, _core.CoreFile), request.ProgramPath], request.ProjectDirectory);
}
