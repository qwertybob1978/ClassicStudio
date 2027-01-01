using ClassicMacIde.Core.Building;
using ClassicMacIde.Core.Platforms.Dos;
using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>The hooks of MS-DOS (<see cref="DosRetroPlatform"/>).</summary>
internal static class DosModule
{
    private const string WordProcessorDescription =
        "An LVGL word processor with a toolbar, a page view and a status bar, built with Open Watcom. " +
        "Hercules and CGA 640 profiles.";

    internal static DiskSupport Disk { get; } = DosMedia.Create(BuiltFile);

    internal static DesignerModule Create() => new(DosRetroPlatform.PlatformId)
    {
        AssetOptions = new(
            JoystickBindings: true,
            Meshes: true,
            Animation: true,
            HexMaps: true,
            EntityScreen: (new Assets.EntityScreen(DosRetroPlatform.PlatformId, 320, 200), "amiga"))
        {
            PortabilityListedBefore = "amiga",
        },
        StaticAssetBudget = 128 * 1024,
        BindsMouse = true,
        SupportsSplit = true,
        Charset = new(0, 128, 8, data => (byte[])data.Clone(),
            "/* eight bytes per glyph, leftmost pixel in bit 7 (Hercules graphics) */"),
        PaletteModeId = "vga",
        TilesAlways = true,
        TilesWithoutCharsetFolder = true,
        CharsetForTerrainOnly = true,
        SoundUsesCharset = true,
        TerrainEditor = true,
        ExampleGamesNeedBuildableHardware = true,
        ExampleGamesListedBefore = "amiga",
        SpreadsheetHidesTitleBar = true,
        WordProcessor = new(
            WordProcessorDescription, "dos-8088-hercules", "amiga", WordProcessorTemplates,
            (files, templateId, profile) => new(WordProcessorTemplate.AddDosFiles(files, templateId, profile))),
        Spreadsheet = new(
            "A working spreadsheet for 640x480 VGA: toolbar, formula bar, mouse selection and a bar chart. " +
            "26 x 100 cells, double precision.",
            [("sheet.c", "sheet.c"), ("sheet.h", "sheet.h"), ("ss_dos.c", "ss_dos.c")])
        {
            ProfileFiles = profile => profile?.Id == HiResEditions.DosCompaq
                ? SpreadsheetApp.CompaqScreenFiles("ss_compaq_view.h")
                : [],
        },
        BasicTarget = new("dos", [DosRetroPlatform.PlatformId, "dos"],
            ["color", "sound", "timer", "files"],
            "MS-DOS", "amiga"),
        PlanBasic = PlanBasic,
        // The DOS build script of C projects builds the FreeRTOS GUI.
        NoCConsoleTemplate = true,
        CaptureSuffix = "dos-vga",
        DesktopPreview = templateId => templateId switch
        {
            WordProcessorTemplate.TemplateId => "apps/word-processor-dos-hercules.png",
            "spreadsheet" => "apps/spreadsheet-dos-vga.png",
            _ => null,
        },
        GraphicsBackendFor = hardwareId => hardwareId switch
        {
            // One backend source; the build selects the card with -DGFX_HERC / GFX_CGA2 / GFX_CGA4 / GFX_VGA.
            "dos-8088-hercules" or "dos-8088-cga-640" or "dos-8088-cga-320-palette0" or "dos-8088-cga-320-palette1"
                or "dos-80386-vga" or HiResEditions.DosVga or HiResEditions.DosCompaq => "retro_gfx_dos.c",
            _ => null,
        },
        RunsMarsConquest = true,
        RunsFlightGames = true,
        HasCppEditions = true,
        Link = new(),
        UsesGamePalette = true,
        HasRetroLinkAgent = true,
        HasNativePreview = true,
        ChoosesDosEmulator = true,
    };

    private static string BuiltFile(string output, string name) => Path.Combine(output,
        WatcomMediaAdapter.PcBuildCandidates.FirstOrDefault(candidate => File.Exists(Path.Combine(output, candidate))) ??
        WatcomMediaAdapter.DefaultProgramName);

