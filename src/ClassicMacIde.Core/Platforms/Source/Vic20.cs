using ClassicMacIde.Core.Generation;
using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Platforms.Source;

public static partial class ClassicComputers
{
    public const string Vic20Id = Vic20.Id;

    public static SourceRetroPlatform CreateVic20() => Vic20.Create();

    /// <summary>No printf and no stdio: the unexpanded VIC-20 has about 3.3 KB.</summary>
    public static string Vic20Main(string templateId, string projectName) => Vic20.Main(templateId, projectName);

    /// <summary>The name of xvic's <c>-memory</c> setting for a VIC-20 profile.</summary>
    public static string ViceMemory(string profileId) => Vic20.ViceMemory(profileId);

    /// <summary>
    /// The linker configuration of the two memory sizes cc65 ships none for: +3 KB (program from $0401, screen at $1E00)
    /// and +8 KB (program from $1201, BASIC memory ends at $4000).
    /// </summary>
    public static string Vic20LinkerConfig(string profileId) => Vic20.LinkerConfig(profileId);
}

/// <summary>The Commodore VIC-20: puzzle games, text programs, a word processor and forms, built with cc65 into a PRG file.</summary>
internal static class Vic20
{
    internal const string Id = "vic20";

    private const string TextBackend = "retro_game_vic20.c";

    /// <summary>The VIC-20 colours of petwin's 16 colour numbers (the machine has eight).</summary>
    private static readonly int[] Colours = [0x000000, 0xFFFFFF, 0xB62F2F, 0x80F0FF, 0xA040E0, 0x60F090, 0x6535F5, 0xF8F870];
    private static readonly int[] ColourMap = [0, 1, 2, 3, 4, 5, 6, 7, 7, 2, 2, 0, 6, 5, 6, 1];

    internal static SourceRetroPlatform Create()
    {
        var (meta, profiles) = ClassicComputers.Describe(
            Id, "Commodore VIC-20",
            "Two puzzle games and text programs for the Commodore VIC-20 in each memory configuration, and a word processor with the 32 KB cartridge, built with cc65 into a PRG file.",
            new RetroPlatformVersion("basic-v2", "BASIC V2", [
                Hardware(ClassicComputers.Vic20Unexpanded, "VIC-20, unexpanded (5 KB)", 5, "Loads at $1001; about 3.3 KB for code, data and stack."),
                Hardware(ClassicComputers.Vic20Ram3K, "VIC-20 + 3 KB RAM", 8, "Loads at $0401."),
                Hardware(ClassicComputers.Vic20Ram8K, "VIC-20 + 8 KB RAM", 13, "Loads at $1201; also runs with 16 KB or more."),
                Hardware(ClassicComputers.Vic20Ram32K, "VIC-20 + 32 KB RAM cartridge", 37, "Loads at $1201; program memory up to $7FFF."),
            ]),
            MacArchitecture.Mos6502);
        return new Module(meta, profiles);
    }

    private static RetroHardwareSpec Hardware(string id, string name, int ram, string notes) =>
        ClassicComputers.Hardware(id, name, "MOS 6502 1.11 MHz (PAL)", ram, "22 x 23 text (VIC)", 176, 184, 4,
            "Builds with cc65 and runs in VICE (xvic). " + notes);

    internal static string Main(string templateId, string projectName) =>
        templateId == Petwin.PetwinFormSupport.FormTemplateId
            ? ClassicComputers.FormMain(projectName)
            : ClassicComputers.Cc65Main(projectName, "Commodore VIC-20", 20);

    internal static string ViceMemory(string profileId) => profileId switch
    {
        ClassicComputers.Vic20Ram3K => "3k",
        ClassicComputers.Vic20Ram8K => "8k",
        ClassicComputers.Vic20Ram32K => "all",
        _ => "none",
    };

    internal static string LinkerConfig(string profileId)
    {
        var (start, end) = profileId == ClassicComputers.Vic20Ram3K ? (0x0401, 0x1E00) : (0x1201, 0x4000);
        return SourceTemplate.Render("vic20_linker.cfg", new Dictionary<string, string>(StringComparer.Ordinal)
        {
            ["HEADER_ADDRESS"] = (start - 2).ToString("X4", System.Globalization.CultureInfo.InvariantCulture),
            ["LOAD_ADDRESS"] = (start).ToString("X4", System.Globalization.CultureInfo.InvariantCulture),
            ["PROGRAM_ADDRESS"] = (start + 12).ToString("X4", System.Globalization.CultureInfo.InvariantCulture),
            ["PROGRAM_SIZE"] = (end - start - 12).ToString("X4", System.Globalization.CultureInfo.InvariantCulture),
        }).ReplaceLineEndings("\n");
    }

