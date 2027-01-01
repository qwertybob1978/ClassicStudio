namespace ClassicMacIde.Core.Profiles;

/// <summary>Sound hardware and game-sound support supplied by a platform module.</summary>
public sealed record PlatformSoundProfile(
    string DisplayName, IReadOnlyList<string> ChipIds, string GameSoundChipId, bool ExportsGameSound)
{
    /// <summary>The names of the sound export formats, when more than the game sound can be exported.</summary>
    public IReadOnlyList<string>? ExportFormats { get; init; }

    internal bool ModTracker { get; init; }

    /// <summary>The emulator whose sound cards the platform can choose from.</summary>
    public string? CardEmulator { get; init; }

    /// <summary>A further emulator whose sound cards the platform can choose from.</summary>
    public string? SecondCardEmulator { get; init; }

    /// <summary>The platform builds the DOS tracker sound projects.</summary>
    public bool DosTracker { get; init; }

    /// <summary>The platform builds the SID tracker sound projects.</summary>
    public bool SidTracker { get; init; }

    /// <summary>The SIDs the tracker's program drives.</summary>
    public int Sids { get; init; } = 1;

    /// <summary>The SID counts the Music designer offers.</summary>
    public IReadOnlyList<int>? SidCounts { get; init; }

    /// <summary>The emulator arguments a recording of the tracker needs.</summary>
    public IReadOnlyList<string> RecordingArguments { get; init; } = [];
}
