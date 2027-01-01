using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Platforms.Source;

public static partial class RetroMachines
{
    public const string PetId = PetMachine.Id;
}

/// <summary>The Commodore PET: text programs and games built with cc65 into a PRG file.</summary>
internal static class PetMachine
{
    internal const string Id = "pet";

    internal static RetroMachine Machine { get; } = new(Id, "Commodore PET",
        "Text programs and games for the Commodore PET, built with cc65 into a PRG file.",
        "BASIC 4", MachineToolchain.Cc65, MacArchitecture.Mos6502, "vice-pet",
        [
            new("pet-4032", "PET 4032 (40 columns, 32 KB)", "MOS 6502 1 MHz", 32, "40 x 25 text", 320, 200, 40, 25,
                "pet", ".prg", [], ["-model", "4032"], "Builds with cc65 and runs in VICE (xpet).")
            { Excluded = [SpreadsheetApp.TemplateId] },
            new("pet-8032", "PET 8032 (80 columns, 32 KB)", "MOS 6502 1 MHz", 32, "80 x 25 text", 640, 200, 80, 25,
                "pet", ".prg", [], ["-model", "8032"], "Builds with cc65 and runs in VICE (xpet). Programs use the left 40 columns.")
            { Excluded = [SpreadsheetApp.TemplateId] },
        ])
    {
        SpreadsheetTerminal = "ss_term_cc65.c",
        BasicTarget = new(
            "cbm", ["pet"], ["timer", "files"], "Commodore PET", RetroMachines.CpcId),
        CodeAssist = new(Cc65: true),
        SmokeSample = ("pet-4032", ClassicComputers.TextTemplateId, "main.c"),
        Disk = new(
            ProjectDiskImage.Commodore, ".prg",
            static (medium, label, name, data) => CommodoreFloppy.Create(medium, label!, name, data),
            "`LOAD\"*\",8,1` from the `.d64` and `RUN`, or start the `.prg` in an emulator.", Labelled: true),
    };
}
