using ClassicMacIde.Core.Generation;
using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Platforms.Z88dk;
using ClassicMacIde.Core.Profiles;
using static ClassicMacIde.Core.Platforms.ToolDirectoryCatalog;

namespace ClassicMacIde.Core.Platforms.Source;

internal sealed class Trs80() : Z88dkTextMachine(Definition, name => RetroMachines.MainSource(Definition, name))
{
    internal const string PlatformId = "trs80";
    private const string EmulatorId = "trs80gp";
    private const string EmulatorVariable = "TRS80GP";
    private static readonly string[] Executables = ["trs80gp.exe", Path.Combine("windows", "trs80gp.exe")];

    private static readonly string[] Trs80Arguments =
        ["-clib=classic", "-subtype=none", "-pragma-define:CRT_ORG_CODE=0x3000", "-pragma-define:REGISTER_SP=0xF400", "-D__TRS80M4__", "-m"];

    internal static RetroMachine Definition { get; } =
        new(PlatformId, "TRS-80 Model 4 and 4P",
            "Text and block-graphics programs, games and a spreadsheet for the TRS-80 Model 4 and 4P, built with Z88DK into a self-booting disk and a /CMD file.",
            "Model 4 native mode (no DOS)", MachineToolchain.Z88dk, MacArchitecture.Z80, EmulatorId,
            [
                new("trs80-model4", "TRS-80 Model 4 (64 KB, disk)", "Z80A 4 MHz", 64, "80 x 24 text, 160 x 72 block graphics, monochrome", 640, 240, 80, 24,
                    "z80", ".bin", Trs80Arguments, ["-m4"], "Builds with Z88DK and boots from its own disk in trs80gp."),
                new("trs80-model4p", "TRS-80 Model 4P (64 KB, disk)", "Z80A 4 MHz", 64, "80 x 24 text, 160 x 72 block graphics, monochrome", 640, 240, 80, 24,
                    "z80", ".bin", Trs80Arguments, ["-m4p"], "The same disk as the Model 4; boots in trs80gp as a Model 4P."),
            ])
        {
            TextBackendOverride = "retro_game_trs80.c",
            SpreadsheetTerminal = "ss_term_trs80.c",
            RuntimeSources = ["trs80m4.h", "trs80m4.c", "trs80m4_disk.c"],
            AssetBudget = 12 * 1024,
            ReadRuntime = Resource,
            MainSource = Starter,
            Runner = new(EmulatorId, EmulatorVariable, EmulatorId, Executables, Trs80Media.LaunchOptions),
        };

    internal static Trs80 Create() => new();

    internal override string BasicUnsupportedReason => "RetroBASIC has no TRS-80 console yet.";

    internal override string SpreadsheetDescription =>
        "A working spreadsheet on the 80 x 24 screen of the Model 4 with VisiCalc-style slash commands, a text bar chart and sheets saved on the boot disk.";

    internal override IReadOnlyList<(string Resource, string Name)> SpreadsheetFiles { get; } =
        [("ss_trs80_file.c", "ss_trs80_file.c")];

    internal static FloppyMedium Floppy => Trs80Media.Medium;

    internal override DiskSupport Disk { get; } = new(Floppy, ".jv3", static (_, _, _, data) => data,
        "Insert the `.jv3` disk in drive 0 and reset.");

    internal override IReadOnlyList<ToolDirectoryDefinition> ToolDefinitions { get; } =
        [Exe(EmulatorId, EmulatorId, "Other 8-bit machines", "Folder with trs80gp.exe (or its windows subfolder), the TRS-80 emulator.",
            EmulatorVariable, Executables, root => NonEmpty(Local(root, EmulatorId)))];

    internal override string ToolDefinitionsBefore => "mame";

    public override (string ProfileId, string TemplateId, string File)? SmokeSample =>
        ("trs80-model4p", ClassicComputers.TextTemplateId, "main.c");

    public override string? Screenshot(string templateSlug) =>
        templateSlug == ClassicComputers.TextTemplateId ? "platforms/trs80-text-program.png" : null;

    protected override void AddBuildSteps(Z88dkToolchain z88dk, ToolCommand build, SourceBuildPlan.BuildRequest request,
        SourceBuildPlan.BuildActions actions)
    {
        var boot = Path.Combine(request.BuildDirectory, "trs80m4_boot.asm");
        actions.Files.Add(new BuildFile(boot, Resource("trs80m4_boot.asm").ReplaceLineEndings("\n")));
        var assembler = Path.Combine(z88dk.Home, "bin", OperatingSystem.IsWindows() ? "z88dk-z80asm.exe" : "z88dk-z80asm");
        actions.Steps.Add(new ToolCommand(assembler, ["-b", "-o" + Path.ChangeExtension(boot, ".boot"), boot],
            request.ProjectDirectory, build.Environment));
    }

    protected override string Package(MachineProfile profile, string program, List<Action> post)
    {
        var image = Trs80Media.RunPath(program);
        post.Add(() =>
        {
            Trs80Media.CheckSize(File.ReadLines(Path.ChangeExtension(program, ".map")));
            var boot = File.ReadAllBytes(Trs80Media.BootPath(Path.GetDirectoryName(program)!));
            // Sheets saved on the previous build's disk stay on the new one.
            var (disk, command) = Trs80Media.CreateMedia(boot, File.ReadAllBytes(program), File.Exists(image) ? File.ReadAllBytes(image) : null);
            File.WriteAllBytes(image, disk);
            File.WriteAllBytes(Trs80Media.CommandPath(program), command);
        });
        return image;
    }

    private static string Resource(string name)
    {
        using var stream = typeof(Trs80).Assembly.GetManifestResourceStream("ClassicMacIde.Trs80." + name)
            ?? throw new InvalidOperationException($"Missing TRS-80 runtime resource '{name}'.");
        using var reader = new StreamReader(stream);
        return reader.ReadToEnd();
    }

    private static string Starter(string title) => SourceTemplate.Render("trs80_main.c", new Dictionary<string, string>(StringComparer.Ordinal)
    {
        ["TITLE"] = title,
    });
}
