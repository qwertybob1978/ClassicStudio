using ClassicMacIde.Core.Sound;

namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>
/// The two Wimp programs of the Acorn platforms that match tools of MS-DOS Panels: the music program (Tracker and Tune
/// Deck views of one player, with a playlist) and the RetroLink agent. The music program plays the project's songs from
/// <c>assets/sound/</c>, which the build puts in the application's <c>Songs</c> folder.
/// </summary>
public static class RiscOsWimpApps
{
    public const string MusicTemplateId = "wimp-music" + DesktopEditions.Suffix;
    public const string RetroLinkTemplateId = "wimp-retrolink" + DesktopEditions.Suffix;

    /// <summary>The songs the program lists (SONGS_MAX in wimp_songs.h).</summary>
    public const int MaxSongs = 32;

    /// <summary>The source file that marks a music project.</summary>
    private const string PlaylistFile = "wimp_songs.c";

    public static bool Handles(string templateId) => templateId is MusicTemplateId or RetroLinkTemplateId;

    internal static IReadOnlyList<RetroProjectTemplate> Templates(string platformId) => AcornComputers.Includes(platformId)
        ? [
            new(MusicTemplateId, "Tracker and Tune Deck (Wimp desktop)",
                "A music player for the desktop: a playlist of the project's songs, position and volume, and a Tracker view of the pattern that is playing. " +
                "The songs marked (CXN) are by CityXen (CXN).",
                RetroSoftwareType.Desktop),
            new(RetroLinkTemplateId, "RetroLink agent (Wimp desktop)",
                "The IDE's serial link in a window: file transfer, memory of the program's own slot and console lines (not tested on a serial line).",
                RetroSoftwareType.Desktop),
        ]
        : [];

    /// <summary>The sources of one of the two programs.</summary>
    public static IReadOnlyDictionary<string, string> SourceFiles(string platformId, string templateId)
    {
        var files = new Dictionary<string, string>();
        if (templateId == MusicTemplateId)
        {
            files["main.c"] = Read("wimp_music.c");
            foreach (var name in new[] { "riscos_tune.h", "riscos_tune.c", "wimp_songs.h", PlaylistFile, "song_data.h" })
            {
                files[name] = Read(name);
            }

            // The DOS tracker's sequencer, unchanged; its header loses the DOS includes and the far pointers.
            files["dosplayer.c"] = SoundTrackerExporters.Resource("dosplayer.c");
            files["dosaudio.h"] = SoundTrackerExporters.Resource("dosaudio.h")
                .Replace("#include <conio.h>", "#define __far            /* one flat address space */", StringComparison.Ordinal)
                .Replace("#include <dos.h>", "", StringComparison.Ordinal);
        }
        else if (templateId == RetroLinkTemplateId)
        {
            files["main.c"] = Read("wimp_retrolink.c");
            foreach (var name in new[] { "riscos_serial.h", "riscos_serial.c", "retrolink.h", "retrolink.c" })
            {
                files[name] = Read(name);
            }
        }
        else
        {
            throw new ArgumentException($"'{templateId}' is not a Wimp program of this module.", nameof(templateId));
        }

        DesktopEditions.AddLibrary(platformId, files);
        return files;
    }

    public static bool IsMusicProject(string sourceDirectory) => File.Exists(Path.Combine(sourceDirectory, PlaylistFile));

    /// <summary>Writes the bundled songs into <c>assets/sound/</c> of a music project that has none. Returns their names.</summary>
    public static IReadOnlyList<string> Refresh(string projectDirectory, string sourceFolder)
    {
        if (!IsMusicProject(Path.Combine(projectDirectory, sourceFolder))) { return []; }

        var assets = Path.Combine(projectDirectory, GameWorkspace.AssetsFolder, "sound");
        Directory.CreateDirectory(assets);
        if (Directory.GetFiles(assets, "*" + SoundProject.Extension).Length > 0) { return []; }

        var written = new List<string>();
        foreach (var example in SoundExamples.All.Take(MaxSongs))
        {
            DosPanelsMusic.Song(example).Save(Path.Combine(assets, example.Id + SoundProject.Extension));
            written.Add(example.Id + SoundProject.Extension);
        }

        return written;
    }

    /// <summary>
    /// The project's sound documents as <c>.CTS</c> songs without their samples (the RISC OS player does not play
    /// them), under names of at most eight letters and digits.
    /// </summary>
    public static IReadOnlyList<(string Name, byte[] Data)> SongFiles(string projectDirectory)
    {
        var assets = Path.Combine(projectDirectory, GameWorkspace.AssetsFolder, "sound");
        if (!Directory.Exists(assets)) { return []; }

        var names = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        return Directory.GetFiles(assets, "*" + SoundProject.Extension).Order(StringComparer.OrdinalIgnoreCase).Take(MaxSongs)
            .Select(path => (
                Path.GetFileNameWithoutExtension(DosPanelsMusic.FileNameOf(Path.GetFileNameWithoutExtension(path), names)),
                DosTrackerProject.SongFileOf(SoundProject.Load(path), samples: false)))
            .ToArray();
    }

    private static string Read(string name)
    {
        using var stream = typeof(RiscOsWimpApps).Assembly.GetManifestResourceStream(
            (name.StartsWith("retrolink.", StringComparison.Ordinal) ? "ClassicMacIde.RetroLink." : "ClassicMacIde.WimpApps.") + name)
            ?? throw new InvalidOperationException($"The embedded RISC OS source '{name}' is missing.");
        using var reader = new StreamReader(stream);
        return reader.ReadToEnd();
    }
}
