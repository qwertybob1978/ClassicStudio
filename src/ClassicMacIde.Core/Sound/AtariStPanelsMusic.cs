using ClassicMacIde.Core.Platforms.Source;

namespace ClassicMacIde.Core.Sound;

/// <summary>
/// The songs of an Atari ST project with the Tracker and Tune Deck windows. They are ordinary sound documents in
/// <c>assets/sound/</c>, which the Sound editor changes; every build exports each to a <c>.CTS</c> file (the DOS
/// tracker's format, without samples) beside the program, where the two windows find them.
/// </summary>
public static class AtariStPanelsMusic
{
    /// <summary>The songs the two windows list (MUSIC_MAX_SONGS in st_music.h).</summary>
    public const int MaxSongs = 32;

    private const string ChipId = "ay8910";

    /// <summary>
    /// The tracks a bundled arrangement keeps: the lead, the bass, the percussion and one more. The chip has three channels,
    /// and every further track costs the 8 MHz processor time that the windows need.
    /// </summary>
    public const int ArrangedTracks = 4;

    public static bool IsMusicProject(string sourceDirectory) =>
        File.Exists(Path.Combine(sourceDirectory, "st_music.c")) && File.Exists(Path.Combine(sourceDirectory, "sequencer.c"));

    /// <summary>
    /// A bundled example as the song of a new project, arranged for the YM2149 where the source has no arrangement of its
    /// own for it: named by its title, with the credit its licence asks for.
    /// </summary>
    public static SoundProject Song(SoundExample example)
    {
        var song = SoundExamples.Import(example, ChipId).Project;
        if (song.ChannelCount > ArrangedTracks)
        {
            foreach (var pattern in song.Patterns.Where(p => p.Channels.Count > ArrangedTracks))
            {
                pattern.Channels.RemoveRange(ArrangedTracks, pattern.Channels.Count - ArrangedTracks);
            }

            song.ChannelCount = ArrangedTracks;
        }

        song.Name = example.Licence.Contains("credit", StringComparison.OrdinalIgnoreCase) ? example.Title + " (CXN)" : example.Title;
        return song;
    }

    /// <summary>
    /// Writes every bundled song into <c>assets/sound/</c> when the project has none, then exports each sound document to
    /// <c>build/&lt;NAME&gt;.CTS</c> and removes the <c>.CTS</c> files of songs that are gone. Returns the changed files.
    /// </summary>
    public static IReadOnlyList<string> Refresh(string projectDirectory, string sourceFolder)
    {
        if (!IsMusicProject(Path.Combine(projectDirectory, sourceFolder))) { return []; }

        var assets = Path.Combine(projectDirectory, "assets", "sound");
        Directory.CreateDirectory(assets);
        var written = new List<string>();
        if (Directory.GetFiles(assets, "*" + SoundProject.Extension).Length == 0)
        {
            foreach (var example in SoundExamples.All.Take(MaxSongs))
            {
                Song(example).Save(Path.Combine(assets, example.Id + SoundProject.Extension));
                written.Add(example.Id + SoundProject.Extension);
            }
        }

        var build = Path.Combine(projectDirectory, "build");
        Directory.CreateDirectory(build);
        var names = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        foreach (var path in Directory.GetFiles(assets, "*" + SoundProject.Extension).Order(StringComparer.OrdinalIgnoreCase).Take(MaxSongs))
        {
            var name = DosPanelsMusic.FileNameOf(Path.GetFileNameWithoutExtension(path), names);
            var data = DosTrackerProject.SongFileOf(SoundProject.Load(path), samples: false);
            var target = Path.Combine(build, name);
            if (File.Exists(target) && File.ReadAllBytes(target).AsSpan().SequenceEqual(data)) { continue; }
            File.WriteAllBytes(target, data);
            written.Add(name);
        }

        foreach (var stale in Directory.GetFiles(build, "*.CTS").Where(file => !names.Contains(Path.GetFileName(file))))
        {
            File.Delete(stale);
        }

        return written;
    }

    /// <summary>The <c>.CTS</c> songs beside a built program, for its floppy image.</summary>
    public static IEnumerable<(string Name, byte[] Data)> SongFilesBeside(string programPath) =>
        Directory.GetFiles(Path.GetDirectoryName(Path.GetFullPath(programPath))!, "*.CTS")
            .Order(StringComparer.OrdinalIgnoreCase)
            .Select(path => (Path.GetFileName(path).ToUpperInvariant(), File.ReadAllBytes(path)));
}
