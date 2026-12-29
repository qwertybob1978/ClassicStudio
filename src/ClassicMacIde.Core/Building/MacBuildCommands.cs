using System.Text.RegularExpressions;
using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Mac;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Building;

/// <summary>Creates the Macintosh build commands used by the IDE, export tool and project matrix.</summary>
public static class MacBuildCommands
{
    public const string DefaultAppName = "DesignerForm";

    public static ToolCommand CreateIdeCommand(
        string workspaceRoot,
        TargetProfile profile,
        string sourceDirectory,
        string buildDirectory,
        string retro68Toolchain,
        IReadOnlyDictionary<string, string> environment,
        string? wslDistribution = null,
        bool buildOnly = false,
        string? testRequestPath = null,
        string? telemetryPath = null,
        MacEmulator emulator = MacEmulator.MiniVmac,
        string? basiliskSerialA = null,
        string? basiliskSerialB = null,
        string? diskImagePath = null,
        string? romImagePath = null)
    {
        var arguments = MacBuildRunCommand.CreatePowerShellArguments(
            profile, ScriptPath(workspaceRoot), sourceDirectory, buildDirectory, DefaultAppName,
            testRequestPath, telemetryPath, emulator, basiliskSerialA, basiliskSerialB, diskImagePath, romImagePath).ToList();
        if (buildOnly)
        {
            arguments.Add("-BuildOnly");
        }

        if (wslDistribution is not null and not "Ubuntu")
        {
            arguments.AddRange(["-WslDistribution", wslDistribution]);
        }

        arguments.AddRange(["-Retro68Toolchain", retro68Toolchain]);
        return new ToolCommand("powershell.exe", arguments, workspaceRoot, environment);
    }

    public static ToolCommand CreateExportCommand(
        string repositoryRoot,
        string projectDirectory,
        TargetProfile profile,
        string retro68Toolchain,
        IReadOnlyDictionary<string, string> environment) =>
        new("powershell.exe",
            [
                "-NoProfile", "-ExecutionPolicy", "Bypass", "-File", ScriptPath(repositoryRoot),
                "-TargetProfileId", profile.Id, "-SourceDirectory", Path.Combine(projectDirectory, "src"),
                "-BuildDirectory", Path.Combine(projectDirectory, "build"), "-AppName", DefaultAppName,
                "-Retro68Toolchain", retro68Toolchain, "-BuildOnly",
            ], projectDirectory, environment);

    public static ToolCommand CreateMatrixCommand(
        string repositoryRoot,
        string projectDirectory,
        string sourceDirectory,
        string appName,
        string wslDistribution,
        string retro68Toolchain) =>
        new("wsl.exe",
            [
                "-d", wslDistribution, "-e", "bash",
                ToWslPath(Path.Combine(repositoryRoot, "scripts", "wsl", "build-hello-mac.sh")),
                ToWslPath(sourceDirectory), ToWslPath(Path.Combine(projectDirectory, "build", "mac")),
                appName, retro68Toolchain,
            ], projectDirectory);

    public static string GetAppName(string cmakeContents) =>
        Regex.Match(cmakeContents, @"add_application\s*\(\s*(\w+)") is { Success: true } match
            ? match.Groups[1].Value
            : DefaultAppName;

    /// <summary>Converts a drive-qualified Windows path to its WSL mount path.</summary>
    public static string ToWslPath(string path) =>
        "/mnt/" + char.ToLowerInvariant(path[0]) + path[2..].Replace('\\', '/');

    private static string ScriptPath(string repositoryRoot) =>
        Path.Combine(repositoryRoot, "scripts", "windows", "build-and-run-mac-se.ps1");
}
