using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Platforms.Z88dk;
using ClassicMacIde.Core.Profiles;
using static ClassicMacIde.Core.Platforms.ToolDirectoryCatalog;

namespace ClassicMacIde.Core.Platforms.Source;

internal sealed class CpmZ80() : SourceRetroPlatform(Describe(), Profiles(), SourceTemplates.Cpm)
{
    internal const string PlatformId = "cpm-z80";
    private const string DefaultProfile = "c128-cpm";
    private const string SystemDiskVariable = "CPM128_SYSTEM_DISK";

    internal static CpmZ80 Create() => new();

    internal static FloppyMedium Floppy => CpmMedia.Medium;

    internal override string TextBackendFile => "retro_game_cpm.c";
    internal override bool HasPlainSourceProjects => true;
    public override bool SoundEditorWithoutExports => true;
    internal override bool UsesTextWorkshop => true;
    internal override int? StaticAssetBudget => 12 * 1024;
    internal override string ExampleGamesListedBefore => "atari-st";
    internal override CodeAssistTraits CodeAssist => new(Cpm: true);
    internal override IReadOnlyList<string> SharedEmulatorIds => [CpmMedia.RunnerPlatformId];
    internal override (string PlatformId, Func<string, string, string?, IReadOnlyList<string>?> Arguments)? SharedRunnerMedia =>
        (CpmMedia.RunnerPlatformId, ViceArguments);

    internal override PlatformEditorSet EditorSet { get; } = new(Sprites: false, Tiles: false, Flow: true);
    internal override SourceAssetOptions AssetOptions { get; } = new(ByteSizedAssets: true, CompactGenerator: true, HexMaps: true)
    {
        HexGlyphMap = true,
        TextGameEditors = true,
        PortabilityListedBefore = "atari-st",
    };

    public override string SoundDisplayName => "CP/M";

    internal override BasicTargetSupport BasicTarget { get; } =
        new("cpm", [PlatformId, "cpm"], ["sound", "files"], "CP/M", "zx-spectrum");

    internal override DiskSupport Disk { get; } = new(Floppy, ".com", static (_, _, name, program) => CpmMedia.CreateDisk(name, program),
        "Boot your own C128 CP/M system disk, put the `.d81` in the second drive (or the same drive after boot) and type the program's name.");

    internal override ApplicationExamples Examples { get; } = new(
        "A WordStar-style word processor for the CP/M terminal: menu bar, toolbar line, ruler, block commands and find and replace.",
        DefaultProfile, "zx-spectrum", static (files, _) =>
        {
            files["main.c"] = WordProcessorTemplate.Read("wp_cpm_main.c");
            files["wp_config.h"] = WordProcessorTemplate.Config("#define WP_CAPACITY 10000\r\n/* The Commodore 128 CP/M console is an ADM-31; remove this line for an ANSI/VT100 terminal. */\r\n#define WP_TERM_ADM31");
        },
        "A working spreadsheet for a CP/M terminal (ANSI/VT100 or the C128 CP/M ADM-31 terminal) with VisiCalc-style slash commands.",
        "ss_term_cpm.c");

    public override (string ProfileId, string TemplateId, string File)? SmokeSample =>
        (DefaultProfile, SpreadsheetApp.TemplateId, "main.c");

    internal override IReadOnlyList<ToolDirectoryDefinition> ToolDefinitions { get; } =
    [
        new("cpm128", "CP/M 3 system disk folder", "Commodore and Apple II", "Folder with the CP/M 3 .d71 system disk you own.", SystemDiskVariable,
            ToolDirectoryKind.Folder,
            dir => Directory.Exists(dir) && Directory.EnumerateFiles(dir, "*.d71").Any(),
            dir => Directory.Exists(dir)
                ? Directory.EnumerateFiles(dir, "*.d71").OrderBy(p => p, StringComparer.OrdinalIgnoreCase).FirstOrDefault() ?? dir
                : dir,
            value => File.Exists(value) ? System.IO.Path.GetDirectoryName(value) ?? value : value,
            root => NonEmpty(Local(root, "cpm128"))),
    ];

