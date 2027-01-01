using ClassicMacIde.Core.Designer;
using ClassicMacIde.Core.Platforms.Toolchains;

namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>The hooks of the Macintosh (<see cref="MacRetroPlatform"/>).</summary>
internal static class MacModule
{
    private const string WordProcessorDescription =
        "A System 7 word processor: menu bar, toolbar of icon buttons, TextEdit styles, fonts and sizes, scroll bar, " +
        "Standard File dialogs, find and replace.";

    internal static DiskSupport Disk { get; } = new(
        ProjectDiskImage.Macintosh, ".dsk", static (_, _, _, program) => program,
        "Insert the disk in a Macintosh that has started from its own System disk, and open the application.")
    {
        Choices = [ProjectDiskImage.Macintosh, ProjectDiskImage.Macintosh400, ProjectDiskImage.Macintosh1440],
        // The build writes the disk image itself.
        FindProgram = static (output, _) => Path.Combine(output, "DesignerForm.dsk"),
        // Older projects were built into .build.
        LegacyBuiltFile = Path.Combine(".build", "DesignerForm.dsk"),
        // An HFS volume.
        IsImage = static image => image.AsSpan(1024, 2).SequenceEqual("BD"u8),
        ConvertAsync = ConvertAsync,
    };

    internal static DesignerModule Create() => new(StudioProject.DefaultPlatformId)
    {
        AssetOptions = new(
            Meshes: true,
            Animation: true,
            HexMaps: true,
            EntityScreen: (new Assets.EntityScreen(StudioProject.DefaultPlatformId, 512, 342), "dos-x86"))
        {
            PortabilityListedBefore = "dos-x86",
        },
        StaticAssetBudget = 256 * 1024,
        SupportsSplit = true,
        // The guest serial component targets the Modem and Printer ports.
        MaxBaud = 38400,
        PaletteModeId = "mac",
        TilesAlways = true,
        PacksMonochromeTiles = true,
        LevelRowPointerBytes = 4,
        ExampleGamesListedBefore = "dos-x86",
        WordProcessor = new(
            WordProcessorDescription, "mac-plus-68k", "dos-x86",
            hardware => hardware.CanBuildAndRun
                ? [new RetroProjectTemplate(WordProcessorTemplate.TemplateId, "Word processor", WordProcessorDescription,
                    RetroSoftwareType.Desktop)]
                : [],
            AddWordProcessor),
        Spreadsheet = new(
            "A working spreadsheet in a System 7 window: menu bar, toolbar, formula bar, scroll bars and a QuickDraw bar " +
            "chart. 26 x 100 cells, double precision.",
            [("sheet.c", "sheet.c"), ("sheet.h", "sheet.h"), ("ss_mac.c", "ss_mac.c")]),
        CaptureSuffix = "mac",
        DesktopPreview = templateId => templateId switch
        {
            WordProcessorTemplate.TemplateId => "apps/word-processor-mac-plus.png",
            "spreadsheet" => "apps/spreadsheet-mac-plus.png",
            "lvgl-form" => "mac-lvgl-form.png",
            _ => null,
        },
        GraphicsBackendFor = _ => "retro_gfx_mac.c",
        RunsMarsConquest = true,
        RunsFlightGames = true,
        HasCppEditions = true,
        Link = new(),
        HasRetroLinkAgent = true,
        HasMacCommands = true,
    };

    private static DesignerWordProcessorForm AddWordProcessor(
        Dictionary<string, string> files, string templateId, Profiles.TargetProfile profile)
    {
        files["wp_mac.c"] = WordProcessorTemplate.Read("wp_mac.c");
        files["wp_mac.r"] = WordProcessorTemplate.Read("wp_mac.r");
        files["wp_config.h"] = WordProcessorTemplate.Config("#define WP_CAPACITY 30000");
        return new([], new MacFormProperties(), "Word Processor");
    }

    private static async Task<ProjectDiskImage> ConvertAsync(FloppyMedium medium, string compiledPath, CancellationToken token)
    {
        if (medium == ProjectDiskImage.Macintosh400)
        {
            var original = ProjectDiskImage.Create(StudioProject.DefaultPlatformId, compiledPath, ProjectDiskImage.Macintosh);
            return new ProjectDiskImage(medium, HfsImageDeployer.CompactFloppy(original.Data, medium.Size), original.ProgramName);
        }
        if (medium != ProjectDiskImage.Macintosh1440)
            throw new ArgumentException("Select a Macintosh floppy format.", nameof(medium));

        var binary = Path.ChangeExtension(Path.GetFullPath(compiledPath), ".bin");
        if (!File.Exists(binary))
            throw new FileNotFoundException("Build the Macintosh application to create its MacBinary file before changing the disk size.", binary);
        var folder = Directory.CreateDirectory(Path.Combine(Path.GetDirectoryName(binary)!, ".floppy-" + Guid.NewGuid().ToString("N")));
        try
        {
            var path = Path.Combine(folder.FullName, "Application.dsk");
            await HfsImageDeployer.CreateApplicationImageAsync(path, binary, medium.Size / 1024, token);
            return ProjectDiskImage.Create(StudioProject.DefaultPlatformId, path, medium);
        }
        finally
        {
            folder.Delete(recursive: true);
        }
    }
}
