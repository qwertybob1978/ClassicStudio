using ClassicMacIde.Core.Profiles;
using ClassicMacIde.Core.Sound;

namespace ClassicMacIde.Core.Platforms;

/// <summary>Creates a tracker tutorial workspace using the selected platform's project template.</summary>
public static class SoundTutorialWorkspace
{
    // Mountain King's long score over all 18 music voices is more than the C64's program memory holds.
    private const int GriegTracks = 15;

    /// <summary>
    /// Creates the project in <paramref name="directory"/> with <paramref name="tuneId"/> as the song the program plays, for the
    /// target profile <paramref name="profileId"/> (default: the Commodore 64 Ultimate), and returns the <c>.cmideproj</c> path.
    /// </summary>
    public static string Create(string directory, string tuneId = "grieg-mountain-king", string profileId = PlatformFamily.UltimateU64) =>
        CreateAt(Path.Combine(directory, new DirectoryInfo(directory).Name + ".cmideproj"), tuneId, profileId);

    /// <summary>As <see cref="Create"/>, for a project file path (the New Project wizard's).</summary>
    public static string CreateAt(string projectFilePath, string tuneId, string profileId)
    {
        var directory = Path.GetDirectoryName(Path.GetFullPath(projectFilePath))!;
        if (SoundTutorialProject.Songs.Concat(SoundTutorialProject.OriginalSongs).All(s => s.Id != tuneId)) { throw new ArgumentException("Unknown tutorial song: " + tuneId, nameof(tuneId)); }
        var platformId = profileId.StartsWith("c64u-", StringComparison.Ordinal) ? SoundTutorialProject.PlatformId
            : profileId.StartsWith("amiga-", StringComparison.Ordinal) ? "amiga"
            : profileId.StartsWith("dos-", StringComparison.Ordinal) ? "dos-x86" : PlatformFamily.C64Id;
        var amiga = ModTrackerProject.Supports(platformId);
        var dos = ClassicMacIde.Core.Sound.DosTrackerProject.Supports(platformId);
        var platform = DesignerPlatforms.For(platformId);
        var profile = platform.TargetProfiles.FirstOrDefault(p => p.Id == profileId)
            ?? throw new ArgumentException("Unknown tutorial machine: " + profileId, nameof(profileId));
        var soundFolder = Path.Combine(directory, "assets", "sound");
        var otherSongs = Path.Combine(directory, "docs", "songs");
        Directory.CreateDirectory(soundFolder);
        Directory.CreateDirectory(otherSongs);

        // The chosen song is the one the program plays. The IDE loads every asset of assets/ into its editors and the last one
        // wins, so the other songs live in docs/songs and are opened from the Project explorer.
        var suffix = dos ? "-dos" : amiga ? "-mod" : SidTrackerProject.SidCountFor(platformId) == 8 ? "-8sid" : "-3voice";
        foreach (var (id, shortName, _) in SoundTutorialProject.Songs.Concat(SoundTutorialProject.OriginalSongs.Where(s => s.Id == tuneId)))
        {
            var path = id == tuneId ? Path.Combine(soundFolder, SidTrackerProject.SongFile) : Path.Combine(otherSongs, shortName + suffix + ".cmsound");
            var example = SoundExamples.All.Single(e => e.Id == id);
            (dos ? DosTrackerProject.Arrange(example) : amiga ? ModTrackerProject.Arrange(example) : platformId == SoundTutorialProject.PlatformId && id == "grieg-mountain-king" ? SoundTutorialProject.Arrange(example, GriegTracks) : SidTrackerProject.Arrange(example, platformId)).Save(path);
        }

        var projectFile = GameWorkspace.CreateProject(platform, dos ? DosTrackerProject.TemplateId : amiga ? ModTrackerProject.TemplateId : SoundTutorialProject.TemplateId, profile, projectFilePath);

        var arrangement = dos ? "arranged over twelve tracks; a sound card with fewer voices plays the first ones"
            : amiga ? "arranged for the four Paula channels, as a ProTracker module"
            : suffix == "-8sid" ? "arranged over 8 SIDs (18 music voices, 6 voices kept free for effects)" : "arranged for the three voices of one SID";
        File.WriteAllText(Path.Combine(directory, "docs", "SOUND-TUTORIAL.md"),
            "# Music tutorial project\n\n" +
            "`assets/sound/song.cmsound` is the song the program plays: " + SoundTutorialProject.Songs.Concat(SoundTutorialProject.OriginalSongs).Single(s => s.Id == tuneId).Title + ",\n" +
            arrangement + ".\n" +
            "The other songs in `docs/songs` are arranged the same way (Grieg and Bach are public domain from the\n" +
            "Mutopia Project, Neon Horizon is an original CC0 piece). Nine more original songs open from the Sound tab's\n" +
            "Examples menu: open one, save it as assets/sound/song.cmsound and build.\n\n" +
            "Build and Run shows the tracker. Keys: SPACE pause, R restart, + and - order, " +
            (dos ? "cursor left/right more tracks, 1-9 0 [ ] mute a track, C choose the sound card, S choose the song, Q quit.\n"
                : amiga ? "1-4 mute a channel, S choose the song, Q quit.\n" : "cursor left/right other voices, 1-7 mute a voice, Q quit.\n") +
            "Edit the song in the Sound tab, save, and build again.\n" +
            "The full walk-through is `docs/sound-tutorial.md` in the ClassicStudio repository and in the Help menu.\n");
        return projectFile;
    }
}
