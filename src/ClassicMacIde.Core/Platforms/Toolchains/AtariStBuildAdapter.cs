using System.Globalization;
using ClassicMacIde.Core.Platforms.Source;

namespace ClassicMacIde.Core.Platforms.Toolchains;

internal sealed record AtariStCompilerInputs(string Executable, string? Sysroot, IReadOnlyDictionary<string, string>? Environment,
    bool LacksRuntime);

internal sealed record AtariStLvglSource(string Path, DateTime SourceStamp, DateTime ObjectStamp);

internal sealed record AtariStLvglInputs(IReadOnlyList<AtariStLvglSource> Sources, IReadOnlyList<string> Drivers, DateTime HeaderStamp);

internal static class AtariStBuildAdapter
{
    private static readonly string[] GemLibraries = ["-lgem"];

    public static string ProgramPath(string buildDirectory, string projectName) =>
        Path.Combine(buildDirectory, AtariSt.ProgramName(projectName).ToLowerInvariant() + ".prg");

    /// <summary>Returns the object folder to create before executing the commands, when the build uses one.</summary>
    public static (GccBuildCommands Commands, string? ObjectDirectory) Plan(AtariStCompilerInputs? compiler,
        string projectName, string profileId, string projectDirectory, string repositoryRoot, IReadOnlyList<string> sources,
        bool hasCpp, bool graphics, bool fps, bool hasCompatDirectory, bool gem, bool usesLvgl, AtariStLvglInputs? lvgl)
    {
        var buildDirectory = Path.Combine(projectDirectory, "build");
        var program = ProgramPath(buildDirectory, projectName);
        if (compiler is null)
        {
            return (new(program, [], [], ["the m68k-atari-mintelf GCC (extract it to .local-tools/atari-gcc or set ATARI_GCC_HOME)"]), null);
        }

        var missing = new List<string>();
        if (compiler.LacksRuntime)
        {
            missing.Add("the MinGW runtime the Atari ST compiler loads (install MSYS2 with mingw-w64-x86_64-gcc, or set Tools > Options > MinGW / GCC)");
        }

        var mono = AtariSt.IsMono(profileId);
        var defines = new List<string>();
        if (mono)
        {
            defines.Add("-DRETRO_ST_MONO=1");
        }
        if (AtariSt.IsSte(profileId))
        {
            defines.Add("-DRETRO_STE=1");
        }
        if (hasCompatDirectory)
        {
            defines.Add("-I" + Path.Combine(projectDirectory, "src", AtariStPanels.CompatFolder));
        }

        if (usesLvgl)
        {
            if (lvgl is null)
            {
                missing.Add(GccBuildCommands.MissingLvglSources);
                return (new(program, [], [], missing), null);
            }

            var (width, height) = LvglForms.WindowSize(AtariSt.Id, profileId);
            defines.AddRange([mono ? "-DLV_COLOR_DEPTH=1" : "-DLV_COLOR_DEPTH=8",
                "-DCS_GUI_WIDTH=" + width.ToString(CultureInfo.InvariantCulture),
                "-DCS_GUI_HEIGHT=" + height.ToString(CultureInfo.InvariantCulture)]);
            var folder = Path.Combine(buildDirectory, mono ? "lvgl-mono" : "lvgl-colour");
            var files = new List<BuildFile>();
            var commands = CreateLvglBuild(compiler, LvglForms.LvglDirectory(repositoryRoot), LvglForms.RuntimeDirectory(repositoryRoot),
                lvgl, [.. sources, .. lvgl.Drivers], folder, program, projectDirectory, defines, gem, files);
            return (new(program, commands, files, missing), folder);
        }

        if (hasCpp)
        {
            var folder = Path.Combine(buildDirectory, "obj");
            var commands = CreateCppBuild(compiler, sources, folder, program, projectDirectory, graphics, defines, gem, fps);
            return (new(program, commands, [], missing), folder);
        }

        return (new(program, [CreateBuild(compiler, sources, program, projectDirectory, graphics, defines, gem, fps)], [], missing), null);
    }

    private static string ObjectPath(string directory, string source) =>
        Path.Combine(directory, Path.GetFileNameWithoutExtension(source) + ".o");

    private static ToolCommand Run(AtariStCompilerInputs compiler, IReadOnlyList<string> arguments, string directory) =>
        new(compiler.Executable, arguments, directory, compiler.Environment);

