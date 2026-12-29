namespace ClassicMacIde.Core.Profiles;

/// <summary>Sound hardware and game-sound support supplied by a platform module.</summary>
public sealed record PlatformSoundProfile(
    string DisplayName, IReadOnlyList<string> ChipIds, string GameSoundChipId, bool ExportsGameSound);
