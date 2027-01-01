using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Profiles;

using ClassicMacIde.Core.Generation;

namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>Which compiler builds a <see cref="RetroMachine"/>.</summary>
public enum MachineToolchain
{
    Cc65,
    Z88dk,
}

/// <summary>One hardware configuration of a <see cref="RetroMachine"/>.</summary>
/// <param name="Target">The compiler target: <c>cl65 -t</c> or the <c>zcc +</c> name.</param>
/// <param name="CompilerArguments">Extra compiler arguments (linker configuration, subtype, output options).</param>
/// <param name="Extension">The file the build leaves in <c>build/</c>, with its dot.</param>
/// <param name="EmulatorArguments">Arguments that select this hardware in the machine's emulator.</param>
public sealed record MachineProfile(
    string Id,
    string Name,
    string Cpu,
    int RamKilobytes,
    string Video,
    int Width,
    int Height,
    int Columns,
    int Rows,
    string Target,
    string Extension,
    IReadOnlyList<string> CompilerArguments,
    IReadOnlyList<string> EmulatorArguments,
    string Notes)
{
    /// <summary>Portable text programs that do not fit this configuration (established by compiling them).</summary>
    public IReadOnlyList<string> Excluded { get; init; } = [];
}

/// <summary>
/// A machine of the expansion plan that is supported at the text stage: C programs in character mode, the portable
/// text games and the spreadsheet where they fit, one build output and one emulator. No editors, no graphics backend
/// and no music yet.
/// </summary>
public sealed record RetroMachine(
    string PlatformId,
    string DisplayName,
    string Description,
    string OsName,
    MachineToolchain Toolchain,
    MacArchitecture Architecture,
    string EmulatorId,
    IReadOnlyList<MachineProfile> Profiles)
{
    /// <summary>Bytes of static game data the asset editors allow on the machine (the roomiest configuration).</summary>
    public int AssetBudget { get; init; } = 8 * 1024;

    public string? TextBackendOverride { get; init; }

    /// <summary>The spreadsheet's terminal layer, or null when the machine has none.</summary>
    public string? SpreadsheetTerminal { get; init; }

    /// <summary>Editors this machine has besides <see cref="RetroMachines.Editors"/>; every one of its games uses them.</summary>
    public IReadOnlyList<string> ExtraEditors { get; init; } = [];
    /// <summary>Embedded runtime sources every project of the machine carries (C and headers).</summary>
    public IReadOnlyList<string> RuntimeSources { get; init; } = [];

    // What a machine's own module tells shared code; a machine without one leaves these empty.
    internal BasicTargetSupport? BasicTarget { get; init; }

    internal CodeAssistTraits CodeAssist { get; init; } = new();

    internal DiskSupport? Disk { get; init; }

    internal string? RunInstructions { get; init; }

    internal string? SecondImagePrefix { get; init; }

    internal (string ProfileId, string TemplateId, string File)? SmokeSample { get; init; }

    /// <summary>The starter program, when the machine has its own.</summary>
    internal Func<string, string>? MainSource { get; init; }

    /// <summary>
    /// Adds the files a cc65 build needs (build folder, sources, files) and returns the sources and extra arguments.
    /// </summary>
    internal Func<string, IReadOnlyList<string>, List<BuildFile>, (IReadOnlyList<string> Sources, IReadOnlyList<string> Arguments)>?
        PrepareCc65Build { get; init; }

    /// <summary>The disk the emulator starts (program, post steps), when the build does not write it itself.</summary>
    internal Func<string, List<Action>, string>? CreateDiskImage { get; init; }

    internal Func<string, string>? ReadRuntime { get; init; }
    internal IReadOnlyList<string> GameResources { get; init; } = [];
    internal Action<IDictionary<string, string>>? AddGameResources { get; init; }
    internal (string File, string Header, Func<string, string> Export)? ExtraAsset { get; init; }

    internal MachineEmulator? Runner { get; init; }

    public bool HasSpreadsheet => SpreadsheetTerminal is not null;

    /// <summary>The character-cell backend of the portable games.</summary>
    public string TextBackend => TextBackendOverride ?? "retro_game_mcc65.c";

    public MachineProfile Profile(string profileId) =>
        Profiles.FirstOrDefault(profile => profile.Id == profileId) ?? Profiles[0];
}

