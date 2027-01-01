using ClassicMacIde.Core.Building;
using ClassicMacIde.Core.Mac;
using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Platforms.Retro68;

internal static class Retro68BuildAdapter
{
    internal static MacBootSetup SelectBootSetup(string profileId, string imagesRoot, IReadOnlySet<string> existingPaths) =>
        MacBootDisks.Select(profileId, imagesRoot, existingPaths.Contains);

    internal static bool SupportsRun(TargetProfile profile, MacEmulator emulator) =>
        MacBuildRunCommand.IsSupportedCombination(profile, emulator);

    internal static bool SupportsGuestTest(MacEmulator emulator, bool standaloneGame, bool lvglForm) =>
        emulator == MacEmulator.MiniVmac && !standaloneGame && !lvglForm;

    internal static ToolCommand CreateIdeCommand(string workspaceRoot, TargetProfile profile, string sourceDirectory,
        string buildDirectory, string toolchain, IReadOnlyDictionary<string, string> environment, string? wslDistribution,
        MacEmulator emulator, MacBootSetup bootSetup, string? testRequestPath, string? telemetryPath,
        string? basiliskSerialA, string? basiliskSerialB) =>
        MacBuildCommands.CreateIdeCommand(workspaceRoot, profile, sourceDirectory, buildDirectory, toolchain,
            environment, wslDistribution, buildOnly: !bootSetup.IsComplete, testRequestPath, telemetryPath, emulator,
            emulator == MacEmulator.BasiliskII ? basiliskSerialA : null,
            emulator == MacEmulator.BasiliskII ? basiliskSerialB : null,
            bootSetup.DiskPath, bootSetup.RomPath);
}
