using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Platforms.Source;

public static partial class RetroMachines
{
    public const string BbcId = BbcMachine.Id;
}

/// <summary>The BBC Micro and Master 128: MODE 7 text programs and games built with cc65 into a bootable DFS disk.</summary>
internal static class BbcMachine
{
    internal const string Id = "bbc";

    internal static RetroMachine Machine { get; } = new(Id, "BBC Micro and Master 128",
        "MODE 7 text programs and games for the BBC Micro B and Master 128, built with cc65 into a bootable DFS disk.",
        "MOS 1.2 / 3.20", MachineToolchain.Cc65, MacArchitecture.Mos6502, "b-em",
        [
            new("bbc-b", "BBC Micro Model B (32 KB, disc)", "MOS 6512 2 MHz", 32, "MODE 7: 40 x 25 teletext", 320, 250, 40, 25,
                "none", ".bin", ["-D__BBC__"], ["-m3"], "Builds with cc65 and boots in B-em from an SSD disk. About 24 KB for the program.")
            { Excluded = [PortableGameTemplate.HcmId] },
            new("bbc-master128", "BBC Master 128", "65C12 2 MHz", 128, "MODE 7: 40 x 25 teletext", 320, 250, 40, 25,
                "none", ".bin", ["-D__BBC__"], ["-m10"], "The same program as the Model B build. Not seen running on a Master: B-em's autoboot did not start any disk there.")
            { Excluded = [PortableGameTemplate.HcmId] },
        ])
    {
        TextBackendOverride = "retro_game_bbc.c",
        BasicTarget = new(
            "bbc", ["bbc"], ["sound"], "BBC Micro", RetroMachines.CpcId, WindowTemplate: false),
        SmokeSample = ("bbc-b", ClassicComputers.TextTemplateId, "main.c"),
        MainSource = BbcRuntime.MainSource,
        PrepareCc65Build = PrepareBuild,
        CreateDiskImage = CreateImage,
        Disk = new(
            ProjectDiskImage.Bbc, ".bin", static (_, _, name, data) => DfsDisk.CreateBootDisk(name, data, BbcRuntime.LoadAddress),
            "Insert the `.ssd` in drive 0 and press Shift+Break."),
    };

    private static (IReadOnlyList<string> Sources, IReadOnlyList<string> Arguments) PrepareBuild(
        string buildDirectory, IReadOnlyList<string> sources, List<BuildFile> files)
    {
        var startup = Path.Combine(buildDirectory, "bbc_crt0.s");
        var config = Path.Combine(buildDirectory, "bbc.cfg");
        files.Add(new BuildFile(startup, BbcRuntime.StartupSource));
        files.Add(new BuildFile(config, BbcRuntime.LinkerConfig));
        return ([startup, .. sources], ["-C", config]);
    }

    private static string CreateImage(string program, List<Action> post)
    {
        var disk = Path.ChangeExtension(program, ".ssd");
        post.Add(() => File.WriteAllBytes(disk,
            DfsDisk.CreateBootDisk(Path.GetFileNameWithoutExtension(program), File.ReadAllBytes(program), BbcRuntime.LoadAddress)));
        return disk;
    }
}
