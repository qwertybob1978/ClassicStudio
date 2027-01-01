using ClassicMacIde.Core.Generation;
using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Platforms.Z88dk;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Platforms.Source;

internal sealed class Osborne() : Z88dkTextMachine(Definition, name => RetroMachines.MainSource(Definition, name))
{
    internal const string PlatformId = "osborne1";
    internal const string SingleProfile = "osborne1-sd";
    internal const string DoubleProfile = OsborneMedia.DoubleDensityProfileId;
    internal const int MemoryTop = OsborneMedia.MemoryTop;
    private const string EmulatorId = "mame-osborne1";
    private const string Instructions =
        "The disk has no CP/M system tracks. Boot your own CP/M disk in drive A, put this disk in drive B and type `B:` and the program's name.";

    internal static RetroMachine Definition { get; } =
        new(PlatformId, "Osborne 1",
            "Text programs, games and applications for the Osborne 1 under CP/M 2.2, built with Z88DK into a COM file and an Osborne floppy image.",
            "CP/M 2.2", MachineToolchain.Z88dk, MacArchitecture.Z80, EmulatorId,
            [
                new(SingleProfile, "Osborne 1 (single density)", "Z80A 4 MHz", 64, "52 x 24 text", 416, 240, 52, 24,
                    "cpm", ".com", ["-m"], [PlatformId], "Builds with Z88DK into a single-density (92 KB) disk; runs in MAME with your own ROMs."),
                new(DoubleProfile, "Osborne 1 (double-density upgrade)", "Z80A 4 MHz", 64, "52 x 24 text", 416, 240, 52, 24,
                    "cpm", ".com", ["-m"], [PlatformId], "The same program on a double-density (185 KB) disk, for machines with the upgrade."),
            ])
        {
            TextBackendOverride = "retro_game_osborne.c",
            SpreadsheetTerminal = "ss_term_osborne.c",
            MainSource = title => SourceTemplate.Render("osborne_main.c", new Dictionary<string, string>(StringComparer.Ordinal)
            {
                ["TITLE"] = title,
            }),
            Runner = new("MAME", "MAME", "mame", ["mame.exe"], Launch),
        };

    internal static Osborne Create() => new();

    internal static FloppyMedium SingleFloppy => OsborneMedia.SingleDensity;
    internal static FloppyMedium DoubleFloppy => OsborneMedia.DoubleDensity;

    internal override DiskSupport Disk { get; } = new(SingleFloppy, ".com",
        static (medium, _, name, program) => CreateDisk(name, program, medium == DoubleFloppy), Instructions)
    { Choices = [SingleFloppy, DoubleFloppy] };

    internal override BasicTargetSupport BasicTarget { get; } =
        new("osborne", [PlatformId, "osborne", "cpm"], ["sound", "files"], "Osborne 1", "atari-st");

    internal override CodeAssistTraits CodeAssist => new(Cpm: true);

    internal override ApplicationExamples Examples { get; } = new(
        "A WordStar-style word processor on the 52-column Osborne 1 screen, saving to the CP/M disk.",
        SingleProfile, null, static (files, _) =>
        {
            files["main.c"] = WordProcessorTemplate.Read("wp_cpm_main.c");
            files["wp_config.h"] = WordProcessorTemplate.Config("#define WP_CAPACITY 10000\r\n#define WP_TERM_OSBORNE");
        },
        "A working spreadsheet on the 52-column Osborne 1 screen with VisiCalc-style slash commands, saving to the CP/M disk.",
        "ss_term_osborne.c");

    public override (string ProfileId, string TemplateId, string File)? SmokeSample =>
        (SingleProfile, SpreadsheetApp.TemplateId, "main.c");

    internal static void CheckSize(string mapFile) => OsborneMedia.CheckSize(File.ReadLines(mapFile));

    protected override string Package(MachineProfile profile, string program, List<Action> post)
    {
        var image = OsborneMedia.RunPath(program);
        post.Add(() =>
        {
            CheckSize(Path.ChangeExtension(program, ".map"));
            File.WriteAllBytes(image, CreateDisk(Path.GetFileNameWithoutExtension(program), File.ReadAllBytes(program),
                OsborneMedia.IsDoubleDensity(profile.Id)));
        });
        return image;
    }

    private static byte[] CreateDisk(string name, byte[] program, bool doubleDensity)
    {
        var system = OsborneDisk.ReadSystemTracks(ToolDirectories.Environment(OsborneDisk.SystemDiskVariable), doubleDensity);
        return OsborneMedia.CreateDisk(name, program, doubleDensity, system);
    }

    private static (IReadOnlyList<string> Arguments, string Directory) Launch(
        string executable, string directory, string disk, IReadOnlyList<string> arguments)
    {
        var system = ToolDirectories.Environment(OsborneDisk.SystemDiskVariable);
        var availableSystem = File.Exists(system) ? system : null;
        return OsborneMedia.LaunchOptions(directory, disk, arguments, ToolDirectories.Environment("MAME_ROMS"), availableSystem,
            availableSystem is not null && File.Exists(disk) ? File.ReadAllBytes(disk) : null);
    }
}
