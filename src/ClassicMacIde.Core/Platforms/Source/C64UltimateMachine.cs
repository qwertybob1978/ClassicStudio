using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Profiles;
using ClassicMacIde.Core.Sound;

namespace ClassicMacIde.Core.Platforms.Source;

public partial class SourceRetroPlatform
{
    public static SourceRetroPlatform CreateCommodore64Ultimate() => C64UltimateMachine.Create();
}

/// <summary>
/// The Commodore 64 Ultimate: the FPGA C64 with a programmable CPU clock (up to 48 MHz, 64 MHz on the Elite-II), an REU
/// of up to 16 MB and cartridge images that run from the device. It has its own platform and three hardware profiles;
/// its VIC-II graphics and SID sound are those of the C64, so its editors ask <see cref="C64Machine"/>.
/// </summary>
internal static class C64UltimateMachine
{
    internal const string Id = PlatformFamily.UltimateId;

    internal static SourceRetroPlatform Create() => new Module(Describe(),
    [
        Profile(PlatformFamily.UltimateU64, "Commodore 64 Ultimate / Ultimate 64 (1 to 48 MHz, REU)"),
        Profile(PlatformFamily.UltimateElite2, "Ultimate 64 Elite-II (1 to 64 MHz, REU)"),
        Profile(PlatformFamily.UltimateStock, "Commodore 64 Ultimate at 1 MHz, no REU"),
    ]);

    private static TargetProfile Profile(string id, string name) =>
        SourceRetroPlatform.Profile(id, name, MacArchitecture.Mos6502, 320, 200, DisplayColorMode.Color, 4, Id);

    internal static DescribedRetroPlatform Describe() => new(
        Id,
        "Commodore 64 Ultimate",
        "Games and tools for the Commodore 64 Ultimate (Ultimate 64): a C64 in an FPGA with a turbo CPU clock up to 48 MHz, a 16 MB REU and cartridge images, built with cc65. " +
        "The runtime modules for turbo, REU, banking and frame pacing ship with every project.",
        [
            new RetroPlatformVersion("c64u-firmware", "Ultimate firmware 3.12 or newer", [
                Hardware(
                    PlatformFamily.UltimateU64, "Commodore 64 Ultimate / Ultimate 64", "MOS 6510 compatible, 1 to 48 MHz",
                    "VIC-II 320x200, 16 fixed colors, 8 hardware sprites; REU up to 16 MB",
                    "Builds with cc65 (-DC64U=1) and runs in VICE with a 16 MB REU (VICE does not emulate the turbo registers) or on the device through the REST API."),
                Hardware(
                    PlatformFamily.UltimateElite2, "Ultimate 64 Elite-II", "MOS 6510 compatible, 1 to 64 MHz",
                    "VIC-II 320x200, 16 fixed colors, 8 hardware sprites; REU up to 16 MB",
                    "As the U64 with the speed table of the Elite-II (top speed 64 MHz); the build defines U64_BOARD_ELITE2."),
                Hardware(
                    PlatformFamily.UltimateStock, "Commodore 64 Ultimate at 1 MHz, no REU", "MOS 6510 compatible, 1 MHz",
                    "VIC-II 320x200, 16 fixed colors, 8 hardware sprites",
                    "Behaves as a PAL C64 with the Ultimate's deployment: the compatible build of a game."),
            ]),
        ],
        C64Machine.Templates(),
        C64Machine.Editors());

    private static RetroHardwareSpec Hardware(string id, string name, string cpu, string video, string notes) => new(
        id, name, cpu, 64, video,
        new GraphicsProfile(320, 200, 4, PaletteModel.Fixed, HardwareSprites: true, TileWidth: 8, TileHeight: 8),
        CanBuildAndRun: true,
        Notes: notes);

    /// <summary>
    /// The emulated Ultimate hardware: a 16 MB REU (the stock profile has none). VICE does not emulate the Ultimate's turbo
    /// registers ($D030/$D031), so the turbo calls are accepted and ignored: the program runs at 1 MHz (use warp to test speed).
    /// </summary>
    internal static IReadOnlyList<string> ViceArguments(string profileId) =>
        profileId == PlatformFamily.UltimateStock ? [] : ["-reu", "-reusize", "16384"];

    private static string? Preview(string slug) =>
        slug == "mars-conquest" ? "overview/mars-conquest-ultimate-title.png" : C64Machine.Preview(slug);

    private static string PlanProgram(SourceBuildPlan.BuildRequest request, SourceBuildPlan.BuildActions actions) =>
        CommodoreBuild.Plan(request, actions, ultimate: true);

    private sealed class Module(DescribedRetroPlatform meta, IReadOnlyList<TargetProfile> profiles)
        : C64Machine.CommodoreModule(meta, profiles)
    {
        internal override Func<SourceBuildPlan.BuildRequest, SourceBuildPlan.BuildActions, string> PlanProgram => C64UltimateMachine.PlanProgram;

        // No game sound chip of its own: the sound editors ask the C64 through the platform family.
        public override PlatformSoundProfile SoundProfile { get; } =
            new("Commodore 64/128", ["sid6581", "sid8580"], string.Empty, ExportsGameSound: true)
            {
                SidTracker = true,
                Sids = 8,
                SidCounts = SidLayout.AllowedCounts,
                RecordingArguments = ["-reu", "-reusize", "16384"],
            };

        internal override BasicTargetSupport BasicTarget { get; } = Basic(["c64u", "c64"], "Commodore 64 Ultimate");

        internal override ApplicationExamples Examples { get; } =
            C64Machine.Examples(PlatformFamily.UltimateU64, static _ => true);

        internal override Func<string, string?> TemplatePreview => Preview;

        internal override Func<TargetProfile, bool> SupportsPetwin => static profile => IsTextDisplay(profile);

        internal override Func<string, IReadOnlyList<string>> ViceHardwareArguments => ViceArguments;

        public override bool RunsOnHardware => true;

        public override string EmulatorNote =>
            "VICE does not emulate the Ultimate's turbo registers: the program runs at 1 MHz here (use warp to test speed). Run on hardware to measure it.";

        // The runtime modules of the Ultimate (turbo, REU, banking, overlays, frame pacing) are part of the project.
        protected override void AddEditionRuntime(Dictionary<string, string> files, string templateId, TargetProfile profile)
        {
            foreach (var (fileName, content) in UltimateRuntime.Files())
            {
                files[fileName] = content;
            }
        }
    }
}
