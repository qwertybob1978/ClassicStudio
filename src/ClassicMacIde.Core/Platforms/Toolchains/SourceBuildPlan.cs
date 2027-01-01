using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Platforms.Toolchains;

/// <summary>A file copy to do before the build steps run (for example the ProDOS template disk).</summary>
public sealed record BuildCopy(string Source, string Destination);

/// <summary>A small generated file to write before the build steps run (for example the BASIC STARTUP program).</summary>
public sealed record BuildFile(string Path, string Content);

/// <summary>
/// Everything needed to build one source-platform project: the steps to run, the program they produce, and what
/// is missing when the toolchain is incomplete.
/// </summary>
public sealed record SourceBuildPlan(
    IReadOnlyList<BuildCopy> Copies,
    IReadOnlyList<BuildFile> Files,
    IReadOnlyList<ToolCommand> Steps,
    string ProgramPath,
    string? RunnerPlatformId,
    IReadOnlyList<string> Missing,
    IReadOnlyList<Action>? PostSteps = null,
    string? RunPath = null,
    string? SystemDiskPath = null,
    string? CartridgePath = null)
{
    /// <summary>The file the emulator starts (the built program, or the disk image that holds it).</summary>
    public string EmulatorPath => RunPath ?? ProgramPath;

    public bool CanBuild => Missing.Count == 0;

    public static string ProgramNameFor(string projectName)
    {
        var name = new string(projectName.Where(char.IsAsciiLetterOrDigit).ToArray());
        return name.Length == 0 ? "program" : name;
    }

    /// <summary>
    /// Plans a build of <c>src/*.c</c> in <paramref name="projectDirectory"/> into <c>build/</c> for a source platform.
    /// Returns a plan whose <see cref="Missing"/> lists the absent tools when they are not installed.
    /// </summary>
    public static SourceBuildPlan Create(
        string platformId,
        string profileId,
        string projectName,
        string projectDirectory,
        string repositoryRoot,
        Func<string, string?>? environment = null)
    {
        var sourceDirectory = Path.Combine(projectDirectory, "src");
        var buildDirectory = Path.Combine(projectDirectory, "build");
        var sources = Directory.Exists(sourceDirectory)
            ? Directory.EnumerateFiles(sourceDirectory, "*.c").OrderBy(path => path, StringComparer.OrdinalIgnoreCase).ToArray()
            : [];
        // A C++ program (the C++ editions, or the user's own): its .cpp files are built next to the .c files.
        var cppSources = Directory.Exists(sourceDirectory)
            ? Directory.EnumerateFiles(sourceDirectory, "*.cpp").OrderBy(path => path, StringComparer.OrdinalIgnoreCase).ToArray()
            : [];
        if (cppSources.Length > 0 && Source.CppEditions.Supports(platformId))
        {
            sources = [.. sources, .. cppSources];
        }

        // A graphical portable game carries a retro_gfx_<platform>.c backend; it is built with -DRETRO_GRAPHICS=1.
        var graphics = sources.Any(path => Path.GetFileName(path).StartsWith("retro_gfx_", StringComparison.OrdinalIgnoreCase) &&
                                           !Path.GetFileName(path).Equals("retro_gfx_host.c", StringComparison.OrdinalIgnoreCase));
        var settings = environment ?? ToolDirectories.Environment;
        var fps = graphics && settings("RETRO_FPS") == "1";
        var name = ProgramNameFor(projectName);

        var missing = new List<string>();
        var copies = new List<BuildCopy>();
        var files = new List<BuildFile>();
        var post = new List<Action>();
        string? runPath = null;
        string? systemDisk = null;
        string? cartridge = null;
        var steps = new List<ToolCommand>();
        string program;
        string? runner = platformId;
        var request = new BuildRequest(platformId, profileId, name, projectDirectory, repositoryRoot, sourceDirectory,
            buildDirectory, sources, cppSources, graphics, fps, environment, settings);
        var actions = new BuildActions(copies, files, steps, missing, post);
        switch (platformId)
        {
            case var _ when (RetroPlatformCatalog.FindBuiltIn(platformId) as Source.SourceRetroPlatform)?.BuildPlanner is { } planner:
                program = planner.Plan(profileId, name, sources, projectDirectory, repositoryRoot, environment, missing, files, steps, post);
                break;

            case var _ when (RetroPlatformCatalog.FindBuiltIn(platformId) as Source.SourceRetroPlatform)?.PlanProgram is { } plan:
                program = plan(request, actions);
                (runPath, cartridge, runner) = (actions.RunPath, actions.Cartridge, actions.Runner ?? runner);
                break;

            case Dos.DosDesktopRetroPlatform.PlatformId:
                (program, runner) = PlanDosDesktop(request, actions);
                break;

            case AmigaPanelsPlatform.PlatformId:
                (program, runner) = PlanAmigaPanels(request, actions);
                break;

            case "cpm-z80":
                (program, runPath, systemDisk, runner) = PlanCpm(request, actions);
                break;

            case "amiga":
                program = PlanAmiga(request, actions);
                break;

            case Source.ClassicComputers.SpectrumId:
                program = Source.ClassicComputers.PlanBuild(profileId, name, sources, projectDirectory, repositoryRoot, environment, steps, missing);
                break;

            case Source.AtariSt.Id:
                program = PlanAtariSt(request, actions);
                break;

            case Source.AcornComputers.ArchimedesId:
            case Source.AcornComputers.RiscPcId:
                (program, runPath) = PlanRiscOs(request, actions);
                break;
            case Source.Msx.Id:
                program = Source.Msx.PlanBuild(profileId, name, sources, projectDirectory, repositoryRoot, environment, graphics,
                    steps, missing, post, ref runPath, ref runner);
                break;

            default:
                if (Source.RetroMachines.Find(platformId) is { } machine)
                {
                    program = Source.RetroMachines.PlanBuild(machine, profileId, name, sources, projectDirectory, repositoryRoot, environment, files, steps, missing);
                    runPath = Source.RetroMachines.DiskImage(machine, profileId, program, post);
                    break;
                }

                throw new ArgumentException($"Platform '{platformId}' has no source build.", nameof(platformId));
        }

        // MS-DOS Panels lists its programs in apps.cfg and Amiga Panels is built from the runtime's sources: a project of
        // either may have no C sources of its own.
        if (sources.Length == 0 && platformId != Dos.DosDesktopRetroPlatform.PlatformId && platformId != AmigaPanelsPlatform.PlatformId)
        {
            missing.Add("a C source file in the src folder");
        }

        return new SourceBuildPlan(copies, files, steps, program, runner, missing, post, runPath, systemDisk, cartridge);
    }

    /// <summary>What a platform module is given to plan its build.</summary>
    internal sealed record BuildRequest(
        string PlatformId, string ProfileId, string Name, string ProjectDirectory, string RepositoryRoot,
        string SourceDirectory, string BuildDirectory, string[] Sources, string[] CppSources, bool Graphics, bool Fps,
        Func<string, string?>? Environment, Func<string, string?> Settings);

    /// <summary>The parts of the plan a platform module adds to.</summary>
    internal sealed record BuildActions(
        List<BuildCopy> Copies, List<BuildFile> Files, List<ToolCommand> Steps, List<string> Missing, List<Action> Post)
    {
        /// <summary>What the emulator starts, when it is not the program.</summary>
        public string? RunPath { get; set; }

        public string? Cartridge { get; set; }

        /// <summary>The emulator platform, when it is not the project's.</summary>
        public string? Runner { get; set; }
    }

    private static (string Program, string? RunPath, string? SystemDisk, string? Runner) PlanCpm(BuildRequest request, BuildActions actions)
    {
        var name = request.Name;
        var projectDirectory = request.ProjectDirectory;
        var repositoryRoot = request.RepositoryRoot;
        var buildDirectory = request.BuildDirectory;
        var sources = request.Sources;
        var graphics = request.Graphics;
        var environment = request.Environment;
        var steps = actions.Steps;
        var missing = actions.Missing;
        var post = actions.Post;
        string program;
        string? runPath = null;
        string? systemDisk = null;
        string? runner;

        program = Path.Combine(buildDirectory, name.ToLowerInvariant() + ".com");
        runner = null;
        if (Z88dkToolchain.Locate(repositoryRoot, environment) is { } z88dk)
        {
            steps.Add(z88dk.CreateBuild("cpm", sources, program, projectDirectory, graphics));

            // The C128 boots the owner's CP/M 3 system disk (never shipped) in drive A and the program sits on a
            // generated 1581 data disk in drive B: run it with  B:  then the program name.
            systemDisk = LocateCpmSystemDisk(repositoryRoot, environment);
            if (systemDisk is not null)
            {
                var dataDisk = Path.Combine(buildDirectory, name.ToLowerInvariant() + ".d81");
                var cpmName = (name.Length > 8 ? name[..8] : name).ToUpperInvariant() + ".COM";
                post.Add(() => Cpm1581DataDisk.Create(dataDisk, [(cpmName, File.ReadAllBytes(program))]));
                runPath = dataDisk;
                runner = "c128";
            }
        }
        else
        {
            missing.Add("Z88DK (extract it to .local-tools/z88dk or set Z88DK_HOME)");
        }


        return (program, runPath, systemDisk, runner);
    }

    private static string PlanAtariSt(BuildRequest request, BuildActions actions)
    {
        var platformId = request.PlatformId;
        var profileId = request.ProfileId;
        var projectDirectory = request.ProjectDirectory;
        var repositoryRoot = request.RepositoryRoot;
        var sourceDirectory = request.SourceDirectory;
        var buildDirectory = request.BuildDirectory;
        var sources = request.Sources;
        var cppSources = request.CppSources;
        var graphics = request.Graphics;
        var fps = request.Fps;
        var environment = request.Environment;
        var files = actions.Files;
        var steps = actions.Steps;
        var missing = actions.Missing;
        string program;

        program = Path.Combine(buildDirectory, Source.AtariSt.ProgramName(request.Name).ToLowerInvariant() + ".prg");
        if (AtariStToolchain.Locate(repositoryRoot, environment) is { } atari)
        {
            var defines = new List<string>();
            if (Source.AtariSt.IsMono(profileId)) defines.Add("-DRETRO_ST_MONO=1");
            if (Source.AtariSt.IsSte(profileId)) defines.Add("-DRETRO_STE=1");
            // Sources shared with the DOS tracker include <dos.h> and <conio.h>: the project's stand-ins.
            var compat = Path.Combine(sourceDirectory, Source.AtariStPanels.CompatFolder);
            if (Directory.Exists(compat)) defines.Add("-I" + compat);
            var gem = sources.Any(path => File.ReadAllText(path).Contains("<gem.h>", StringComparison.Ordinal));
            if (atari.LacksRuntime)
            {
                missing.Add("the MinGW runtime the Atari ST compiler loads (install MSYS2 with mingw-w64-x86_64-gcc, or set Tools > Options > MinGW / GCC)");
            }

            if (AmigaGccToolchain.UsesLvgl(sources) && !HasLvglSources(repositoryRoot))
            {
                missing.Add(MissingLvglSources);
            }
            else if (AmigaGccToolchain.UsesLvgl(sources))
            {
                var mono = Source.AtariSt.IsMono(profileId);
                var (width, height) = Source.LvglForms.WindowSize(platformId, profileId);
                defines.AddRange([mono ? "-DLV_COLOR_DEPTH=1" : "-DLV_COLOR_DEPTH=8",
                "-DCS_GUI_WIDTH=" + width, "-DCS_GUI_HEIGHT=" + height]);
                var drivers = Source.LvglForms.DriverSources(platformId, sources, repositoryRoot);
                steps.AddRange(atari.CreateLvglBuild(
                    Source.LvglForms.LvglDirectory(repositoryRoot), Source.LvglForms.RuntimeDirectory(repositoryRoot),
                    Source.LvglForms.LvglSources(repositoryRoot), [.. sources, .. drivers],
                    Path.Combine(buildDirectory, mono ? "lvgl-mono" : "lvgl-colour"), program, projectDirectory, defines, gem, files));
            }
            else if (cppSources.Length > 0)
            {
                steps.AddRange(atari.CreateCppBuild(sources, Path.Combine(buildDirectory, "obj"), program, projectDirectory,
                    graphics, defines, gem, fps));
            }
            else
            {
                steps.Add(atari.CreateBuild(sources, program, projectDirectory, graphics, defines, gem, fps));
            }
        }
        else
        {
            missing.Add("the m68k-atari-mintelf GCC (extract it to .local-tools/atari-gcc or set ATARI_GCC_HOME)");
        }


        return program;
    }

    private static (string Program, string? RunPath) PlanRiscOs(BuildRequest request, BuildActions actions)
    {
        var platformId = request.PlatformId;
        var profileId = request.ProfileId;
        var name = request.Name;
        var projectDirectory = request.ProjectDirectory;
        var repositoryRoot = request.RepositoryRoot;
        var sourceDirectory = request.SourceDirectory;
        var buildDirectory = request.BuildDirectory;
        var sources = request.Sources;
        var graphics = request.Graphics;
        var environment = request.Environment;
        var files = actions.Files;
        var steps = actions.Steps;
        var missing = actions.Missing;
        var post = actions.Post;
        string program;
        string? runPath;

        var application = AcornPackage.ApplicationName(name);
        var runImage = Path.Combine(buildDirectory, "RunImage");
        program = Path.Combine(buildDirectory, application, "!RunImage,ff8");
        var disc = Path.Combine(buildDirectory, name.ToLowerInvariant() + ".adf");
        runPath = disc;
        if (AcornToolchain.Locate(environment) is { } riscosGcc)
        {
            var startup = Path.Combine(buildDirectory, "crt0.s");
            files.Add(new BuildFile(startup, Source.AcornComputers.StartupAssembler(platformId).ReplaceLineEndings("\n")));
            if (AmigaGccToolchain.UsesLvgl(sources) && !HasLvglSources(repositoryRoot))
            {
                missing.Add(MissingLvglSources);
            }
            else if (AmigaGccToolchain.UsesLvgl(sources))
            {
                var (width, height) = Source.LvglForms.WindowSize(platformId, profileId);
                steps.Add(riscosGcc.CreateLvglBuild(platformId, profileId,
                    Source.LvglForms.LvglDirectory(repositoryRoot), Source.LvglForms.RuntimeDirectory(repositoryRoot),
                    Source.LvglForms.LvglSources(repositoryRoot),
                    [.. sources, .. Source.LvglForms.DriverSources(platformId, sources, repositoryRoot)],
                    startup, Path.Combine(buildDirectory, "obj"), runImage, projectDirectory,
                    ["-DCS_GUI_WIDTH=" + width, "-DCS_GUI_HEIGHT=" + height], files));
            }
            else
            {
                steps.Add(riscosGcc.CreateBuild(platformId, profileId, sources, startup, Path.Combine(buildDirectory, "obj"),
                    runImage, projectDirectory, graphics));
            }
            var desktop = sources.Any(path => Path.GetFileName(path).Equals("riscos_wimp.c", StringComparison.OrdinalIgnoreCase));
            // The high-resolution games keep two 512 x 384 canvases and 16 x 16 tiles: more than the ordinary 640 KB slot.
            var slot = AmigaGccToolchain.UsesLvgl(sources) || Source.HiResEditions.IsHiResRiscOs(profileId)
                ? AcornPackage.LvglSlotKb : AcornPackage.DefaultSlotKb;
            var music = Source.RiscOsWimpApps.IsMusicProject(sourceDirectory);
            post.Add(() => AcornPackage.Write(runImage, buildDirectory, disc, name, desktop, DateTime.Now, slot,
                music ? Source.RiscOsWimpApps.SongFiles(projectDirectory) : null));
        }
        else
        {
            missing.Add("WSL with the GCCSDK APCS-26 compiler (set RISCOS_GCC to its prefix)");
        }


        return (program, runPath);
    }

    private static string PlanAmiga(BuildRequest request, BuildActions actions)
    {
        var profileId = request.ProfileId;
        var name = request.Name;
        var projectDirectory = request.ProjectDirectory;
        var repositoryRoot = request.RepositoryRoot;
        var buildDirectory = request.BuildDirectory;
        var sources = request.Sources;
        var graphics = request.Graphics;
        var fps = request.Fps;
        var environment = request.Environment;
        var settings = request.Settings;
        var steps = actions.Steps;
        var missing = actions.Missing;
        string program;

        program = Path.Combine(buildDirectory, name.ToLowerInvariant());
        if (AmigaGccToolchain.Locate(environment) is { } gcc)
        {
            var runtime = AmigaGccToolchain.LvglRuntimeDirectory(repositoryRoot);
            if (AmigaGccToolchain.UsesLvgl(sources) && File.Exists(Path.Combine(runtime, "build.sh")))
            {
                // LVGL form: the runtime supplies main(), the display driver and LVGL itself.
                steps.Add(gcc.CreateLvglBuild(runtime, projectDirectory, program,
                    kickstart13: profileId == Source.AmigaWorkbench.A500));
            }
            else
            {
                steps.Add(gcc.CreateBuild(sources, program, projectDirectory, graphics,
                    !Source.AmigaGraphics.MachineForProfile(profileId).BootsFromFolder, fps,
                    graphics && settings("RETRO_ASM_AMIGA_BLIT") == "1"));
            }
        }
        else
        {
            missing.Add("amiga-gcc in WSL (run .local-tools/amiga-build.sh to build it into ~/amiga/opt)");
        }


        return program;
    }

    private static (string Program, string? Runner) PlanAmigaPanels(BuildRequest request, BuildActions actions)
    {
        var name = request.Name;
        var projectDirectory = request.ProjectDirectory;
        var repositoryRoot = request.RepositoryRoot;
        var buildDirectory = request.BuildDirectory;
        var environment = request.Environment;
        var steps = actions.Steps;
        var missing = actions.Missing;
        var post = actions.Post;
        string program;
        string? runner;

        program = Path.Combine(buildDirectory, name.ToLowerInvariant() + ".adf");
        runner = "amiga";                   // WinUAE, booting the floppy the build writes
        if (AmigaGccToolchain.Locate(environment) is { } compiler)
        {
            var objects = Path.Combine(buildDirectory, "panels");
            steps.Add(AmigaPanelsBuild.CreateBuild(compiler, repositoryRoot, objects, projectDirectory));
            var floppy = program;
            post.Add(() => File.WriteAllBytes(floppy,
                AmigaPanelsPlatform.CreateFloppy(File.ReadAllBytes(Path.Combine(objects, "Panels")), projectDirectory)));
        }
        else
        {
            missing.Add("amiga-gcc in WSL (run .local-tools/amiga-build.sh to build it into ~/amiga/opt)");
        }


        return (program, runner);
    }

    private static (string Program, string? Runner) PlanDosDesktop(BuildRequest request, BuildActions actions)
    {
        var profileId = request.ProfileId;
        var projectDirectory = request.ProjectDirectory;
        var repositoryRoot = request.RepositoryRoot;
        var buildDirectory = request.BuildDirectory;
        var environment = request.Environment;
        var steps = actions.Steps;
        var missing = actions.Missing;
        string program;
        string? runner;

        program = Path.Combine(buildDirectory, "DWM.EXE");
        runner = "dos-x86";                 // DOSBox-X or PCem, as for the other DOS programs
        var script = Path.Combine(repositoryRoot, "platforms", "dos", "desktop", "build-desktop.ps1");
        var tools = Dos.DosToolchain.Locate([repositoryRoot], environment);
        missing.AddRange(tools.GetMissing(requiresKernel: true));
        if (!File.Exists(script)) missing.Add("the DOS desktop runtime (platforms/dos/desktop)");
        if (missing.Count == 0)
        {
            // "hercules" builds the drivers for every card, chosen at start; the 386 profile adds the 32-bit build.
            string[] processor = profileId == Dos.DosDesktopRetroPlatform.ProtectedProfileId ? ["-Cpu", "386"] : [];
            steps.Add(new ToolCommand("powershell.exe",
                ["-NoProfile", "-ExecutionPolicy", "Bypass", "-File", script, "-ProjectDirectory", projectDirectory,
                "-Display", profileId == Dos.DosDesktopRetroPlatform.CgaProfileId ? "cga640" : "hercules", .. processor],
                projectDirectory,
                new Dictionary<string, string> { ["WATCOM"] = tools.WatcomDirectory!, ["FREERTOS_KERNEL"] = tools.KernelDirectory! }));
        }


        return (program, runner);
    }

    private const string MissingLvglSources =
        "the LVGL sources of a ClassicStudio checkout (platforms/dos/runtime/third_party/lvgl-v8.3)";

    private static bool HasLvglSources(string repositoryRoot) =>
        Directory.Exists(Path.Combine(Source.LvglForms.LvglDirectory(repositoryRoot), "src"));

    /// <summary>
    /// Finds the CP/M 3 system disk (a .d71 image the owner supplies) via CPM128_SYSTEM_DISK or <c>.local-tools/cpm128</c>.
    /// </summary>
    public static string? LocateCpmSystemDisk(string repositoryRoot, Func<string, string?>? environment = null)
    {
        environment ??= ToolDirectories.Environment;
        var configured = environment("CPM128_SYSTEM_DISK");
        if (!string.IsNullOrWhiteSpace(configured) && File.Exists(configured))
        {
            return configured;
        }

        var folder = Path.Combine(repositoryRoot, ".local-tools", "cpm128");
        return Directory.Exists(folder)
            ? Directory.EnumerateFiles(folder, "*.d71", SearchOption.TopDirectoryOnly).OrderBy(path => path, StringComparer.OrdinalIgnoreCase).FirstOrDefault()
            : null;
    }
}
