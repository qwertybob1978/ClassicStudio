using ClassicMacIde.Core.Designer;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>
/// The Tracker, Tune Deck and RetroLink windows on the Atari ST's GEM desktop (<c>platforms/atari-st/panels</c>), the
/// counterpart of the music windows of MS-DOS and Amiga Panels. The project also gets the DOS tracker's sequencer and
/// song loader, the RetroLink agent core and stand-ins for the DOS headers. The layout needs 640 columns, so the
/// template is offered on the monochrome monitor's profiles. See docs/platforms/atari-st.md.
/// </summary>
public static class AtariStPanels
{
    public const string TemplateId = "st-panels";

    /// <summary>The folder under <c>src</c> with the stand-ins for <c>dos.h</c> and <c>conio.h</c>.</summary>
    public const string CompatFolder = "compat";

    public static RetroProjectTemplate Template { get; } = new(TemplateId, "Tracker and Tune Deck (GEM windows)",
        "A GEM application with three windows: a tracker that shows the playing pattern, a music player with a list of " +
        "the project's songs, and RetroLink for the serial port. The songs are edited in the Sound editor and play on the YM2149.",
        RetroSoftwareType.Desktop);

    public static bool Offers(string? hardwareId) => AtariSt.IsMono(hardwareId);

    private static readonly string[] Own =
        ["main.c", "panels.h", "gemui.c", "gemui.h", "tracker.c", "deck.c", "link.c", "st_music.c", "st_music.h",
         "song_data.c", "song_data.h", "retrolink.c", "retrolink.h"];

    /// <summary>The template's source files, by their path under <c>src</c>.</summary>
    public static Dictionary<string, string> SourceFiles()
    {
        var files = Own.ToDictionary(name => name, Read);
        files["dosaudio.h"] = Sound.SoundTrackerExporters.Resource("dosaudio.h");
        files["sequencer.c"] = Sound.SoundTrackerExporters.Resource("dosplayer.c");
        files["songfile.c"] = Sound.SoundTrackerExporters.Resource("dossongs.c");
        foreach (var name in new[] { "dos.h", "conio.h" })
        {
            files[$"{CompatFolder}/{name}"] = Read(name);
        }

        return files;
    }

    internal static TemplateOutput CreateProject(string projectName, TargetProfile profile)
    {
        var framed = !profile.IsFullScreen; // the GEM program draws its own windows on the full screen
        var form = new MacFormProperties { Width = profile.ScreenWidth, Height = profile.ScreenHeight, ShowTitleBar = framed };
        var project = new StudioProject(projectName, profile.Id, projectName, [], "MainForm", null, form, null, AtariSt.Id);
        return new TemplateOutput(project, SourceFiles());
    }

    private static string Read(string name)
    {
        using var stream = typeof(AtariStPanels).Assembly.GetManifestResourceStream(
            (name.StartsWith("retrolink.", StringComparison.Ordinal) ? "ClassicMacIde.RetroLink." : name.StartsWith("song_data.", StringComparison.Ordinal) ? "ClassicMacIde.SongData." : "ClassicMacIde.StPanels.") + name)
            ?? throw new InvalidOperationException($"The embedded source '{name}' is missing.");
        using var reader = new StreamReader(stream);
        return reader.ReadToEnd();
    }
}
