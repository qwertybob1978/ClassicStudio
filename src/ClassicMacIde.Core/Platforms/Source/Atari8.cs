using ClassicMacIde.Core.Generation;
using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Platforms.Source;

public static partial class ClassicComputers
{
    public const string Atari8Id = Atari8.Id;

    public static SourceRetroPlatform CreateAtari8() => Atari8.Create();

    public static string Atari8Main(string templateId, string projectName) => Atari8.Main(templateId, projectName);

    /// <summary>The cc65 target of an Atari profile.</summary>
    public static string AtariTarget(string profileId) => Atari8.Target(profileId);
}

/// <summary>The Atari 400/800, XL and XE: games, text programs and applications built with cc65 into an XEX file.</summary>
internal static class Atari8
{
    internal const string Id = "atari8";

    private const string Backend = "retro_gfx_atari.c";
    private const string TextBackend = "retro_game_atari.c";

    internal static SourceRetroPlatform Create()
    {
        var (meta, profiles) = ClassicComputers.Describe(
            Id, "Atari 8-bit",
            "Games, text programs, a spreadsheet and a word processor for the Atari 400/800, XL and XE computers, built with cc65 into an XEX file.",
            new RetroPlatformVersion("atari-os", "Atari OS", [
                ClassicComputers.Hardware(ClassicComputers.Atari800XL, "Atari 800XL / 130XE (64 KB)", "MOS 6502C 1.77 MHz (PAL)", 64, "40 x 24 text (ANTIC/GTIA)", 320, 192, 2,
                    "Builds with cc65 (atarixl) and runs in Altirra with its built-in replacement OS."),
                ClassicComputers.Hardware(ClassicComputers.Atari800, "Atari 800 (48 KB)", "MOS 6502 1.79 MHz (NTSC)", 48, "40 x 24 text (ANTIC/GTIA)", 320, 192, 2,
                    "Builds with cc65 (atari) and runs in Altirra with its built-in replacement OS."),
            ]),
            MacArchitecture.Mos6502);
        return new Module(meta, profiles);
    }

    internal static string Main(string templateId, string projectName) =>
        templateId == Petwin.PetwinFormSupport.FormTemplateId
            ? ClassicComputers.FormMain(projectName)
            : ClassicComputers.Cc65Main(projectName, "Atari 8-bit", 36);

    internal static string Target(string profileId) => profileId == ClassicComputers.Atari800 ? "atari" : "atarixl";

    // The graphics editions of the two flight games do not link (272 and 332 bytes over), and Orbit Pinball and Metro
    // Planner overflow the 32 KB below the graphics screen. HCM and Mars Conquest fit neither way.
    private static bool Fits(string templateId, string? profileId)
    {
        var game = PortableGameTemplate.BaseId(templateId);
        if (game is PortableGameTemplate.HcmId or PortableGameTemplate.MarsId)
        {
            return false;
        }

        if (PortableGameTemplate.IsGraphics(templateId) &&
            (game == FlightGameAssets.LanternId || game == FlightGameAssets.ThistleId))
        {
            return false;
        }

        return game is not (PortableGameTemplate.PinballBaseId or PortableGameTemplate.MetroId);
    }

    private static void AddWordProcessor(Dictionary<string, string> files, string profileId)
    {
        WordProcessorTemplate.SmallScreen(files, "ss_term_cc65.c");
        // Document bytes; each also has a style byte. The limits are what is left of each machine's RAM.
        files["wp_config.h"] = WordProcessorTemplate.Config("#define WP_CAPACITY " + profileId switch
        {
            ClassicComputers.Atari800XL => "12000",
            ClassicComputers.Atari800 => "8000",
            _ => "4000",
        });
    }

