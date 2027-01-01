using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Platforms.Audio;

/// <summary>Looks up platform sound data for the sound editors and playback advisor.</summary>
internal static class PlatformAudio
{
    internal static PlatformSoundProfile? Find(string platformId) => RetroPlatformCatalog.FindBuiltIn(platformId)?.SoundProfile;

    internal static bool ShowsEditorWithoutExports(string platformId) =>
        RetroPlatformCatalog.FindBuiltIn(platformId)?.SoundEditorWithoutExports == true;

    internal static string? DisplayName(string platformId) =>
        RetroPlatformCatalog.FindBuiltIn(platformId)?.SoundDisplayName;
}
