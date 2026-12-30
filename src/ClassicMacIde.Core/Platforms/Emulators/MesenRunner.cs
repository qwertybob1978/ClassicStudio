using ClassicMacIde.Core.Platforms.Source;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Platforms.Emulators;

/// <summary>Mesen 2 (GPL v3): the NES, Master System and Game Gear emulator. A cartridge needs no firmware.</summary>
public sealed class MesenRunner : IEmulatorRunner
{
    internal const string EmulatorId = "mesen";
    private readonly IReadOnlyList<string> _platformIds;

    public MesenRunner(string platformId = Nes.Id) : this(new[] { platformId }) { }

    private MesenRunner(IReadOnlyList<string> platformIds) => _platformIds = platformIds;

    internal static MesenRunner CreateShared() => new([
        Nes.Id, Sega.SmsId, Sega.GameGearId,
        .. SourceRetroPlatform.Registered.Where(platform => platform.SharedEmulatorIds.Contains(EmulatorId))
            .Select(platform => platform.Id),
    ]);

    public string Id => EmulatorId;

    public string DisplayName => "Mesen";

    public string PlatformId => _platformIds[0];

    public bool ServesPlatform(string? platformId) => platformId is not null && _platformIds.Contains(platformId);

    public string? Locate(string repositoryRoot, Func<string, string?>? environment = null)
    {
        environment ??= ToolDirectories.Environment;
        return new[] { environment("MESEN"), Path.Combine(repositoryRoot, ".local-tools", "mesen", "Mesen.exe") }
            .FirstOrDefault(candidate => !string.IsNullOrWhiteSpace(candidate) && File.Exists(candidate));
    }

    public bool Supports(TargetProfile profile) => ServesPlatform(profile.PlatformId);

    // Mesen takes the cartridge as its only argument; window size and controllers are its own settings.
    public EmulatorLaunch CreateLaunch(string executable, EmulatorRunRequest request) =>
        new(executable, [request.ProgramPath], request.ProjectDirectory);
}
