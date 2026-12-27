namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>
/// The Workbench editions of the Amiga projects. A project created for one of the two Workbench target profiles gets the
/// games, the word processor and the spreadsheet as windows on the Workbench screen, built on the C library
/// <c>retro_wb.h</c>/<c>retro_wb.c</c>; every other profile keeps the full-screen editions.
/// </summary>
public static class AmigaWorkbench
{
    public const string A500 = "amiga-500-workbench";
    public const string A1200 = "amiga-1200-workbench";

    /// <summary>The high-resolution edition: a 640 x 512 interlaced screen with the games' native 16 x 16 art.</summary>
    public const string A1200Hires = "amiga-1200-workbench-hires";

    private const string HiresDefine = "#define RETRO_HIRES 1\n";

    private const string FullScreenBackend = "retro_gfx_amiga.c";
    private const string Backend = "retro_gfx_amigawb.c";

    public static bool IsWorkbench(string? profileId) => profileId is A500 or A1200 or A1200Hires;

    public static bool IsHires(string? profileId) => profileId == A1200Hires;

    /// <summary>
    /// The high-resolution edition offers the graphical games that have art (or only lines and text) for it, the text
    /// games and the applications; the others would show pixels doubled from the low resolution.
    /// </summary>
    public static bool OffersHires(string templateId)
    {
        if (templateId == AmigaLvglForm.TemplateId) return false;
        if (!PortableGameTemplate.IsGraphics(templateId)) return true;
        return HiResEditions.OffersGame(templateId);
    }

    /// <summary>The windowed MOD tracker and music player (trk_amigawb.c around modplayer.c).</summary>
    public const string TrackerTemplateId = "workbench-tracker";

    /// <summary>The target side of RetroLink in a window (rl_amigawb.c around platforms/retrolink).</summary>
    public const string RetroLinkTemplateId = "workbench-retrolink";

    /// <summary>The programs that exist only as Workbench windows.</summary>
    public static IReadOnlyList<RetroProjectTemplate> WindowTemplates { get; } =
    [
        new(TrackerTemplateId, "Tracker and music player (window)",
            "A MOD tracker and music player in a Workbench window: playlist, patterns and meters for Paula's four channels. " +
            "The project's song is edited in the Sound tab.", RetroSoftwareType.Desktop),
        new(RetroLinkTemplateId, "RetroLink (window)",
            "The IDE's serial link as a Workbench window: receive files, read and write memory and exchange console lines. " +
            "Tested in WinUAE only.", RetroSoftwareType.Desktop),
    ];

    public static bool IsWindowTemplate(string templateId) => templateId is TrackerTemplateId or RetroLinkTemplateId;

    /// <summary>The source files of one of <see cref="WindowTemplates"/>.</summary>
    public static Dictionary<string, string> WindowSources(string templateId, string? profileId)
    {
        var files = templateId == TrackerTemplateId
            ? new Dictionary<string, string>
            {
                ["main.c"] = Read("trk_amigawb.c"),
                [Sound.ModTrackerProject.PlayerFile] = Sound.SoundTrackerExporters.Resource(Sound.ModTrackerProject.PlayerFile),
                ["modplayer.h"] = Sound.SoundTrackerExporters.Resource("modplayer.h"),
            }
            : new Dictionary<string, string>
            {
                ["main.c"] = (profileId == A500 ? "#define RL_START_SPEED 4\r\n" : "") + Read("rl_amigawb.c"),
                ["retrolink.c"] = Read("retrolink.c"),
                ["retrolink.h"] = RetroLinkHeader(profileId),
            };
        foreach (var (name, content) in Library(profileId)) files[name] = content;
        return files;
    }

    /// <summary>
    /// retrolink.h as the project gets it. In WinUAE an Amiga 500 loses a byte now and then while Paula receives, which
    /// fails the frame's checksum. Frames of 128 bytes make the retry cheap, and its program starts at 2400 baud (main.c,
    /// RL_START_SPEED), where the emulator test passes; at 9600 baud transfers stalled.
    /// </summary>
    private static string RetroLinkHeader(string? profileId) =>
        (profileId == A500 ? "#define RL_MAX_PAYLOAD 128\r\n" : "") + Read("retrolink.h");

    /// <summary>False for the templates that take the whole machine over and so have no window edition.</summary>
    public static bool Offers(string templateId) =>
        templateId is not ("game-loop" or AmigaLvglForm.TemplateId) && templateId != Sound.ModTrackerProject.TemplateId &&
        !LinkEditions.Handles(templateId) && // the two-machine editions take over the whole screen
        !CppEditions.Handles(templateId);    // there is no C++ copy of the window backend

    /// <summary>The window library every Workbench program carries.</summary>
    public static IEnumerable<(string Name, string Content)> Library(string? profileId = null) =>
        [("retro_wb.h", Read("retro_wb.h")), ("retro_wb.c", (IsHires(profileId) ? "#define RWB_HIRES_SCREEN 1\n" : "") + Read("retro_wb.c"))];

    /// <summary>The embedded program source of the given name (wp_amigawb.c, ss_amigawb.c).</summary>
    public static string Read(string name)
    {
        using var stream = typeof(AmigaWorkbench).Assembly.GetManifestResourceStream(
            (name.StartsWith("retrolink.", StringComparison.Ordinal) ? "ClassicMacIde.RetroLink." : "ClassicMacIde.Workbench.") + name)
            ?? throw new InvalidOperationException($"Missing Amiga Workbench source '{name}'.");
        using var reader = new StreamReader(stream);
        return reader.ReadToEnd();
    }

    /// <summary>
    /// Turns the sources of a full-screen graphical game into its window edition: the backend <c>retro_gfx_amiga.c</c>
    /// is replaced by <c>retro_gfx_amigawb.c</c>, which keeps the settings the wizard put in front of it and shares its
    /// audio code (written as <c>retro_amiga_audio.h</c>). Text games already open a Workbench window.
    /// </summary>
    public static void ConvertGame(Dictionary<string, string> sources, string? profileId = null, string? templateId = null)
    {
        if (!sources.TryGetValue(FullScreenBackend, out var fullScreen)) return;
        var start = fullScreen.IndexOf("/* Amiga backend of retro_gfx.h", StringComparison.Ordinal);
        var audio = fullScreen.IndexOf("static void play_note(", StringComparison.Ordinal);
        var audioEnd = fullScreen.IndexOf("#ifdef RETRO_HCM", Math.Max(audio, 0), StringComparison.Ordinal);
        if (start < 0 || audio < 0 || audioEnd < 0)
            throw new InvalidOperationException("The Amiga graphics backend no longer has the parts the Workbench edition shares.");
        sources.Remove(FullScreenBackend);
        sources[Backend] = fullScreen[..start] + Read(Backend);
        sources["retro_amiga_audio.h"] = "/* The audio.device sound of retro_gfx_amiga.c. */\n" + fullScreen[audio..audioEnd];
        foreach (var (name, content) in Library(profileId)) sources[name] = content;
        if (!IsHires(profileId)) return;
        sources["retro_gfx.h"] = HiresDefine + sources["retro_gfx.h"];
        if (templateId is not null && PortableGameTemplate.IsGraphics(templateId))
            MonoGameArt.AddHires(sources, templateId[..^PortableGameTemplate.GraphicsSuffix.Length]);
    }
}
