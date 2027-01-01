using ClassicMacIde.Core.Platforms.Z88dk;
using ClassicMacIde.Core.Profiles;
using static ClassicMacIde.Core.Platforms.ToolDirectoryCatalog;

namespace ClassicMacIde.Core.Platforms.Source;

internal sealed class Cpc() : Z88dkTextMachine(Machine, name => RetroMachines.MainSource(Machine, name))
{
    internal const string PlatformId = "cpc";
    internal const int MemoryTop = CpcMedia.MemoryTop;
    private const string EmulatorId = "caprice32";
    private const string EmulatorVariable = "CAPRICE32";
    private static readonly string[] Executables = ["cap32.exe"];

    private static readonly string[] CpcArguments =
        ["-subtype=dsk", "-create-app", "-m", "-Cz--blockname", "-CzGAME", "-lm"];

    internal static new RetroMachine Machine { get; } =
        new(PlatformId, "Amstrad CPC",
            "Mode 1 text programs, games and a spreadsheet for the Amstrad CPC, built with Z88DK into an AMSDOS disk image.",
            "AMSDOS / Locomotive BASIC", MachineToolchain.Z88dk, MacArchitecture.Z80, EmulatorId,
            [
                new("cpc6128", "Amstrad CPC6128 (128 KB, disc)", "Z80A 4 MHz", 128, "Mode 1: 40 x 25, 4 colours", 320, 200, 40, 25,
                    PlatformId, ".bin", CpcArguments, ["--override=system.model=2"], "Builds with Z88DK and runs in Caprice32 from a disk image."),
                new("cpc464", "Amstrad CPC464 (64 KB, DDI-1 disc)", "Z80A 4 MHz", 64, "Mode 1: 40 x 25, 4 colours", 320, 200, 40, 25,
                    PlatformId, ".bin", CpcArguments, ["--override=system.model=0"], "The same program as the CPC6128 build, loaded from disc."),
            ])
        {
            TextBackendOverride = "retro_game_cpc.c",
            SpreadsheetTerminal = "ss_term_cpc.c",
            Runner = new("Caprice32", EmulatorVariable, EmulatorId, Executables, CpcMedia.LaunchOptions),
        };

    internal static Cpc Create() => new();

    internal override BasicTargetSupport BasicTarget { get; } =
        new(PlatformId, [PlatformId], ["sound", "timer"], "Amstrad CPC", "atari-st");

    public override (string ProfileId, string TemplateId, string File)? SmokeSample =>
        ("cpc6128", SpreadsheetApp.TemplateId, "main.c");

    public override string RunInstructions => "Insert the `.dsk` and type `run\"game`.";

    public override IReadOnlyList<(string Name, byte[] Data)> SelectPublishedFiles(
        string program, string slug, IReadOnlyList<(string Name, byte[] Data)> files) =>
        files.Where(item => item.Name.EndsWith(".dsk", StringComparison.OrdinalIgnoreCase)).ToArray();

    internal override IReadOnlyList<ToolDirectoryDefinition> ToolDefinitions { get; } =
        [Exe(EmulatorId, "Caprice32", "Other 8-bit machines", "Folder with cap32.exe and its rom folder (the Amstrad CPC emulator).",
            EmulatorVariable, Executables, root => NonEmpty(Local(root, EmulatorId)))];

    internal override string ToolDefinitionsBefore => "mame";

    internal static void CheckSize(string mapFile) => CpcMedia.CheckSize(File.ReadLines(mapFile));

    protected override string Package(MachineProfile profile, string program, List<Action> post)
    {
        post.Add(() => CheckSize(Path.ChangeExtension(program, ".map")));
        return CpcMedia.RunPath(program);
    }
}
