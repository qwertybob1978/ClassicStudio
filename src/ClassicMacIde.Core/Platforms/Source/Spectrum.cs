using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Generation;
using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Platforms.Source;

public static partial class ClassicComputers
{
    public const string SpectrumId = Spectrum.Id;

    public static SourceRetroPlatform CreateSpectrum() => Spectrum.Create();

    public static string SpectrumMain(string templateId, string projectName) => Spectrum.Main(templateId, projectName);
}

/// <summary>The Sinclair ZX Spectrum: games, text programs and applications built with Z88DK into a TAP tape file.</summary>
internal static class Spectrum
{
    internal const string Id = "zx-spectrum";

    private const string Backend = "retro_gfx_spectrum.c";
    private const string TextBackend = "retro_game_spectrum.c";

    /// <summary>The Spectrum colours (bit 0 blue, bit 1 red, bit 2 green, plus 8 for BRIGHT) of petwin's 16 colour numbers.</summary>
    private static readonly int[] ColourMap = [0, 15, 2, 5, 3, 4, 1, 14, 6, 2, 10, 1, 1, 12, 9, 7];

    internal static SourceRetroPlatform Create()
    {
        var (meta, profiles) = ClassicComputers.Describe(
            Id, "ZX Spectrum",
            "Games, text programs, a spreadsheet and a word processor for the Sinclair ZX Spectrum, built with Z88DK into a TAP tape file.",
            new RetroPlatformVersion("sinclair-basic", "Sinclair BASIC ROM", [
                ClassicComputers.Hardware(ClassicComputers.Spectrum48, "ZX Spectrum 48K", "Zilog Z80A 3.5 MHz", 48, "32 x 24 text, 256 x 192, 15 colours", 256, 192, 4,
                    "Builds with Z88DK; runs in Fuse when you have installed it."),
                ClassicComputers.Hardware(ClassicComputers.Spectrum128, "ZX Spectrum 128K", "Zilog Z80A 3.55 MHz", 128, "32 x 24 text, 256 x 192, 15 colours", 256, 192, 4,
                    "The same program as the 48K build (the extra memory is not used); runs in Fuse when you have installed it."),
            ]),
            MacArchitecture.Z80);
        return new Module(meta, profiles);
    }

    internal static string Main(string templateId, string projectName) =>
        templateId == Petwin.PetwinFormSupport.FormTemplateId
            ? ClassicComputers.FormMain(projectName)
            : SourceTemplate.Render("spectrum_main.c", new Dictionary<string, string>(StringComparer.Ordinal)
            {
                ["COMMENT_TITLE"] = ClassicComputers.Title(projectName, 60),
                ["SCREEN_TITLE"] = ClassicComputers.Title(projectName, 30),
            });

    // HCM's picture library and Mars Conquest's world do not fit (or build for) the machine; HCM's text edition is laid
    // out for 40 columns and terminal art that was not adapted. The graphics edition of Lantern Reach passes the top of memory.
    private static bool Fits(string templateId, string? profileId)
    {
        var game = PortableGameTemplate.BaseId(templateId);
        if (game is PortableGameTemplate.HcmId or PortableGameTemplate.MarsId)
        {
            return false;
        }

        return !(PortableGameTemplate.IsGraphics(templateId) && game == FlightGameAssets.LanternId);
    }

    private static int PetwinColour(int colour)
    {
        var level = colour >= 8 ? 0xFF : 0xC0;
        return ((colour & 2) != 0 ? level << 16 : 0) | ((colour & 4) != 0 ? level << 8 : 0) | ((colour & 1) != 0 ? level : 0);
    }

    private static void AddWordProcessor(Dictionary<string, string> files, string profileId)
    {
        WordProcessorTemplate.SmallScreen(files, "ss_term_zx.c");
        files["zx_tape.c"] = WordProcessorTemplate.Read("zx_tape.c");
        files["zx_tape.h"] = WordProcessorTemplate.Read("zx_tape.h");
        files.Remove("wp_selftest.h");
        files["wp_config.h"] = WordProcessorTemplate.Config("#define WP_CAPACITY 6000", selfTest: false);
    }

