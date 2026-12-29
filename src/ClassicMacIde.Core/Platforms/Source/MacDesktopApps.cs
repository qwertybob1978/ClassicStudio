using System.Globalization;
using System.Text;
using ClassicMacIde.Core.Profiles;
using ClassicMacIde.Core.Sound;

namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>
/// The Macintosh's windowed desktop applications that MS-DOS Panels and Amiga Panels have as windows of their desktops:
/// the Tracker and Tune Deck (one application, two windows) and RetroLink. Their C sources are in
/// <c>platforms/mac/apps</c>; the sequencer and the song loader are the DOS tracker's own. The songs are ordinary sound
/// documents in <c>assets/sound/</c>, which every build writes into the application's resources (<c>src/songs.r</c>,
/// type <c>'CtsS'</c>).
/// </summary>
public static class MacDesktopApps
{
    public const string TuneDeckId = "tune-deck";
    public const string RetroLinkId = "retrolink";

    public const string TuneDeckBackend = "md_main.c";
    public const string RetroLinkBackend = "rl_mac.c";

    /// <summary>The resource file the build writes from the songs.</summary>
    public const string SongsResourceFile = "songs.r";

    private static readonly string[] TuneDeckSources =
        [TuneDeckBackend, "mac_music.c", "mac_music.h", "mac_songio.c", "mac_songio.h", "md_art.c", "md_art.h",
         "mac_compat.h", "conio.h", "dos.h", "tunedeck.r"];

    public static IReadOnlyList<RetroProjectTemplate> Templates() =>
    [
        new(TuneDeckId, "Tracker and Tune Deck",
            "A music player and tracker in two windows: a cassette deck with a playlist of the songs in assets/sound, and " +
            "the playing pattern with level meters. Black and white on compact Macs, colour on colour Macs.",
            RetroSoftwareType.Desktop),
        new(RetroLinkId, "RetroLink",
            "The IDE's serial link in a window: the Macintosh receives files and lets the IDE read and write memory over " +
            "the modem or printer port. Not tested over a serial link.", RetroSoftwareType.Desktop),
    ];

    public static bool Handles(string templateId) => templateId is TuneDeckId or RetroLinkId;

    public static bool IsMusicProject(string sourceDirectory) =>
        File.Exists(Path.Combine(sourceDirectory, TuneDeckBackend));

    public static TemplateOutput Create(string templateId, string projectName, TargetProfile profile)
    {
        var files = new Dictionary<string, string>();
        if (templateId == RetroLinkId)
        {
            files[RetroLinkBackend] = Read(RetroLinkBackend);
            files["rl_mac.r"] = Read("rl_mac.r");
            files["retrolink.c"] = Read("retrolink.c");
            files["retrolink.h"] = Read("retrolink.h");
            return new(new StudioProject(projectName, profile.Id, "RetroLink", []), files);
        }

        foreach (var name in TuneDeckSources) { files[name] = Read(name); }
        files["dosaudio.h"] = SoundTrackerExporters.Resource("dosaudio.h");
        // Not the DOS names: a src/dosplayer.c would make the workspace a DOS tracker project.
        files["md_sequencer.c"] = SoundTrackerExporters.Resource(DosTrackerProject.PlayerFile);
        files["md_songfile.c"] = SoundTrackerExporters.Resource("dossongs.c");
        files["song_data.c"] = Read("song_data.c");
        files["song_data.h"] = Read("song_data.h");
        return new(new StudioProject(projectName, profile.Id, "Tune Deck", []), files);
    }

    /// <summary>
    /// Writes the songs (when the project has none, the bundled ones first) and the <c>CMakeLists.txt</c> of a project
    /// made by <see cref="Create"/>. Returns the names of the files that changed.
    /// </summary>
    public static IReadOnlyList<string> WriteBuild(string sourceDirectory, string appName, string backend)
    {
        var written = new List<string>();
        string content;
        if (backend == RetroLinkBackend)
        {
            content = $$"""
                cmake_minimum_required(VERSION 3.13)
                project({{appName}} C)
                add_application({{appName}} rl_mac.c retrolink.c rl_mac.r)
                target_include_directories({{appName}} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
                set_target_properties({{appName}} PROPERTIES
                    COMPILE_OPTIONS -ffunction-sections
                    LINK_FLAGS "-Wl,-gc-sections -Wl,--mac-single"
                )

                """;
        }
        else
        {
            var project = Path.GetDirectoryName(Path.GetFullPath(sourceDirectory))!;
            var assets = Path.Combine(project, "assets", "sound");
            written.AddRange(DosPanelsMusic.EnsureSongs(assets));
            if (MacProjectSourceWriter.WriteIfChanged(Path.Combine(sourceDirectory, SongsResourceFile), SongsResource(assets)))
            {
                written.Add(SongsResourceFile);
            }

            content = $$"""
                cmake_minimum_required(VERSION 3.13)
                project({{appName}} C)
                add_application({{appName}} md_main.c mac_music.c mac_songio.c md_art.c md_sequencer.c md_songfile.c song_data.c
                    tunedeck.r songs.r)
                target_include_directories({{appName}} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
                target_compile_options({{appName}} PRIVATE -O2 -ffunction-sections -include mac_compat.h)
                # The DOS tracker's song loader reads the songs from the application's resources.
                set_source_files_properties(md_songfile.c PROPERTIES COMPILE_FLAGS "-include mac_songio.h")
                set_target_properties({{appName}} PROPERTIES
                    LINK_FLAGS "-Wl,-gc-sections -Wl,--mac-single"
                )

                """;
        }

        if (MacProjectSourceWriter.WriteIfChanged(Path.Combine(sourceDirectory, "CMakeLists.txt"), content))
        {
            written.Add("CMakeLists.txt");
        }

        return written;
    }

    /// <summary>Every sound document as a resource <c>'CtsS'</c> holding its <c>.CTS</c> song file.</summary>
    public static string SongsResource(string soundAssets)
    {
        var text = new StringBuilder("/* Generated from assets/sound at every build: the songs of the application. */\n");
        var id = 128;
        foreach (var path in Directory.GetFiles(soundAssets, "*" + SoundProject.Extension)
            .Order(StringComparer.OrdinalIgnoreCase).Take(DosPanelsMusic.MaxSongs))
        {
            var data = DosTrackerProject.SongFileOf(SoundProject.Load(path));
            text.Append(CultureInfo.InvariantCulture, $"\ndata 'CtsS' ({id++}, purgeable) {{\n");
            for (var at = 0; at < data.Length; at += 32)
            {
                text.Append("    $\"").Append(Convert.ToHexString(data, at, Math.Min(32, data.Length - at))).Append("\"\n");
            }

            text.Append("};\n");
        }

        return text.ToString();
    }

    private static string Read(string name)
    {
        using var stream = typeof(MacDesktopApps).Assembly.GetManifestResourceStream(
            (name.StartsWith("retrolink.", StringComparison.Ordinal) ? "ClassicMacIde.RetroLink." : name.StartsWith("song_data.", StringComparison.Ordinal) ? "ClassicMacIde.SongData." : "ClassicMacIde.MacApps.") + name)
            ?? throw new InvalidOperationException($"Missing Macintosh application resource '{name}'.");
        using var reader = new StreamReader(stream);
        return reader.ReadToEnd();
    }
}
