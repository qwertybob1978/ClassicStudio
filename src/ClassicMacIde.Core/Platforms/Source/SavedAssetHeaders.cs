using ClassicMacIde.Core.Sound;

namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>
/// What a save in the IDE does after the editor documents are on disk: it rewrites the headers the game compiles from
/// them, so a build outside the IDE sees the edit too. Save Project and every editor's own Save button go through here.
/// Only headers that a project already has are written, by the exporters that own them.
/// </summary>
public static class SavedAssetHeaders
{
    /// <summary>Rewrites the headers made from <paramref name="savedAssets"/> (full paths of the saved documents).</summary>
    public static void Refresh(string project, string sourceFolder, string platformId, IEnumerable<string> savedAssets)
    {
        var saved = savedAssets.ToArray();
        if (saved.Length == 0) return;
        WorkshopGameAssets.Refresh(project, sourceFolder, platformId);
        RidgefallProject.Refresh(project, sourceFolder);
        if (saved.Any(path => DosTrackerProject.IsFontAsset(project, path)))
        {
            DosTrackerProject.Refresh(project, sourceFolder, platformId);
        }

        MarsProjectAssets.RefreshSaved(project, sourceFolder, saved);
        LevelProjectAssets.Refresh(project, sourceFolder, platformId);
        SplitScreenProject.Refresh(project, sourceFolder);
        // Atari 8-bit, Spectrum and VIC-20: art, tables, rules, map, sound and track; art outside the machine's limits is reported.
        ClassicGameAssets.Refresh(project, sourceFolder, platformId);
        ClassicGameAssets.RefreshSaved(project, sourceFolder, platformId, saved);
        PlainDataHeaders.Refresh(project, sourceFolder, saved);
    }
}