    private sealed class Module(DescribedRetroPlatform meta, IReadOnlyList<TargetProfile> profiles)
        : SourceRetroPlatform(meta, profiles, Main, new ClassicComputerForms(32, 24))
    {
        // The sound advice has always named this machine by its ID.
        public override PlatformSoundProfile SoundProfile { get; } = new(Spectrum.Id, ["ay8910"], "ay8910", ExportsGameSound: true);

        internal override PlatformEditorSet EditorSet { get; } = new(Sprites: true, Tiles: true, Flow: false);

        internal override int? StaticAssetBudget => 12 * 1024;

        // MSX, which is not a module yet, follows this machine in the list of entity screens.
        internal override SourceAssetOptions AssetOptions { get; } = new(
            ByteSizedAssets: true, JoystickBindings: true, Meshes: true, Animation: true, HexMaps: true,
            EntityScreen: (new(Spectrum.Id, 256, 192), "msx"));

        internal override SmallComputer SmallComputer { get; } = new(
            32, 24, "BREAK",
            static () => [.. ColourMap.Select(PetwinColour)],
            ClassicComputers.SupportsForms, Fits, ClassicComputers.GraphicalGameEditors)
        {
            // The runtime reads its keyboard and draws through the terminal layer of the applications.
            PetwinFiles = Petwin.PetwinRuntime.SpectrumFileNames,
        };

        internal override string GraphicsBackendFile => Backend;

        internal override string TextBackendFile => TextBackend;

        internal override ClassicGameArt ClassicArt { get; } = new(
            new(SpectrumArt.Palette(), SpectrumArt.Reduce, SpectrumArt.Problems));

        internal override BasicTargetSupport BasicTarget { get; } = new(
            "spectrum", [Spectrum.Id, "spectrum"], ["color", "sound", "timer"], "ZX Spectrum", "msx");

        internal override CodeAssistTraits CodeAssist { get; } = new(Petwin: true);

        internal override DiskSupport Disk { get; } = new(
            ProjectDiskImage.SpectrumPlus3, ".tap", static (_, _, _, data) => Plus3Disk.Create(data),
            "Use the `.dsk` in a Spectrum +3, or load the `.tap` tape with `LOAD \"\"`.");

        internal override ApplicationExamples Examples { get; } = new(
            "A 32-column word processor for the ZX Spectrum: word wrap, mark, copy and paste, find and replace, styles, alignment and word count; documents are saved to tape.",
            ClassicComputers.Spectrum48, "atari-st", AddWordProcessor,
            SpreadsheetDescription: "A working spreadsheet for the Spectrum's 32-column screen with VisiCalc-style commands, a text bar chart and sheets saved to tape. Fixed-point numbers, 10 x 30 cells.",
            SpreadsheetTerminal: "ss_term_zx.c");

        internal override IReadOnlyList<(string Resource, string Name)> SpreadsheetFiles { get; } =
            [("zx_tape.c", "zx_tape.c"), ("zx_tape.h", "zx_tape.h"), ("ss_zx_file.c", "ss_zx_file.c")];

        // The self test reopens a file, which a tape cannot do by itself.
        internal override bool SpreadsheetSelfTest => false;

        internal override Func<string, string?> TemplatePreview => static template => template switch
        {
            WordProcessorTemplate.TemplateId => "apps/word-processor-zx-spectrum.png",
            "spreadsheet" => "apps/spreadsheet-zx-spectrum.png",
            "petwin-form" => "apps/petwin-form-zx-spectrum.png",
            _ => null,
        };

        public override string ImagePrefix => "zx";

        public override (string ProfileId, string TemplateId, string File)? SmokeSample =>
            (ClassicComputers.Spectrum48, ClassicComputers.TextTemplateId, "main.c");

        internal override Func<SourceBuildPlan.BuildRequest, SourceBuildPlan.BuildActions, string> PlanProgram => PlanBuild;
    }

    /// <summary>The Spectrum build: the steps and the missing tool; returns the tape the steps make.</summary>
    private static string PlanBuild(SourceBuildPlan.BuildRequest request, SourceBuildPlan.BuildActions actions)
    {
        var sources = request.Sources;
        var baseName = Path.Combine(request.BuildDirectory, request.Name.ToLowerInvariant());
        var tape = baseName + ".tap";
        var graphicsBuild = sources.Any(source => Path.GetFileName(source) == Backend);
        if (Z88dkToolchain.Locate(request.RepositoryRoot, request.Environment) is not { } z88dk)
        {
            actions.Missing.Add("Z88DK (extract it to .local-tools/z88dk or set Z88DK_HOME)");
            return tape;
        }

        // -create-app turns the binary into <name>.tap: a BASIC loader followed by the code.
        // Games: code from 24576 (not the default 32768) with the stack at the top of memory, 8 KB more for the program.
        var game = sources.Any(source => Path.GetFileName(source) is Backend or TextBackend);
        var compile = z88dk.CreateBuild("zx", sources, baseName + ".bin", request.ProjectDirectory, graphicsBuild);
        string[] options = [];
        if (game)
        {
            options = ["-zorg=24576", "-pragma-define:REGISTER_SP=65535", "-lndos"];
            if (request.ProfileId == ClassicComputers.Spectrum128) options = [.. options, "-DRETRO_SPEC_128"];
        }

        // The spreadsheet and word processor need more than the 32 KB above $8000 too: they load at $6000 and
        // keep the stack below the user-defined graphics.
        string[] memory = sources.Any(source => Path.GetFileName(source) == "zx_tape.c")
            ? ["-zorg=24576", "-pragma-define:REGISTER_SP=65368"]
            : [];
        actions.Steps.Add(compile with { Arguments = [compile.Arguments[0], .. options, .. compile.Arguments.Skip(1), .. memory, "-create-app"] });
        return tape;
    }
}
