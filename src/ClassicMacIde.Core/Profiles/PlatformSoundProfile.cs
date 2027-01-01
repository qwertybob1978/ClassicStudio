namespace ClassicMacIde.Core.Profiles;

/// <summary>Sound hardware and game-sound support supplied by a platform module.</summary>
public sealed record PlatformSoundProfile(
    string DisplayName, IReadOnlyList<string> ChipIds, string GameSoundChipId, bool ExportsGameSound)
{
    /// <summary>The names of the sound export formats, when more than the game sound can be exported.</summary>
    public IReadOnlyList<string>? ExportFormats { get; init; }

    /// <summary>The emulator whose sound cards the platform can choose from.</summary>
    public string? CardEmulator { get; init; }
}