/// <summary>The table of the text-stage machines and what the rest of the IDE needs to know about them.</summary>
public static partial class RetroMachines
{
    public const string CpcId = Cpc.PlatformId;
    public const string SorcererId = Sorcerer.PlatformId;

    /// <summary>The character set of an Exidy Sorcerer project: the shapes of codes 192-255.</summary>
    public const string SorcererCharset = Sorcerer.CharsetName;

    /// <summary>Bytes the monitor's work area and the stack need at the top of an Exidy Sorcerer's RAM.</summary>
    public const int SorcererReserve = Sorcerer.MemoryReserve;
    public const string Trs80Id = Trs80.PlatformId;
    public const string OsborneId = Osborne.PlatformId;
    public const string OsborneSingle = Osborne.SingleProfile;
    public const string OsborneDouble = Osborne.DoubleProfile;

    /// <summary>
    /// Highest address an Osborne 1 program may reach: a 60 KB CP/M 2.2 has its BDOS near 0xDC00 (assumed, not read
    /// from a machine), and the stack grows down from there.
    /// </summary>
    public const int OsborneMemoryTop = Osborne.MemoryTop;

    /// <summary>Highest address a CPC program may use: AMSDOS keeps its workspace above this.</summary>
    public const int CpcMemoryTop = Cpc.MemoryTop;

    public const string SpreadsheetNote = "The spreadsheet is offered where it fits.";

    /// <summary>The portable games with a character-cell (40 x 16) edition.</summary>
    public static IReadOnlyList<RetroProjectTemplate> TextGames { get; } =
    [
        new(PortableGameTemplate.PuzzleId, "Switchboard puzzle", "Turn off the whole board by toggling cells and their neighbours.", RetroSoftwareType.Game),
        PortableGameTemplate.Depot, PortableGameTemplate.Harbor, PortableGameTemplate.Watershed, PortableGameTemplate.Touchline,
        PortableGameTemplate.Hcm, PortableGameTemplate.CryptDelve, PortableGameTemplate.PongDuel,
        .. WorkshopGameAssets.TextTemplates, .. PortableGameTemplate.TableGames,
    ];

    internal static IReadOnlyList<SourceRetroPlatform> Platforms =>
        [.. Legacy.Select(Create), Cpc.Create(), Sorcerer.Create(), Trs80.Create(), Osborne.Create()];

    private static IReadOnlyList<RetroMachine> Legacy { get; } =
    [
        PetMachine.Machine,
        Plus4Machine.Machine,
        OricMachine.Machine,
        BbcMachine.Machine,
    ];

    public static IReadOnlyList<RetroMachine> All { get; } = [.. Legacy, Cpc.Machine, Sorcerer.Definition, Trs80.Definition, Osborne.Definition];

    /// <summary>The runtime sources of a machine by file name, to be copied into a new project.</summary>
    public static IReadOnlyDictionary<string, string> Runtime(string platformId) =>
        Find(platformId) is { ReadRuntime: { } read } machine
            ? machine.RuntimeSources.ToDictionary(name => name, read)
            : new Dictionary<string, string>();

    public static RetroMachine? Find(string? platformId) => All.FirstOrDefault(machine => machine.PlatformId == platformId);

    internal static RetroMachine? ForTextBackend(string backend) =>
        All.FirstOrDefault(machine => machine.TextBackend == backend);

    public static bool Includes(string? platformId) => Find(platformId) is not null;

    /// <summary>The editors a text-stage machine can use: each one has a document that a text game compiles.</summary>
    public static IReadOnlyList<string> Editors { get; } =
        [EditorIds.Data, EditorIds.Rules, EditorIds.Scene, EditorIds.Hex, EditorIds.Config, EditorIds.Generator, EditorIds.Tiles, EditorIds.Tests];