    // 22 x 23 characters: only the two puzzles have screens of that width. Depot Shift needs more than the 3 KB
    // expansion gives.
    private static bool Fits(string templateId, string? profileId)
    {
        var game = PortableGameTemplate.BaseId(templateId);
        return !PortableGameTemplate.IsGraphics(templateId) && (game == PortableGameTemplate.PuzzleId ||
            game == PortableGameTemplate.DepotId && profileId is ClassicComputers.Vic20Ram8K or ClassicComputers.Vic20Ram32K);
    }

    private static void AddWordProcessor(Dictionary<string, string> files, string profileId)
    {
        WordProcessorTemplate.SmallScreen(files, "ss_term_cc65.c");
        // Document bytes; each also has a style byte.
        files["wp_config.h"] = WordProcessorTemplate.Config("#define WP_CAPACITY 4000");
    }

    private sealed class Module(DescribedRetroPlatform meta, IReadOnlyList<TargetProfile> profiles)
        : SourceRetroPlatform(meta, profiles, Main, new ClassicComputerForms(22, 23))
    {
        public override ISourceBuildPlanner BuildPlanner { get; } = new BuildPlannerStrategy();

        internal override SmallComputer SmallComputer { get; } = new(
            22, 23, "F1", static () => [.. ColourMap.Select(colour => Colours[colour])],
            ClassicComputers.SupportsForms, Fits, [EditorIds.Data, EditorIds.Tests]);

        internal override string TextBackendFile => TextBackend;

        internal override BasicTargetSupport BasicTarget { get; } = new(
            "cbm", ["vic20", "vic"], ["color", "timer", "files"], "VIC-20", "msx", WindowTemplate: false,
            Unsupported: static profileId => profileId is ClassicComputers.Vic20Unexpanded or ClassicComputers.Vic20Ram3K
                ? "RetroBASIC needs a VIC-20 with at least 8 KB of extra memory: choose an 8 KB or 32 KB profile."
                : null);

        internal override CodeAssistTraits CodeAssist { get; } = new(Cc65: true, Petwin: true);

        internal override (ViceMachine Value, string? Before)? Vice => (new(Vic20.Id, "xvic.exe",
            static (profileId, program) => ["-default", "-memory", ViceMemory(profileId), "-autostart", program]), "altirra");

        internal override DiskSupport Disk { get; } = new(
            ProjectDiskImage.Commodore, ".prg",
            static (medium, label, name, data) => CommodoreFloppy.Create(medium, label!, name, data),
            "`LOAD\"*\",8,1` from the `.d64` and `RUN`, or start the `.prg` in an emulator.", Labelled: true);

        internal override ApplicationExamples Examples { get; } = new(
            // Only the 32 KB cartridge leaves room for the program (about 15 KB) and a document.
            "A 22-column word processor for a VIC-20 with the 32 KB RAM cartridge: word wrap, mark, copy and paste, find and replace and word count.",
            ClassicComputers.Vic20Ram32K, "atari-st", AddWordProcessor,
            OffersWordProcessor: static hardwareId => hardwareId == ClassicComputers.Vic20Ram32K);

        internal override Func<string, string?> TemplatePreview => static template => template switch
        {
            WordProcessorTemplate.TemplateId => "apps/word-processor-vic20.png",
            "petwin-form" => "apps/petwin-form-vic20.png",
            _ => null,
        };

        public override string? Screenshot(string templateSlug) =>
            templateSlug == ClassicComputers.TextTemplateId ? "platforms/vic20-unexpanded.png" : null;

        public override (string ProfileId, string TemplateId, string File)? SmokeSample =>
            (ClassicComputers.Vic20Unexpanded, ClassicComputers.TextTemplateId, "main.c");
    }

    private sealed class BuildPlannerStrategy : ISourceBuildPlanner
    {
        public string Plan(string profileId, string name, IReadOnlyList<string> sources, string projectDirectory,
            string repositoryRoot, Func<string, string?>? environment, List<string> missing,
            List<BuildFile> files, List<ToolCommand> steps, List<Action> post)
        {
            var buildDirectory = Path.Combine(projectDirectory, "build");
            var program = Path.Combine(buildDirectory, name.ToLowerInvariant() + ".prg");
            if (Cc65Toolchain.Locate(repositoryRoot, environment) is not { } cc65)
            {
                missing.Add("cc65 (extract it to .local-tools/cc65 or set CC65_HOME)");
                return program;
            }

            string[] config = [];
            if (profileId == ClassicComputers.Vic20Ram32K)
            {
                config = ["-C", "vic20-32k.cfg"];
            }
            else if (profileId is ClassicComputers.Vic20Ram3K or ClassicComputers.Vic20Ram8K)
            {
                var path = Path.Combine(buildDirectory, profileId + ".cfg");
                files.Add(new BuildFile(path, LinkerConfig(profileId)));
                config = ["-C", path];
            }

            var build = cc65.CreateBuild(Id, sources, program, projectDirectory);
            steps.Add(build with { Arguments = [.. build.Arguments.Take(2), .. config, .. build.Arguments.Skip(2)] });
            return program;
        }
    }
}
