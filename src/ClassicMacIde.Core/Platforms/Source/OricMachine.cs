using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Platforms.Source;

public static partial class RetroMachines
{
    public const string OricId = OricMachine.Id;
}

/// <summary>The Oric Atmos and Telestrat: text programs and games built with cc65 into a TAP tape file.</summary>
internal static class OricMachine
{
    internal const string Id = "oric";

    internal static RetroMachine Machine { get; } = new(Id, "Oric Atmos and Telestrat",
        "Text programs and games for the Oric Atmos and Telestrat, built with cc65 into a TAP tape file.",
        "Oric BASIC 1.1", MachineToolchain.Cc65, MacArchitecture.Mos6502, "oricutron",
        [
            new("oric-atmos", "Oric Atmos (48 KB)", "MOS 6502A 1 MHz", 48, "40 x 28 text, 8 colours", 240, 224, 40, 27,
                "atmos", ".tap", [], ["-ma"], "Builds with cc65; runs in Oricutron when you have installed it.")
            { Excluded = [SpreadsheetApp.TemplateId] },
            new("oric-telestrat", "Oric Telestrat", "MOS 6502A 1 MHz", 64, "40 x 28 text, 8 colours", 240, 224, 40, 27,
                "telestrat", ".tap", [], ["-mt"], "Builds with cc65; runs in Oricutron when you have installed it."),
        ])
    {
        SpreadsheetTerminal = "ss_term_cc65.c",
        BasicTarget = new(
            "atmos", ["oric"], ["timer"], "Oric", RetroMachines.CpcId),
        CodeAssist = new(Cc65: true),
        SmokeSample = ("oric-atmos", ClassicComputers.TextTemplateId, "main.c"),
        RunInstructions = "Load the `.tap` tape with `CLOAD\"\"`.",
    };
}