    /// <summary>
    /// Whether an editor's document reaches the text edition of a kind of game. The text games draw characters, so the
    /// sprite, tile-art, palette, charset, level and sound documents of the graphical editions change nothing.
    /// </summary>
    public static bool EditorApplies(GameProfile game, string editorId) => editorId == EditorIds.Tests || (game.Id switch
    {
        "board-cards" => [EditorIds.Rules],
        "adventure-scene" or "museum-mystery" => [EditorIds.Scene, EditorIds.Data],
        "management" => [EditorIds.Data],
        "sports-turn" => [EditorIds.Data, EditorIds.Config],
        "strategy-hex" => [EditorIds.Hex, EditorIds.Data],
        "RPG_PARTY" => [EditorIds.Tiles, EditorIds.Data, EditorIds.Scene, EditorIds.Config],
        "TACTICS_GRID" => [EditorIds.Tiles, EditorIds.Data, EditorIds.Config],
        "roguelike" => [EditorIds.Generator],
        "puzzle-grid" => [EditorIds.Data],
        _ => Array.Empty<string>(),
    }).Contains(editorId);

    /// <summary>The editors of one machine: <see cref="Editors"/> and its own extra ones.</summary>
    public static IReadOnlyList<string> EditorsOf(string platformId) => [.. Editors, .. Find(platformId)?.ExtraEditors ?? []];

    /// <summary>False when a template is known not to fit the hardware; true for every other platform.</summary>
    public static bool Offers(string platformId, string hardwareId, string templateId) =>
        Find(platformId) is not { } machine || !machine.Profile(hardwareId).Excluded.Contains(templateId);

    /// <summary>True when the text spreadsheet (ss_text.c on the conio terminal layer) is offered for the hardware.</summary>
    public static bool Spreadsheet(string platformId, string hardwareId) =>
        Find(platformId) is { HasSpreadsheet: true } && Offers(platformId, hardwareId, SpreadsheetApp.TemplateId);

    public static SourceRetroPlatform Create(RetroMachine machine)
    {
        var (meta, profiles) = Describe(machine);
        return new MachineModule(meta, profiles, machine);
    }

    internal static (DescribedRetroPlatform Meta, TargetProfile[] Profiles) Describe(RetroMachine machine)
    {
        var hardware = machine.Profiles.Select(profile => new RetroHardwareSpec(
            profile.Id, profile.Name, profile.Cpu, profile.RamKilobytes, profile.Video,
            new GraphicsProfile(profile.Width, profile.Height, 4, PaletteModel.Fixed), CanBuildAndRun: true, Notes: profile.Notes)).ToArray();
        var templates = new List<RetroProjectTemplate>
        {
            new(ClassicComputers.TextTemplateId, "Text screen program", "A character-mode program in C.", RetroSoftwareType.Desktop),
        };
        // Crypt Delve, Pong Duel and the workshop games are appended by DescribedRetroPlatform.GetTemplates.
        templates.AddRange(TextGames.Where(game => !IsAppended(game.Id)));
        var meta = new DescribedRetroPlatform(machine.PlatformId, machine.DisplayName, machine.Description,
            [new RetroPlatformVersion(machine.PlatformId + "-os", machine.OsName, hardware)], templates, []);
        var profiles = machine.Profiles.Select(profile => new TargetProfile(
            profile.Id, profile.Name, machine.Architecture, profile.Width, profile.Height, DisplayColorMode.Color, 4,
            TargetVerificationState.Candidate, graphicsBackendId: "text", isFullScreen: true)
        { PlatformId = machine.PlatformId }).ToArray();
        return (meta, profiles);
    }

    private static bool IsAppended(string id) =>
        id is PortableGameTemplate.CryptDelveId or PortableGameTemplate.PongDuelId ||
        WorkshopGameAssets.TextTemplates.Any(template => template.Id == id);