    private sealed class Module(DescribedRetroPlatform meta, IReadOnlyList<TargetProfile> profiles)
        : SourceRetroPlatform(meta, profiles, Main, new ClassicComputerForms(40, 24))
    {
        public override ISourceBuildPlanner BuildPlanner { get; } = new BuildPlannerStrategy();

        public override PlatformSoundProfile SoundProfile { get; } = new(Atari8.Id, ["pokey"], "pokey", ExportsGameSound: true);

        internal override PlatformEditorSet EditorSet { get; } = new(Sprites: true, Tiles: true, Flow: false);

        internal override int? StaticAssetBudget => 12 * 1024;

        // Lists keep the Spectrum, which is not a module yet, behind this machine.
        internal override SourceAssetOptions AssetOptions { get; } = new(
            ByteSizedAssets: true, JoystickBindings: true, Meshes: true, Animation: true, HexMaps: true,
            EntityScreen: (new(Atari8.Id, 256, 192), ClassicComputers.SpectrumId));

        internal override SmallComputer SmallComputer { get; } = new(
            40, 24, "ESC",
            // The text screen has one ink on one paper (black, the window shadow, is not drawn).
            static () => [.. Enumerable.Range(0, 16).Select(colour => colour is 0 or Petwin.PetwinPalette.Blue ? 0x005E8A : 0x5FC0EA)],
            ClassicComputers.SupportsForms, Fits, ClassicComputers.GraphicalGameEditors);

        internal override string GraphicsBackendFile => Backend;

        internal override string TextBackendFile => TextBackend;

        internal override ClassicGameArt ClassicArt { get; } = new(
            new(Atari8Art.Colors, Atari8Art.Reduce, Atari8Art.Problems));

        internal override BasicTargetSupport BasicTarget { get; } = new(
            "atari", ["atari8", "atari"], ["sound", "timer", "files"], "Atari 8-bit", ClassicComputers.SpectrumId);

        internal override CodeAssistTraits CodeAssist { get; } = new(Cc65: true, Petwin: true);

        internal override DiskSupport Disk { get; } = new(
            ProjectDiskImage.Atari, ".xex", static (_, _, _, data) => AtariDisk.Create(data),
            "Boot the computer with the `.atr` in drive 1 and BASIC disabled, or load the `.xex` in an emulator.");

        internal override ApplicationExamples Examples { get; } = new(
            "A 40-column word processor for the Atari 8-bit: word wrap, mark, copy and paste, find and replace, styles, alignment and word count.",
            ClassicComputers.Atari800XL, ClassicComputers.SpectrumId, AddWordProcessor,
            SpreadsheetDescription: "A working spreadsheet for the Atari 40-column screen: VisiCalc-style commands and a text bar chart. Fixed-point numbers, 12 x 40 cells (800XL, 130XE) or 10 x 30 (Atari 800).",
            SpreadsheetTerminal: "ss_term_cc65.c");

        internal override Func<string, string?> TemplatePreview => static template => template switch
        {
            WordProcessorTemplate.TemplateId => "apps/word-processor-atari8.png",
            "spreadsheet" => "apps/spreadsheet-atari8.png",
            "petwin-form" => "apps/petwin-form-atari8.png",
            _ => null,
        };

        internal override IReadOnlyList<ToolDirectoryDefinition> ToolDefinitions =>
        [
            ToolDirectoryCatalog.Exe("altirra", "Altirra", "Atari and Spectrum", "Folder with Altirra64.exe or Altirra.exe.",
                "ALTIRRA", ["Altirra64.exe", "Altirra.exe"],
                root => ToolDirectoryCatalog.NonEmpty(ToolDirectoryCatalog.Local(root, "altirra"))),
        ];

        internal override string ToolDefinitionsBefore => "fuse";

        public override string ImagePrefix => "atari";

        public override (string ProfileId, string TemplateId, string File)? SmokeSample =>
            (ClassicComputers.Atari800XL, ClassicComputers.TextTemplateId, "main.c");
    }

    private sealed class BuildPlannerStrategy : ISourceBuildPlanner
    {
        public string Plan(string profileId, string name, IReadOnlyList<string> sources, string projectDirectory,
            string repositoryRoot, Func<string, string?>? environment, List<string> missing,
            List<BuildFile> files, List<ToolCommand> steps, List<Action> post)
        {
            var program = Path.Combine(projectDirectory, "build", name.ToLowerInvariant() + ".xex");
            if (Cc65Toolchain.Locate(repositoryRoot, environment) is not { } cc65)
            {
                missing.Add("cc65 (extract it to .local-tools/cc65 or set CC65_HOME)");
                return program;
            }

            var target = Target(profileId);
            string[] config = [];
            var graphics = sources.Any(source => Path.GetFileName(source) == Backend);
            if (graphics)
            {
                // The graphics screen and display list sit at $A000, below the OS text screen; a 1 KB C stack is enough.
                target = "atari";
                config = ["-Wl", "-D__RESERVED_MEMORY__=0x1C20", "-Wl", "-D__STACKSIZE__=0x400"];
            }

            var build = cc65.CreateBuild(target, sources, program, projectDirectory, graphics);
            steps.Add(build with { Arguments = [.. build.Arguments.Take(2), .. config, .. build.Arguments.Skip(2)] });
            return program;
        }
    }
}
