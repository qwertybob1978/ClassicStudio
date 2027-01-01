using ClassicMacIde.Core.Designer;
using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>
/// What the shared code asks of a designer platform that is not a <see cref="SourceRetroPlatform"/>. The platform class
/// stays the wizard and supplies the module hooks of <see cref="IRetroPlatform"/>; this record holds its part in the
/// other editor and shell decisions.
/// </summary>
internal sealed record DesignerModule(string Id)
{
    /// <summary>Gets whether Run offers the choice of DOS emulator.</summary>
    public bool ChoosesDosEmulator { get; init; }

    public SourceAssetOptions AssetOptions { get; init; } = SourceAssetOptions.Default;

    /// <summary>The static asset budget in bytes; null when the editors export nothing for the platform.</summary>
    public int? StaticAssetBudget { get; init; }

    /// <summary>Gets whether the Options editor binds a mouse.</summary>
    public bool BindsMouse { get; init; }

    /// <summary>Gets whether the Options editor binds a split screen.</summary>
    public bool SupportsSplit { get; init; }

    public CharsetTraits? Charset { get; init; }

    public string? PaletteModeId { get; init; }

    /// <summary>Gets whether the Tile editor is offered although the editor set has none.</summary>
    public bool TilesAlways { get; init; }

    /// <summary>Gets whether tiles call for no <c>assets/charsets</c> folder.</summary>
    public bool TilesWithoutCharsetFolder { get; init; }

    /// <summary>Gets whether only the terrain games are given the Charset editor by default.</summary>
    public bool CharsetForTerrainOnly { get; init; }

    /// <summary>Gets whether a sound project draws with the project's own font.</summary>
    public bool SoundUsesCharset { get; init; }

    public bool TerrainEditor { get; init; }

    /// <summary>Gets whether the console and workshop examples need hardware the IDE can build for.</summary>
    public bool ExampleGamesNeedBuildableHardware { get; init; }

    /// <summary>Keeps the platform's place in the list of platforms with example games.</summary>
    public string? ExampleGamesListedBefore { get; init; }

    /// <summary>Gets whether a spreadsheet form without controls hides its title bar.</summary>
    public bool SpreadsheetHidesTitleBar { get; init; }

    public DesignerWordProcessor? WordProcessor { get; init; }

    public DesignerSpreadsheet? Spreadsheet { get; init; }

    public BasicTargetSupport? BasicTarget { get; init; }

    /// <summary>Plans a RetroBASIC build: project name, stage folder, project folder, profile and environment.</summary>
    public Func<string, string, string, string, Func<string, string?>, SourceBuildPlan>? PlanBasic { get; init; }

    /// <summary>Gets whether the C program on retro_console is not offered.</summary>
    public bool NoCConsoleTemplate { get; init; }

    /// <summary>The suffix of the platform's game captures under <c>docs/images/overview</c>.</summary>
    public string? CaptureSuffix { get; init; }

    /// <summary>The capture of one of the platform's application templates.</summary>
    public Func<string, string?>? DesktopPreview { get; init; }

    /// <summary>The graphics backend source of a hardware profile.</summary>
    public Func<string?, string?>? GraphicsBackendFor { get; init; }

    public bool RunsMarsConquest { get; init; }

    public bool RunsFlightGames { get; init; }

    public bool HasCppEditions { get; init; }

    public LinkSupport? Link { get; init; }

    /// <summary>Gets whether game projects have a palette for each display.</summary>
    public bool UsesGamePalette { get; init; }

    public bool HasRetroLinkAgent { get; init; }

    public bool HasNativePreview { get; init; }

    /// <summary>The highest baud rate of the serial link; 0 without one.</summary>
    public int MaxBaud { get; init; }

    /// <summary>Gets whether monochrome tiles are stored with one bit per pixel.</summary>
    public bool PacksMonochromeTiles { get; init; }

    /// <summary>The size of a row pointer of a level stored as strings, when not that of the 8-bit machines.</summary>
    public int? LevelRowPointerBytes { get; init; }

    /// <summary>Gets whether Run offers the Macintosh emulator, deployment, check and guest test commands.</summary>
    public bool HasMacCommands { get; init; }
}

/// <summary>The word processor example of a designer platform.</summary>
/// <param name="ListedBefore">Keeps the platform's place in the list of word processor platforms.</param>
/// <param name="Templates">The wizard entries for a hardware specification.</param>
/// <param name="Create">Adds the files of a template, given the files, the template id and the profile.</param>
internal sealed record DesignerWordProcessor(
    string Description, string DefaultProfileId, string ListedBefore,
    Func<RetroHardwareSpec, IReadOnlyList<RetroProjectTemplate>> Templates,
    Func<Dictionary<string, string>, string, TargetProfile, DesignerWordProcessorForm> Create);

/// <summary>The form of a word processor project; a null form or title keeps the template's own.</summary>
internal sealed record DesignerWordProcessorForm(
    IReadOnlyList<DesignerControl> Controls, MacFormProperties? Form = null, string? Title = null);

/// <summary>The spreadsheet example of a designer platform: its embedded sources and their names in the project.</summary>
internal sealed record DesignerSpreadsheet(string Description, IReadOnlyList<(string Resource, string Name)> Files)
{
    /// <summary>Further files of one profile.</summary>
    public Func<TargetProfile?, IEnumerable<KeyValuePair<string, string>>>? ProfileFiles { get; init; }
}

/// <summary>The designer platforms' hooks.</summary>
internal static class DesignerModules
{
    internal static IReadOnlyList<DesignerModule> All { get; } = [DosModule.Create(), DosDesktopModule.Create(), MacModule.Create()];

    internal static DesignerModule? Find(string? platformId) => All.FirstOrDefault(module => module.Id == platformId);

    internal static SourceAssetOptions Assets(string? platformId) => Find(platformId)?.AssetOptions ?? SourceAssetOptions.Default;

    /// <summary>The modules' entries for a shared list, each before the one it names.</summary>
    internal static IEnumerable<(T Value, string? Before)> Entries<T>(Func<DesignerModule, (T Value, string? Before)?> select)
    {
        foreach (var module in All)
        {
            if (select(module) is { } entry)
            {
                yield return entry;
            }
        }
    }

    /// <summary>The ids of the modules that name their place in a list of platforms.</summary>
    internal static IEnumerable<(string Value, string? Before)> Listed(Func<DesignerModule, string?> before) =>
        Entries(module => before(module) is { } place ? ((string Value, string? Before)?)(module.Id, place) : null);
}