    /// <summary>The starter program of a machine.</summary>
    public static string MainSource(RetroMachine machine, string projectName)
    {
        var title = new string(projectName.ToUpperInvariant().Where(c => char.IsAsciiLetterOrDigit(c) || c is ' ' or '-').ToArray());
        var columns = machine.Profiles.Min(profile => profile.Columns);
        title = title.Length > columns - 4 ? title[..Math.Max(0, columns - 4)] : title;
        if (machine.MainSource is { } main)
        {
            return main(title);
        }

        return machine.Toolchain == MachineToolchain.Cc65
            ? SourceTemplate.Render("retro_cc65_main.c", new Dictionary<string, string>(StringComparer.Ordinal)
            {
                ["TITLE"] = title,
                ["MACHINE_NAME"] = machine.DisplayName,
            })
            : SourceTemplate.Render("retro_z88dk_main.c", new Dictionary<string, string>(StringComparer.Ordinal)
            {
                ["TITLE"] = title,
                ["MACHINE_NAME"] = machine.DisplayName,
            });
    }

    /// <summary>The build of a machine project: the steps and the program they make, or the missing compiler.</summary>
    internal static string PlanBuild(
        RetroMachine machine, string profileId, string name, IReadOnlyList<string> sources, string projectDirectory,
        string repositoryRoot, Func<string, string?>? environment, List<BuildFile> files, List<ToolCommand> steps,
        List<string> missing)
    {
        var profile = machine.Profile(profileId);
        var buildDirectory = Path.Combine(projectDirectory, "build");
        var baseName = Path.Combine(buildDirectory, name.ToLowerInvariant());
        var program = baseName + profile.Extension;
        if (Cc65Toolchain.Locate(repositoryRoot, environment) is { } cc65)
        {
            IReadOnlyList<string> extra = profile.CompilerArguments;
            if (machine.PrepareCc65Build is { } prepare)
            {
                var prepared = prepare(buildDirectory, sources, files);
                sources = prepared.Sources;
                extra = [.. extra, .. prepared.Arguments];
            }

            var build = cc65.CreateBuild(profile.Target, sources, program, projectDirectory);
            steps.Add(build with { Arguments = [.. build.Arguments.Take(2), .. extra, .. build.Arguments.Skip(2)] });
        }
        else
        {
            missing.Add("cc65 (extract it to .local-tools/cc65 or set CC65_HOME)");
        }

        return program;
    }

    /// <summary>Fails when the linker map shows static data above <see cref="CpcMemoryTop"/>.</summary>
    public static void CheckCpcSize(string mapFile) =>
        Cpc.CheckSize(mapFile);

    /// <summary>Fails when the linker map shows static data above <see cref="OsborneMemoryTop"/>.</summary>
    public static void CheckOsborneSize(string mapFile) =>
        Osborne.CheckSize(mapFile);

    public static int SorcererMemoryTop(string profileId) => Sorcerer.MemoryTop(profileId);

    public static void CheckSorcererSize(string mapFile, string profileId) => Sorcerer.CheckSize(mapFile, profileId);

    public static byte[] SorcererQuickload(string name, byte[] program) => Sorcerer.Quickload(name, program);

    /// <summary>The file the emulator starts when it is not the program itself, and the step that makes it.</summary>
    internal static string? DiskImage(RetroMachine machine, string profileId, string program, List<Action> post)
    {
        return machine.CreateDiskImage?.Invoke(program, post);
    }

    private sealed class MachineModule(DescribedRetroPlatform meta, IReadOnlyList<TargetProfile> profiles, RetroMachine machine)
        : SourceRetroPlatform(meta, profiles, (_, name) => RetroMachines.MainSource(machine, name))
    {
        internal override BasicTargetSupport? BasicTarget => machine.BasicTarget;

        internal override CodeAssistTraits CodeAssist => machine.CodeAssist;

        internal override DiskSupport? Disk => machine.Disk;

        public override string? RunInstructions => machine.RunInstructions ?? base.RunInstructions;

        public override string? SecondImagePrefix => machine.SecondImagePrefix;

        public override (string ProfileId, string TemplateId, string File)? SmokeSample => machine.SmokeSample;
    }
}
