using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Platforms;

/// <summary>Which platforms show the Entities (waves, paths and AI) editor.</summary>
public static class EntityEditorVisibility
{
    private static readonly string[] Platforms = ["mac", "amiga", "atari-st", "archimedes"];

    public static bool IsVisible(string platformId) =>
        Source.SourceRetroPlatform.Find(PlatformFamily.Base(platformId))?.AssetOptions.EntityScreen is not null ||
        Source.DesignerModules.Assets(platformId).EntityScreen is not null ||
        Platforms.Contains(PlatformFamily.Base(platformId), StringComparer.Ordinal);
}
