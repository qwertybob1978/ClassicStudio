using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Platforms.Source;

public static partial class RetroMachines
{
    public const string Plus4Id = Plus4Machine.Id;
}

/// <summary>The Commodore Plus/4, C16 and C116: text programs and games built with cc65 into a PRG file.</summary>
internal static class Plus4Machine
{
    internal const string Id = "plus4";

    internal static RetroMachine Machine { get; } = new(Id, "Commodore Plus/4 and C16",
        "Text programs and games for the Commodore Plus/4, C16 and C116 (TED), built with cc65 into a PRG file.",
        "BASIC 3.5", MachineToolchain.Cc65, MacArchitecture.Mos6502, "vice-plus4",
        [
            new("plus4-pal", "Plus/4 (64 KB, PAL)", "MOS 8501 1.77 MHz", 64, "40 x 25 text, 121 colours (TED)", 320, 200, 40, 25,
                "plus4", ".prg", [], ["-model", "plus4pal"], "Builds with cc65 and runs in VICE (xplus4)."),
            new("c16-pal", "C16 (16 KB, PAL)", "MOS 7501 1.77 MHz", 16, "40 x 25 text, 121 colours (TED)", 320, 200, 40, 25,
                "c16", ".prg", [], ["-model", "c16pal"], "Builds with cc65 and runs in VICE (xplus4). Only about 12 KB for the program.")
            { Excluded = [PortableGameTemplate.HcmId, PortableGameTemplate.WatershedId, PortableGameTemplate.CryptDelveId, SpreadsheetApp.TemplateId] },
            new("c16-32k-pal", "C16 expanded to 32 KB (PAL)", "MOS 7501 1.77 MHz", 32, "40 x 25 text, 121 colours (TED)", 320, 200, 40, 25,
                "c16", ".prg", ["-C", "c16-32k.cfg"], ["-model", "c16pal", "-ramsize", "32"], "Builds with cc65 and runs in VICE (xplus4).")
            { Excluded = [PortableGameTemplate.HcmId, SpreadsheetApp.TemplateId] },
        ])
    {
        SpreadsheetTerminal = "ss_term_cc65.c",
        BasicTarget = new(
            "cbm", ["plus4"], ["color", "timer", "files"], "Plus/4 and C16", RetroMachines.CpcId),
        CodeAssist = new(Cc65: true),
        SmokeSample = ("plus4-pal", PortableGameTemplate.DepotId, "main.c"),
        Disk = new(
            ProjectDiskImage.Commodore, ".prg",
            static (medium, label, name, data) => CommodoreFloppy.Create(medium, label!, name, data),
            "`LOAD\"*\",8,1` from the `.d64` and `RUN`, or start the `.prg` in an emulator.", Labelled: true),
        SecondImagePrefix = "c16",
    };
}