    private static List<ToolCommand> CreateLvglBuild(
        AtariStCompilerInputs compiler, string lvglDirectory, string driverDirectory, AtariStLvglInputs lvgl,
        IReadOnlyList<string> sources,
        string objectDirectory, string outputPath, string projectDirectory, IReadOnlyList<string> defines, bool gem,
        List<BuildFile> files)
    {
        var libraries = compiler.Sysroot;
        var flags = new List<string>
        {
            "-m68000", "-Os", "-fomit-frame-pointer", "-std=gnu99", "-ffunction-sections", "-fdata-sections",
        };
        if (libraries is not null)
        {
            flags.AddRange(["-isystem", Path.Combine(libraries, "include"), "-B" + Path.Combine(libraries, "lib") + Path.DirectorySeparatorChar,
                "-L" + Path.Combine(libraries, "lib")]);
        }

        flags.AddRange(["-I" + driverDirectory, "-I" + lvglDirectory, "-I" + Path.Combine(lvglDirectory, "src"),
            "-I" + Path.Combine(projectDirectory, "src"), "-DLV_CONF_INCLUDE_SIMPLE", "-DLV_LVGL_H_INCLUDE_SIMPLE"]);
        flags.AddRange(defines);

        var objects = lvgl.Sources.Select(source => ObjectPath(objectDirectory, source.Path));
        var stale = lvgl.Sources.Where(source => source.ObjectStamp <= source.SourceStamp || source.ObjectStamp <= lvgl.HeaderStamp)
            .Select(source => source.Path).ToArray();

        var steps = new List<ToolCommand>();
        if (stale.Length > 0)
        {
            var list = objectDirectory + "-compile.rsp";
            files.Add(new BuildFile(list, ResponseFile(flags.Append("-w").Append("-c").Concat(stale))));
            steps.Add(Run(compiler, ["@" + list], objectDirectory));
        }

        var link = objectDirectory + "-link.rsp";
        var arguments = flags.Append("-Wl,--gc-sections").Append("-s").Append("-o").Append(outputPath)
            .Concat(sources).Concat(objects);
        if (gem) arguments = arguments.Append("-lgem");
        files.Add(new BuildFile(link, ResponseFile(arguments)));
        steps.Add(Run(compiler, ["@" + link], projectDirectory));
        return steps;
    }

    /// <summary>A GCC command file: one quoted argument per line, backslashes and quotes escaped.</summary>
    private static string ResponseFile(IEnumerable<string> arguments) =>
        string.Join('\n', arguments.Select(argument => "\"" + argument.Replace("\\", "\\\\").Replace("\"", "\\\"") + "\"")) + "\n";

    /// <summary>
    /// The steps of a program with C++ sources: every file is compiled by itself into <paramref name="objectDirectory"/>,
    /// and the C compiler links, so no C++ runtime library is needed.
    /// </summary>
    private static List<ToolCommand> CreateCppBuild(AtariStCompilerInputs compiler, IReadOnlyList<string> sources, string objectDirectory, string outputPath,
        string workingDirectory, bool graphics, IReadOnlyList<string> defines, bool gem = false, bool fps = false)
    {
        var build = CreateBuild(compiler, [], outputPath, workingDirectory, graphics, defines, gem, fps);
        // The flags of the plain C build, without its output, libraries and linker options.
        var link = build.Arguments.TakeWhile(argument => argument != "-o").Where(argument => argument != "-std=gnu99").ToArray();
        var compile = link.Where(argument => argument != "-s" && !argument.StartsWith("-L", StringComparison.Ordinal)).ToArray();
        var steps = new List<ToolCommand>();
        var objects = new List<string>();
        foreach (var source in sources)
        {
            var target = ObjectPath(objectDirectory, source);
            objects.Add(target);
            var cpp = CppSource.Is(source);
            var step = Run(compiler, [.. compile, .. cpp ? CppSource.Flags.Split(' ') : ["-std=gnu99"], "-c", source, "-o", target],
                workingDirectory);
            steps.Add(cpp ? step with { FileName = compiler.Executable.Replace("m68k-atari-mintelf-gcc", "m68k-atari-mintelf-g++", StringComparison.Ordinal) } : step);
        }

        steps.Add(Run(compiler, [.. link, "-o", outputPath, .. objects, .. gem ? GemLibraries : []], workingDirectory));
        return steps;
    }

    /// <param name="gem">Link GEMlib (the GEM applications).</param>
    private static ToolCommand CreateBuild(AtariStCompilerInputs compiler, IReadOnlyList<string> sources, string outputPath, string workingDirectory,
        bool graphics, IReadOnlyList<string> defines, bool gem = false, bool fps = false)
    {
        // The packaged GCC does not search the library folder by itself, so the headers and libraries are named.
        var libraries = compiler.Sysroot;
        string[] sysroot = libraries is not null
            ? ["-isystem", Path.Combine(libraries, "include"), "-B" + Path.Combine(libraries, "lib") + Path.DirectorySeparatorChar,
                "-L" + Path.Combine(libraries, "lib")]
            : [];
        string[] frameCounter = graphics && fps ? ["-DRETRO_FPS=1"] : [];
        return Run(compiler,
            ["-m68000", "-O2", "-fomit-frame-pointer", "-std=gnu99", "-s", .. sysroot, .. defines,
                .. GraphicsDefineHelper.Of(graphics), .. frameCounter, "-o", outputPath, .. sources, .. gem ? GemLibraries : []],
            workingDirectory);
    }
}
