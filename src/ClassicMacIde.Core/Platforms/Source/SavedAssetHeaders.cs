using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Profiles;
using ClassicMacIde.Core.Sound;

namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>
/// What a save in the IDE does after the editor documents are on disk: it rewrites the headers the game compiles from
/// them, so a build outside the IDE sees the edit too. Save Project and every editor's own Save button go through here.
/// Each exporter determines the generated files it owns.
/// </summary>
public static class SavedAssetHeaders
{
    /// <summary>Rewrites the headers made from <paramref name="savedAssets"/> (full paths of the saved documents).</summary>
    public static void Refresh(string project, string sourceFolder, string platformId, IEnumerable<string> savedAssets, string? hardwareId = null)
    {
        var saved = savedAssets.Select(Path.GetFullPath).ToHashSet(StringComparer.OrdinalIgnoreCase);
        if (saved.Count == 0)
        {
            return;
        }
        if (platformId == Dos.DosRetroPlatform.PlatformId && hardwareId is not null &&
            Dos.DosRetroPlatform.FindGamePalette(project, sourceFolder, hardwareId) is { } palette &&
            saved.Contains(Path.GetFullPath(palette)))
        {
            DosGraphicsSource.RefreshPalette(project, sourceFolder, updateBackend: false);
        }

        // A module with its own exporter (the handheld one) and an SGDK program: one exporter for everything, as a build does.
        if (RetroPlatformCatalog.FindBuiltIn(platformId) is SourceRetroPlatform module &&
            module.RefreshSavedSources(project, sourceFolder))
        {
            return;
        }

        // The games are exported for the same platform as a build exports them (see SourceRetroPlatform).
        var family = PlatformFamily.Base(platformId);
        WorkshopGameAssets.RefreshSaved(project, sourceFolder, RetroMachines.Includes(platformId) ? "cpm-z80" : family, saved);
        RidgefallProject.Refresh(project, sourceFolder);
        var songs = saved.Any(path => path.EndsWith(SoundProject.Extension, StringComparison.OrdinalIgnoreCase));
        if (songs || saved.Any(path => DosTrackerProject.IsFontAsset(project, path)))
        {
            DosTrackerProject.Refresh(project, sourceFolder, platformId);
        }

        // The music programs: their song data (SID, MOD) or the .CTS songs that go on their disks.
        if (songs)
        {
            SidTrackerProject.Refresh(project, sourceFolder, platformId);
            ModTrackerProject.Refresh(project, sourceFolder, platformId);
            DosPanelsMusic.Refresh(project, sourceFolder);
            SourceRetroPlatform.Find(platformId)?.RefreshSongs?.Invoke(project, sourceFolder);
            if (MacProjectSourceWriter.FindStandaloneBackend(Path.Combine(project, sourceFolder)) == MacDesktopApps.TuneDeckBackend)
            {
                var resource = Path.Combine(project, sourceFolder, MacDesktopApps.SongsResourceFile);
                MacProjectSourceWriter.WriteIfChanged(resource, MacDesktopApps.SongsResource(Path.Combine(project, "assets", "sound")));
            }
        }

        MarsProjectAssets.RefreshSaved(project, sourceFolder, saved);
        LevelProjectAssets.Refresh(project, sourceFolder, family);
        SplitScreenProject.Refresh(project, sourceFolder);
        // Atari 8-bit, Spectrum and VIC-20: art, tables, rules, map, sound and track; art outside the machine's limits is reported.
        ClassicGameAssets.Refresh(project, sourceFolder, platformId);
        ClassicGameAssets.RefreshSaved(project, sourceFolder, platformId, saved);
        PlainDataHeaders.Refresh(project, sourceFolder, saved);
        var names = saved.Select(path => Path.GetFileName(path)).ToHashSet(StringComparer.OrdinalIgnoreCase);
        if (RetroMachines.Find(platformId) is { } machine)
        {
            RetroMachineAssets.Refresh(project, sourceFolder, machine, names.Contains);
        }

        if (saved.Any(path => path.EndsWith(SpriteDataset.FileExtension, StringComparison.OrdinalIgnoreCase)))
        {
            MonoGameArt.Refresh(project, sourceFolder);
            MonoGameArt.RefreshHires(project, sourceFolder);
        }

        if (names.Overlaps([CraterProjectAssets.DataFile, CraterProjectAssets.LevelFile, CraterProjectAssets.ArtFile]))
        {
            CraterProjectAssets.Refresh(project, sourceFolder);
        }

        if (names.Overlaps([.. FordProjectAssets.Maps, FordProjectAssets.DataFile, FordProjectAssets.ArtFile]))
        {
            FordProjectAssets.Refresh(project, sourceFolder, platformId);
        }

        // The flight games: controls, meshes and art from their documents.
        FlightGameAssets.Refresh(project, sourceFolder, platformId);
    }
}