    internal override string ToolDefinitionsBefore => "fuse";

    internal override Func<SourceBuildPlan.BuildRequest, SourceBuildPlan.BuildActions, string> PlanProgram =>
        PlanBuild;

    private static string PlanBuild(SourceBuildPlan.BuildRequest request, SourceBuildPlan.BuildActions actions)
    {
        var program = Path.Combine(request.BuildDirectory, request.Name.ToLowerInvariant() + ".com");
        if (Z88dkToolchain.Locate(request.RepositoryRoot, request.Environment) is not { } z88dk)
        {
            actions.Missing.Add("Z88DK (extract it to .local-tools/z88dk or set Z88DK_HOME)");
            actions.NoRunner = true;
            return program;
        }

        actions.Steps.Add(z88dk.CreateBuild("cpm", request.Sources, program, request.ProjectDirectory, request.Graphics));
        var (runPath, system, runner) = CpmMedia.SelectRunMedia(program, LocateSystemDisk(request.RepositoryRoot, request.Environment));
        if (runPath is not null)
        {
            actions.Post.Add(() => File.WriteAllBytes(runPath, CpmMedia.CreateDisk(request.Name, File.ReadAllBytes(program))));
        }

        (actions.RunPath, actions.SystemDisk, actions.Runner, actions.NoRunner) = (runPath, system, runner, runner is null);
        return program;
    }

    internal static string? LocateSystemDisk(string repositoryRoot, Func<string, string?>? environment)
    {
        environment ??= ToolDirectories.Environment;
        var configured = environment(SystemDiskVariable);
        var folder = Path.Combine(repositoryRoot, ".local-tools", "cpm128");
        return CpmMedia.SelectSystemDisk(File.Exists(configured) ? configured : null,
            Directory.Exists(folder) ? Directory.EnumerateFiles(folder, "*.d71", SearchOption.TopDirectoryOnly) : []);
    }

    private static IReadOnlyList<string>? ViceArguments(string profile, string program, string? system) =>
        CpmMedia.HasRunMedia(program, system)
            ? CpmMedia.LaunchArguments(program, system, C128Graphics.OptionsForProfile(profile))
            : null;

    private static TargetProfile[] Profiles() =>
    [
        Profile(DefaultProfile, "Commodore 128 (Z80, CP/M 3) — 80-column text", MacArchitecture.Z80, 640, 200,
            DisplayColorMode.Color, 4, PlatformId),
        .. C128Graphics.CreateTargetProfiles(),
    ];

    internal static DescribedRetroPlatform Describe() => new(
        PlatformId,
        "CP/M (Z80)",
        "Text programs for CP/M on Z80 machines such as the Commodore 128 in Z80 mode, built with Z88DK.",
        [
            new RetroPlatformVersion("cpm-3", "CP/M 3.0 (Plus)", [
                new RetroHardwareSpec(
                    "c128-cpm", "Commodore 128 (Z80, CP/M 3)", "Zilog Z80 (Z80A 4 MHz)", 128,
                    "80-column text; ADM-31 console",
                    new GraphicsProfile(640, 200, 4, PaletteModel.Fixed),
                    CanBuildAndRun: true,
                    Notes: "Builds with Z88DK; supply a C128 CP/M system disk to run in VICE."),
            ]),
            .. C128Graphics.CreateVersions(C128Graphics.CreateTargetProfiles()),
        ],
        [
            new RetroProjectTemplate("hello", "Hello, CP/M", "A console program that prints to the terminal.", RetroSoftwareType.Desktop),
            new RetroProjectTemplate("portable-puzzle", "Switchboard puzzle", "A turn-based grid puzzle for the C128 CP/M console.", RetroSoftwareType.Game),
            PortableGameTemplate.Harbor,
            PortableGameTemplate.Watershed,
            PortableGameTemplate.Touchline,
            PortableGameTemplate.Depot,
            PortableGameTemplate.Hcm,
            .. PortableGameTemplate.TableGames,
        ],
        [RetroEditorIds.TextGameGraph]);
}
