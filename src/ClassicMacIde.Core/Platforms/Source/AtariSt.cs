using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Profiles;

using ClassicMacIde.Core.Generation;

namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>
/// The Atari ST and STE platform: colour (320 x 200, 16 colours) and monochrome (640 x 400) profiles, built with the
/// m68k-atari-mintelf GCC into a TOS program (.PRG), run in Hatari and exported to ST and MSA floppy images.
/// </summary>
public static class AtariSt
{
    public const string Id = "atari-st";

    public const string StColor = "atari-st-color";
    public const string StMono = "atari-st-mono";
    public const string SteColor = "atari-ste-color";
    public const string SteMono = "atari-ste-mono";

    public const string HelloTemplateId = "tos-program";
    public const string GemTemplateId = "gem-window";
    public const string SteSoundTemplateId = "ste-sound";

    public static bool IsMono(string? profileId) => profileId is StMono or SteMono;

    public static bool IsSte(string? profileId) => profileId is SteColor or SteMono;

    /// <summary>The DOS 8.3 base name of a project's program (TOS file names are at most eight characters).</summary>
    public static string ProgramName(string projectName)
    {
        var name = SourceBuildPlan.ProgramNameFor(projectName).ToUpperInvariant();
        return name.Length > 8 ? name[..8] : name;
    }

    private static readonly IReadOnlyList<RetroProjectTemplate> Templates =
    [
        new(HelloTemplateId, "TOS program", "A console program for TOS that prints text and waits for a key.", RetroSoftwareType.Desktop),
        new(GemTemplateId, "GEM window", "A GEM desktop application with a window, built with gemlib (AES and VDI).", RetroSoftwareType.Desktop),
        AtariStPanels.Template,
        new(SteSoundTemplateId, "Sound demo (YM2149 and STE DMA)", "Plays a tune on the YM2149 and, on an STE, a sample through DMA sound.", RetroSoftwareType.Desktop),
        new("portable-puzzle", "Switchboard puzzle", "A turn-based grid puzzle.", RetroSoftwareType.Game),
        PortableGameTemplate.Harbor,
        PortableGameTemplate.Watershed,
        PortableGameTemplate.Touchline,
        PortableGameTemplate.Depot,
        PortableGameTemplate.Hcm,
        PortableGameTemplate.CryptDelve,
        PortableGameTemplate.PongDuel,
        PortableGameTemplate.Bellroot,
        PortableGameTemplate.Floodplain,
        .. PortableGameTemplate.TableGames,
    ];

    private static RetroHardwareSpec Hardware(string id, string name, string video, int width, int height, int depth, PaletteModel palette, string notes) =>
        new(id, name, "Motorola 68000 8 MHz", 1024, video, new GraphicsProfile(width, height, depth, palette), CanBuildAndRun: true, Notes: notes);

    public static DescribedRetroPlatform Describe() => new(
        Id,
        "Atari ST / STE",
        "TOS and GEM programs and games for the Atari ST and STE, built with the m68k-atari-mintelf GCC and run in Hatari with EmuTOS.",
        [
            new RetroPlatformVersion("tos-st", "Atari ST", [
                Hardware(StColor, "Atari ST, colour monitor (320 x 200, 16 of 512)", "ST low resolution, 16 colours", 320, 200, 4, PaletteModel.Clut,
                    "Builds a .PRG; runs in Hatari (--machine st, RGB monitor)."),
                Hardware(StMono, "Atari ST, monochrome monitor (640 x 400)", "ST high resolution, 1 bit per pixel", 640, 400, 1, PaletteModel.Fixed,
                    "Builds a .PRG; runs in Hatari (--machine st, monochrome monitor)."),
            ]),
            new RetroPlatformVersion("tos-ste", "Atari STE", [
                Hardware(SteColor, "Atari STE, colour monitor (320 x 200, 16 of 4096)", "STE low resolution, 16 colours, DMA sound", 320, 200, 4, PaletteModel.Clut,
                    "Builds a .PRG; runs in Hatari (--machine ste, RGB monitor)."),
                Hardware(SteMono, "Atari STE, monochrome monitor (640 x 400)", "ST high resolution, DMA sound", 640, 400, 1, PaletteModel.Fixed,
                    "Builds a .PRG; runs in Hatari (--machine ste, monochrome monitor)."),
            ]),
        ],
        Templates,
        [RetroEditorIds.Palette, RetroEditorIds.Sprite, RetroEditorIds.Tile, RetroEditorIds.Level]);

    public static SourceRetroPlatform CreatePlatform() => new(
        Describe(),
        [
            Profile(StColor, "Atari ST — 320 × 200 colour", false),
            Profile(StMono, "Atari ST — 640 × 400 monochrome", true),
            Profile(SteColor, "Atari STE — 320 × 200 colour", false),
            Profile(SteMono, "Atari STE — 640 × 400 monochrome", true),
        ],
        Main);

    private static TargetProfile Profile(string id, string name, bool mono) =>
        new(id, name, MacArchitecture.M68k, mono ? 640 : 320, mono ? 400 : 200,
            mono ? DisplayColorMode.Monochrome : DisplayColorMode.Color, mono ? 1 : 4, TargetVerificationState.Candidate,
            graphicsBackendId: "atarist", isFullScreen: true)
        { PlatformId = Id };

    /// <summary>The starter program of the templates that are not portable games.</summary>
    public static string Main(string templateId, string projectName) => templateId switch
    {
        GemTemplateId => GemMain(projectName),
        SteSoundTemplateId => SoundMain(projectName),
        _ => HelloMain(projectName),
    };

    /// <summary>Adds the runtime headers a template's sources include.</summary>
    internal static void AddRuntime(Dictionary<string, string> files, string templateId)
    {
        if (templateId == SteSoundTemplateId || files.Keys.Any(name => name is "retro_gfx_atarist.c" or "retro_game_atarist.c"))
        {
            files["st_sound.h"] = Assets.EditorAssetExport.RuntimeFile("st_sound.h");
        }

        if (files.Keys.Any(name => name is "retro_gfx_atarist.c" or "retro_game_atarist.c"))
        {
            files["st_system.h"] = Assets.EditorAssetExport.RuntimeFile("st_system.h");
        }
    }

    private static string CText(string value) =>
        new(value.Where(c => c is >= ' ' and < (char)127 and not ('"' or '\\')).ToArray());

    private static string HelloMain(string projectName) =>
        SourceTemplate.Render("atari_st_text_main.c", new Dictionary<string, string>(StringComparer.Ordinal)
        {
            ["TITLE"] = CText(projectName),
        });

    private static string GemMain(string projectName) =>
        SourceTemplate.Render("atari_st_gem_main.c", new Dictionary<string, string>(StringComparer.Ordinal)
        {
            ["TITLE"] = CText(projectName),
        });

    private static string SoundMain(string projectName) =>
        SourceTemplate.Render("atari_st_sound_main.c", new Dictionary<string, string>(StringComparer.Ordinal)
        {
            ["TITLE"] = CText(projectName),
        });
}