    private static IReadOnlyList<RetroProjectTemplate> WordProcessorTemplates(RetroHardwareSpec hardware)
    {
        if (hardware.Id == HiResEditions.DosCompaq)
        {
            return [new RetroProjectTemplate(WordProcessorTemplate.TemplateId, "Word processor",
                "A word processor for the Compaq plasma panel, 640 x 400 in one bit: menus, a toolbar of pictures, a ruler, real " +
                "bold, italic and underlined text, find and replace and word count.", RetroSoftwareType.Desktop)];
        }

        var list = new List<RetroProjectTemplate>();
        if (hardware.CanBuildAndRun)
        {
            list.Add(new RetroProjectTemplate(WordProcessorTemplate.TemplateId, "Word processor", WordProcessorDescription,
                RetroSoftwareType.Desktop));
        }

        list.Add(new RetroProjectTemplate(
            WordProcessorTemplate.TextTemplateId, "Word processor (text mode)",
            "The same word processor in 80-column text mode with a menu bar and toolbar line: it runs on every PC display.",
            RetroSoftwareType.Desktop));
        return list;
    }

    private static SourceBuildPlan PlanBasic(string projectName, string stage, string projectDirectory, string profileId,
        Func<string, string?> environment) =>
        DosPlan(projectName, stage, DosOptions(projectDirectory, profileId), environment);

    /// <summary>The project's processor and coprocessor; a Hercules profile defaults to a V20 with an 8087.</summary>
    private static DosCompilerOptions DosOptions(string projectDirectory, string profileId)
    {
        var profile = FreeRTOSx86TargetProfiles.Hardware.FirstOrDefault(item => item.Id == profileId);
        return DosCompilerOptions.Load(projectDirectory, profile is null ? null : PcemInstall.DisplayBackendFor(profile));
    }

    /// <summary>The <c>wcl</c> switches of the choice, as in <c>platforms/dos/runtime/build.bat</c>.</summary>
    private static IEnumerable<string> DosSwitches(DosCompilerOptions options)
    {
        yield return options.Processor switch { DosProcessor.NecV20 => "-1", DosProcessor.Intel80286 => "-2", _ => "-0" };
        if (options.Coprocessor == DosCoprocessor.Auto) yield break;
        yield return options.Coprocessor == DosCoprocessor.None ? "-fpc" : "-fpi87";
        if (options.Coprocessor == DosCoprocessor.Intel80287) yield return "-fp2";
        if (options.Coprocessor == DosCoprocessor.Intel80387) yield return "-fp3";
    }

    /// <summary>Open Watcom, large memory model: the whole program in one call.</summary>
    private static SourceBuildPlan DosPlan(string projectName, string stage, DosCompilerOptions options, Func<string, string?> environment)
    {
        var name = SourceBuildPlan.ProgramNameFor(projectName).ToUpperInvariant();
        name = name.Length > 8 ? name[..8] : name;
        var program = Path.Combine(stage, "build", name + ".EXE");
        var configured = environment("WATCOM");
        var home = string.IsNullOrWhiteSpace(configured) ? @"C:\WATCOM" : configured;
        var compiler = new[] { "binnt64", "binnt" }.Select(folder => Path.Combine(home, folder, "wcl.exe")).FirstOrDefault(File.Exists);
        var steps = new List<ToolCommand>();
        var missing = new List<string>();
        if (compiler is null)
        {
            missing.Add("Open Watcom (set WATCOM to its folder)");
        }
        else
        {
            var sources = Directory.GetFiles(Path.Combine(stage, "src"), "*.c").Order(StringComparer.OrdinalIgnoreCase);
            steps.Add(new ToolCommand(
                compiler,
                // Named from the build folder: Open Watcom cannot take the full path of a folder with spaces in its name.
                ["-q", "-bt=dos", .. DosSwitches(options), "-ml", "-ox", "-k8192", "-fe=" + Path.GetFileName(program),
                    .. sources.Select(source => Path.GetRelativePath(Path.Combine(stage, "build"), source))],
                Path.Combine(stage, "build"),
                new Dictionary<string, string>
                {
                    ["WATCOM"] = home,
                    ["INCLUDE"] = Path.Combine(home, "h"),
                    ["PATH"] = Path.GetDirectoryName(compiler) + Path.PathSeparator + Environment.GetEnvironmentVariable("PATH"),
                }));
        }

        return new SourceBuildPlan([], [], steps, program, "dos-x86", missing);
    }
}
