using ClassicMacIde.Core.Designer;
using ClassicMacIde.Core.Profiles;

using ClassicMacIde.Core.Generation;

namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>
/// The Atari 8-bit, ZX Spectrum and VIC-20 platforms (first stage): target profiles, a text screen program template and
/// the build of that program into a loadable file (.xex, .tap, .prg). They have no asset editors, sound model or game
/// backends yet, so <see cref="EditorLayouts"/> offers no editors for them.
/// </summary>
public static partial class ClassicComputers
{
    public const string Atari800XL = "atari-800xl";
    public const string Atari800 = "atari-800";
    public const string Spectrum48 = "zx-48k";
    public const string Spectrum128 = "zx-128k";
    public const string Vic20Unexpanded = "vic20-unexpanded";
    public const string Vic20Ram3K = "vic20-3k";
    public const string Vic20Ram8K = "vic20-8k";
    public const string Vic20Ram32K = "vic20-32k";

    public const string TextTemplateId = "text-screen";

    /// <summary>
    /// True for the profiles the text-mode form designer (petwin) is offered on: every Atari and Spectrum profile, and
    /// the VIC-20 only with the 32 KB cartridge (the window library alone is about 15 KB).
    /// </summary>
    public static bool SupportsForms(string profileId) =>
        profileId is Atari800XL or Atari800 or Spectrum48 or Spectrum128 or Vic20Ram32K;

    /// <summary>True for the small home computers: the modules that say so.</summary>
    public static bool Includes(string? platformId) => SourceRetroPlatform.Find(platformId)?.SmallComputer is not null;

    /// <summary>The editors whose documents the games of a machine with graphics compile (ClassicGameAssets).</summary>
    internal static IReadOnlyList<string> GraphicalGameEditors { get; } =
    [
        EditorIds.Sprites, EditorIds.Tiles, EditorIds.Data, EditorIds.Rules, EditorIds.Hex, EditorIds.Level,
        EditorIds.Sound, EditorIds.Animation, EditorIds.Entities, EditorIds.Scene, EditorIds.Track,
        EditorIds.Config, EditorIds.Mesh, EditorIds.Generator, EditorIds.Tests,
    ];

    private static readonly RetroProjectTemplate TextScreen =
        new(TextTemplateId, "Text screen program", "A character-mode program in C.", RetroSoftwareType.Desktop);

    /// <summary>
    /// The games listed for these platforms; <see cref="Offers"/> narrows the list to the machines each one works on. The
    /// wizard adds Crypt Delve, Pong Duel, the workshop text games and the graphical variants itself.
    /// </summary>
    private static readonly RetroProjectTemplate[] Games =
    [
        new(PortableGameTemplate.PuzzleId, "Switchboard puzzle", "A turn-based grid puzzle.", RetroSoftwareType.Game),
        PortableGameTemplate.Harbor,
        PortableGameTemplate.Watershed,
        PortableGameTemplate.Touchline,
        PortableGameTemplate.Depot,
        .. PortableGameTemplate.TableGames,
    ];

    private static readonly RetroProjectTemplate TextForm = new(
        Petwin.PetwinFormSupport.FormTemplateId, "Text-mode form (petwin)",
        "A windowed form built in the designer: windows, buttons, check boxes, lists, a menu bar and more, drawn in text cells.",
        RetroSoftwareType.Desktop);

    internal static RetroHardwareSpec Hardware(
        string id, string name, string cpu, int ram, string video, int width, int height, int depth, string notes) =>
        new(id, name, cpu, ram, video, new GraphicsProfile(width, height, depth, PaletteModel.Fixed), CanBuildAndRun: true, Notes: notes);

    /// <summary>The wizard metadata and target profiles of a small home computer.</summary>
    internal static (DescribedRetroPlatform Meta, TargetProfile[] Profiles) Describe(
        string id, string name, string description, RetroPlatformVersion version, MacArchitecture architecture)
    {
        var meta = new DescribedRetroPlatform(id, name, description, [version], [TextScreen, TextForm, .. Games], []);
        var profiles = version.Hardware.Select(hardware => new TargetProfile(
            hardware.Id, hardware.DisplayName, architecture, hardware.Graphics.Width, hardware.Graphics.Height,
            DisplayColorMode.Color, hardware.Graphics.ColorDepthBits, TargetVerificationState.Candidate,
            graphicsBackendId: "text", isFullScreen: true)
        { PlatformId = id }).ToArray();
        return (meta, profiles);
    }

    /// <summary>True when the game template builds and works on the machine (measured; see docs/platforms).</summary>
    public static bool Offers(string platformId, string templateId, string? profileId) => ClassicGameFit.Offers(platformId, templateId, profileId);

    /// <summary>A C string literal of the project name in capitals that fits one screen line.</summary>
    internal static string Title(string projectName, int columns)
    {
        var text = new string(projectName.ToUpperInvariant().Where(c => char.IsAsciiLetterOrDigit(c) || c is ' ' or '-').ToArray());
        return text.Length > columns ? text[..columns] : text;
    }

    internal static string FormMain(string projectName) =>
        SourceTemplate.Render("small_petwin_main.c", new Dictionary<string, string>(StringComparer.Ordinal)
        {
            ["COMMENT_TITLE"] = Title(projectName, 60),
        });

    internal static string Cc65Main(string projectName, string machine, int columns) =>
        SourceTemplate.Render("small_cc65_main.c", new Dictionary<string, string>(StringComparer.Ordinal)
        {
            ["COMMENT_TITLE"] = Title(projectName, 60),
            ["MACHINE_NAME"] = machine,
            ["SCREEN_TITLE"] = Title(projectName, columns),
        });

}

/// <summary>The form designer of the Atari 8-bit, ZX Spectrum and VIC-20: petwin, on their narrower screens.</summary>
public sealed class ClassicComputerForms(int columns, int rows) : Petwin.ISourceFormSupport
{
    private readonly Petwin.PetwinFormSupport _petwin = new();

    public DesignerWidgetRegistry CreateRegistry() => Petwin.PetwinWidgetCatalog.CreateRegistry(columns, rows);

    public IReadOnlyList<DesignerControl> CreateTemplateControls(string templateId, TargetProfile profile) =>
        _petwin.CreateTemplateControls(templateId, profile);

    /// <summary>The sample event handlers, with this machine's menu key and texts that fit its width.</summary>
    public IReadOnlyDictionary<string, string> CreateTemplateFiles(string templateId)
    {
        var key = columns switch { 32 => "BREAK", 22 => "F1", _ => "ESC" };
        var status = columns == 40 ? key + " menu, cursors, RETURN" : key + " menu";
        if (columns == 32)
        {
            status = key + " menu, cursors, ENTER";
        }

        var about = columns == 22 ? "petwin form, made\\nin the designer" : "petwin text-mode form\\nbuilt in the designer";
        return Petwin.PetwinFormSupport.CreateTemplateFiles(templateId, status, about);
    }

    public bool AppliesTo(StudioProject project, string directory) => _petwin.AppliesTo(project, directory);

    public IReadOnlyList<string> WriteSources(StudioProject project, TargetProfile profile, string directory) =>
        _petwin.WriteSources(project, profile, directory);

    public bool OffersTemplate(string templateId, string profileId) =>
        templateId != Petwin.PetwinFormSupport.FormTemplateId || ClassicComputers.SupportsForms(profileId);
}
