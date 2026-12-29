using ClassicMacIde.Core.Platforms;
using ClassicMacIde.Core.Platforms.Dos;
using ClassicMacIde.Core.Platforms.Source;
using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Sound;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Building;

/// <summary>Creates the DOS build commands used by the IDE, export tool and project matrix.</summary>
public static class DosBuildCommands
{
    private const string TextGameBackend = "retro_game_dos.c";

    public static ToolCommand CreateIdeCommand(
        string projectDirectory,
        TargetProfile profile,
        DosToolchain tools,
        bool smokeTest,
        bool usePcem) =>
        CreatePowerShellCommand(projectDirectory, profile, tools, workingDirectory: "", smokeTest,
            noLaunch: (usePcem && !smokeTest) || profile.GraphicsBackendId == "compaq", dosboxPath: tools.DosboxPath);

    public static ToolCommand CreateMatrixCommand(string projectDirectory, TargetProfile profile, DosToolchain tools) =>
        CreatePowerShellCommand(projectDirectory, profile, tools, workingDirectory: projectDirectory,
            smokeTest: false, noLaunch: true, dosboxPath: null);

    public static ToolCommand CreateExportCommand(string repositoryRoot, string projectDirectory, TargetProfile profile) =>
        new("cmd.exe",
            ["/c", Path.Combine(repositoryRoot, "platforms", "dos", "runtime", "build.bat"), projectDirectory],
            projectDirectory, new Dictionary<string, string> { ["FREERTOSX86_DISPLAY"] = PcemInstall.DisplayBackendFor(profile) });

    /// <summary>Checks the full set of standalone source backends recognized by the IDE's DOS build.</summary>
    public static bool IsStandaloneGame(string sourceDirectory) =>
        HasSource(sourceDirectory, TextGameBackend) ||
        HasSource(sourceDirectory, "ss_mac.c") || HasSource(sourceDirectory, "ss_dos.c") ||
        HasSource(sourceDirectory, MacProjectSourceWriter.WordProcessorBackend) || HasSource(sourceDirectory, "wp_dos_text.c") ||
        HasSource(sourceDirectory, MacDesktopApps.TuneDeckBackend) || HasSource(sourceDirectory, MacDesktopApps.RetroLinkBackend) ||
        HasSource(sourceDirectory, DosTrackerProject.PlayerFile) || HasRidgefallSource(sourceDirectory) ||
        (Directory.Exists(sourceDirectory) && Directory.EnumerateFiles(sourceDirectory, "retro_gfx_*.c").Any());

    /// <summary>Checks the DOS text-game backend recognized by the project matrix.</summary>
    public static bool IsMatrixStandaloneGame(string projectDirectory) =>
        HasSource(Path.Combine(projectDirectory, GameWorkspace.SourceFolder), TextGameBackend);

    public static string GetProgramName(string sourceDirectory)
    {
        if (HasSource(sourceDirectory, DosTrackerProject.PlayerFile))
        {
            return DosTrackerProject.ProgramName;
        }

        return HasRidgefallSource(sourceDirectory) ? RidgefallProject.ProgramName : "FRTOSGUI.EXE";
    }

    private static ToolCommand CreatePowerShellCommand(
        string projectDirectory,
        TargetProfile profile,
        DosToolchain tools,
        string workingDirectory,
        bool smokeTest,
        bool noLaunch,
        string? dosboxPath)
    {
        var arguments = new List<string>
        {
            "-NoProfile", "-ExecutionPolicy", "Bypass", "-File", Path.Combine(tools.RuntimeDirectory!, "build-and-run.ps1"),
            "-ProjectDirectory", projectDirectory,
        };
        if (smokeTest)
        {
            arguments.Add("-SmokeTest");
        }

        if (noLaunch)
        {
            arguments.Add("-NoLaunch");
        }

        var environment = new Dictionary<string, string> { ["WATCOM"] = tools.WatcomDirectory! };
        if (tools.KernelDirectory is not null)
        {
            environment["FREERTOS_KERNEL"] = tools.KernelDirectory;
        }

        environment["FREERTOSX86_DISPLAY"] = PcemInstall.DisplayBackendFor(profile);
        if (dosboxPath is not null)
        {
            environment["DOSBOX_X"] = dosboxPath;
        }

        return new ToolCommand("powershell.exe", arguments, workingDirectory, environment);
    }

    private static bool HasRidgefallSource(string source) =>
        HasSource(source, RidgefallProject.EngineFile) || HasSource(source, RidgefallProject.CppEngineFile);

    private static bool HasSource(string source, string fileName) => File.Exists(Path.Combine(source, fileName));
}
