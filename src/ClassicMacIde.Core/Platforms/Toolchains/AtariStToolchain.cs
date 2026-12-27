namespace ClassicMacIde.Core.Platforms.Toolchains;

/// <summary>
/// The m68k-atari-mintelf GCC (Thorsten Otto's MiNT toolchain) with MiNTLib and GEMlib. <see cref="Home"/> is the
/// folder that holds <c>bin/m68k-atari-mintelf-gcc.exe</c>; the libraries are in <c>m68k-atari-mintelf/sys-root/usr</c>.
/// </summary>
public sealed record AtariStToolchain(string Home)
{
    public const string EnvironmentVariable = "ATARI_GCC_HOME";

    private const string CompilerName = "m68k-atari-mintelf-gcc";

    public static AtariStToolchain? Locate(string repositoryRoot, Func<string, string?>? environment = null)
    {
        environment ??= ToolDirectories.Environment;
        var home = ToolLookup.FirstExisting(
            [environment(EnvironmentVariable), ToolLookup.LocalTools(repositoryRoot, "atari-gcc")],
            directory => File.Exists(Path.Combine(directory, "bin", CompilerName + ".exe")) ||
                         File.Exists(Path.Combine(directory, "bin", CompilerName)));
        return home is null ? null : new AtariStToolchain(home) { RuntimeDirectory = FindRuntime(home, repositoryRoot, environment) };
    }

    /// <summary>The DLL that shows where the MinGW runtime is; the compiler package does not carry it.</summary>
    private const string RuntimeMarker = "libgcc_s_seh-1.dll";

    /// <summary>
    /// The folder with the MinGW runtime DLLs the compiler loads (libgcc, libstdc++, winpthread, zlib, zstd), put on
    /// the compiler's PATH; null when it needs none or none was found.
    /// </summary>
    public string? RuntimeDirectory { get; init; }

    /// <summary>True when this Windows toolchain cannot start: it needs the MinGW runtime and there is none.</summary>
    public bool LacksRuntime => OperatingSystem.IsWindows() && RuntimeDirectory is null &&
        File.Exists(Compiler) && new FileInfo(Compiler).Length > 0 && !File.Exists(Path.Combine(Home, "bin", RuntimeMarker));

    private static string? FindRuntime(string home, string repositoryRoot, Func<string, string?> environment)
    {
        if (!OperatingSystem.IsWindows() || File.Exists(Path.Combine(home, "bin", RuntimeMarker))) return null;
        var mingw = environment("CMS_GCC"); // the IDE's MinGW setting: gcc.exe, its folder or the MinGW root
        if (File.Exists(mingw)) mingw = Path.GetDirectoryName(mingw);
        string?[] candidates =
        [
            mingw, mingw is null ? null : Path.Combine(mingw, "bin"),
            ToolLookup.LocalTools(repositoryRoot, "mingw64") is { } local ? Path.Combine(local, "bin") : null,
            @"C:\msys64\mingw64\bin", @"C:\mingw64\bin",
            .. (System.Environment.GetEnvironmentVariable("PATH") ?? "").Split(Path.PathSeparator, StringSplitOptions.RemoveEmptyEntries),
        ];
        return ToolLookup.FirstExisting(candidates, directory => File.Exists(Path.Combine(directory, RuntimeMarker)));
    }

    /// <summary>A compiler run, with the MinGW runtime on its PATH.</summary>
    private ToolCommand Run(IReadOnlyList<string> arguments, string workingDirectory) => new(
        Compiler, arguments, workingDirectory,
        RuntimeDirectory is null ? null : new Dictionary<string, string>
        {
            ["PATH"] = RuntimeDirectory + Path.PathSeparator + System.Environment.GetEnvironmentVariable("PATH"),
        });

    public string Compiler => Path.Combine(Home, "bin", OperatingSystem.IsWindows() ? CompilerName + ".exe" : CompilerName);

