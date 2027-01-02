namespace ClassicMacIde.Core.Sound;

/// <summary>
/// Builds the music tutorial project: a sound project (<see cref="SidTrackerProject"/>) that plays one of the bundled
/// songs and shows it as a tracker on the machine's screen - eight SIDs on the Commodore 64 Ultimate, three voices on a
/// C64 or a C128 (40 or 80 columns). The steps are in <c>docs/sound-tutorial.md</c>.
/// </summary>
public static class SoundTutorialProject
{
    public const string PlatformId = Profiles.PlatformFamily.UltimateId;
    public const string TemplateId = SidTrackerProject.TemplateId;

    /// <summary>The songs of the tutorial: example id, short file name and menu title. The first one is the default.</summary>
    public static IReadOnlyList<(string Id, string Short, string Title)> Songs { get; } =
    [
        ("grieg-mountain-king", "grieg", "In the Hall of the Mountain King (Grieg, public domain)"),
        ("bach-wtk1-prelude1", "bach", "Prelude No. 1 in C (Bach, public domain)"),
        ("neon-horizon", "neon-horizon", "Neon Horizon (original, rhythmic, several themes)"),
    ];

    /// <summary>The original synthesizer songs a project can be created with as well.</summary>
    public static IReadOnlyList<(string Id, string Short, string Title)> OriginalSongs { get; } =
        [.. Sound.Songs.SynthSongs.All.Select(s => (s.Id, s.Id, s.Title + (s.Melody is null ? " (original, " : " (traditional, ") + s.Character.Split(':')[0] + ")"))];

    /// <summary>The song a new tracker project plays when none is chosen.</summary>
    public const string DefaultSong = "neon-horizon";

    /// <summary>Whether a wizard template is a tracker project, which takes a choice of song.</summary>
    public static bool IsTrackerTemplate(string? templateId) =>
        templateId == SidTrackerProject.TemplateId || templateId == ModTrackerProject.TemplateId || templateId == DosTrackerProject.TemplateId;

    /// <summary>The short file name of a song of either list.</summary>
    public static string ShortNameOf(string tuneId) => Songs.Concat(OriginalSongs).Single(s => s.Id == tuneId).Short;

    /// <summary>The song of <paramref name="example"/> imported onto the SID and arranged over 8 SIDs with the effect voices kept free.</summary>
    public static SoundProject Arrange(SoundExample example, int? tracks = null)
    {
        if (example.Kind == SoundExampleKind.Song) { return SoundExamples.Import(example, "sid6581", 8).Project; }
        var project = SoundExamples.Import(example, "sid6581").Project;
        project.SidCount = 8;
        project.ReserveEffectVoices = true;
        MusicArranger.Arrange(project, tracks ?? Math.Min(VoiceBudgets.For("sid6581", 8).TuneTracks, MusicArranger.MaxTracks));
        return project;
    }
}