    /// <summary>
    /// The steps of an LVGL program: compile the LVGL sources that changed into <paramref name="objectDirectory"/> (one
    /// compiler run), then compile and link the drivers, the project and those objects. The command files the steps read
    /// are returned in <paramref name="files"/>.
    /// </summary>
    public IReadOnlyList<ToolCommand> CreateLvglBuild(
        string lvglDirectory, string driverDirectory, IReadOnlyList<string> lvglSources, IReadOnlyList<string> sources,
        string objectDirectory, string outputPath, string projectDirectory, IReadOnlyList<string> defines, bool gem,
        ICollection<BuildFile> files)
    {
        var libraries = Path.Combine(Home, "m68k-atari-mintelf", "sys-root", "usr");
        var flags = new List<string>
        {
            "-m68000", "-Os", "-fomit-frame-pointer", "-std=gnu99", "-ffunction-sections", "-fdata-sections",
        };
        if (Directory.Exists(libraries))
        {
            flags.AddRange(["-isystem", Path.Combine(libraries, "include"), "-B" + Path.Combine(libraries, "lib") + Path.DirectorySeparatorChar,
                "-L" + Path.Combine(libraries, "lib")]);
        }

        flags.AddRange(["-I" + driverDirectory, "-I" + lvglDirectory, "-I" + Path.Combine(lvglDirectory, "src"),
            "-I" + Path.Combine(projectDirectory, "src"), "-DLV_CONF_INCLUDE_SIMPLE", "-DLV_LVGL_H_INCLUDE_SIMPLE"]);
        flags.AddRange(defines);

        Directory.CreateDirectory(objectDirectory);
        var newestHeader = File.GetLastWriteTimeUtc(Path.Combine(driverDirectory, "lv_conf.h"));
        var objects = new List<string>();
        var stale = new List<string>();
        foreach (var source in lvglSources)
        {
            var target = Path.Combine(objectDirectory, Path.GetFileNameWithoutExtension(source) + ".o");
            objects.Add(target);
            var built = File.Exists(target) ? File.GetLastWriteTimeUtc(target) : DateTime.MinValue;
            if (built <= File.GetLastWriteTimeUtc(source) || built <= newestHeader) stale.Add(source);
        }

        var steps = new List<ToolCommand>();
        if (stale.Count > 0)
        {
            var list = objectDirectory + "-compile.rsp";
            files.Add(new BuildFile(list, ResponseFile(flags.Append("-w").Append("-c").Concat(stale))));
            steps.Add(Run(["@" + list], objectDirectory));
        }

        var link = objectDirectory + "-link.rsp";
        var arguments = flags.Append("-Wl,--gc-sections").Append("-s").Append("-o").Append(outputPath)
            .Concat(sources).Concat(objects);
        if (gem) arguments = arguments.Append("-lgem");
        files.Add(new BuildFile(link, ResponseFile(arguments)));
        steps.Add(Run(["@" + link], projectDirectory));
        return steps;
    }

    /// <summary>A GCC command file: one quoted argument per line, backslashes and quotes escaped.</summary>
    private static string ResponseFile(IEnumerable<string> arguments) =>
        string.Join('\n', arguments.Select(argument => "\"" + argument.Replace("\\", "\\\\").Replace("\"", "\\\"") + "\"")) + "\n";

    /// <summary>
    /// The steps of a program with C++ sources: every file is compiled by itself into <paramref name="objectDirectory"/>,
    /// and the C compiler links, so no C++ runtime library is needed.
    /// </summary>
    public IReadOnlyList<ToolCommand> CreateCppBuild(IReadOnlyList<string> sources, string objectDirectory, string outputPath,
        string workingDirectory, bool graphics, IReadOnlyList<string> defines, bool gem = false, bool fps = false)
    {
        var build = CreateBuild([], outputPath, workingDirectory, graphics, defines, gem, fps);
        // The flags of the plain C build, without its output, libraries and linker options.
        var link = build.Arguments.TakeWhile(argument => argument != "-o").Where(argument => argument != "-std=gnu99").ToArray();
        var compile = link.Where(argument => argument != "-s" && !argument.StartsWith("-L", StringComparison.Ordinal)).ToArray();
        Directory.CreateDirectory(objectDirectory);
        var steps = new List<ToolCommand>();
        var objects = new List<string>();
        foreach (var source in sources)
        {
            var target = Path.Combine(objectDirectory, Path.GetFileNameWithoutExtension(source) + ".o");
            objects.Add(target);
            var cpp = CppSource.Is(source);
            var step = Run([.. compile, .. cpp ? CppSource.Flags.Split(' ') : ["-std=gnu99"], "-c", source, "-o", target],
                workingDirectory);
            steps.Add(cpp ? step with { FileName = Compiler.Replace(CompilerName, "m68k-atari-mintelf-g++", StringComparison.Ordinal) } : step);
        }

        steps.Add(Run([.. link, "-o", outputPath, .. objects, .. gem ? new[] { "-lgem" } : []], workingDirectory));
        return steps;
    }

    /// <param name="gem">Link GEMlib (the GEM applications).</param>
    public ToolCommand CreateBuild(IReadOnlyList<string> sources, string outputPath, string workingDirectory,
        bool graphics, IReadOnlyList<string> defines, bool gem = false, bool fps = false)
    {
        // The packaged GCC does not search the library folder by itself, so the headers and libraries are named.
        var libraries = Path.Combine(Home, "m68k-atari-mintelf", "sys-root", "usr");
        string[] sysroot = Directory.Exists(libraries)
            ? ["-isystem", Path.Combine(libraries, "include"), "-B" + Path.Combine(libraries, "lib") + Path.DirectorySeparatorChar,
                "-L" + Path.Combine(libraries, "lib")]
            : [];
        string[] frameCounter = graphics && fps ? ["-DRETRO_FPS=1"] : [];
        return Run(
            ["-m68000", "-O2", "-fomit-frame-pointer", "-std=gnu99", "-s", .. sysroot, .. defines,
                .. GraphicsDefineHelper.Of(graphics), .. frameCounter, "-o", outputPath, .. sources, .. gem ? new[] { "-lgem" } : []],
            workingDirectory);
    }
}
