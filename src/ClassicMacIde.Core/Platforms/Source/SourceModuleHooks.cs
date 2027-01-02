using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Designer;
using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>
/// The screen, game fit and editors of a small home computer whose games are character or bitmap programs built from
/// editor documents, and whose form designer is petwin.
/// </summary>
internal sealed record SmallComputer(
    int Columns,
    int Rows,
    string MenuKey,
    Func<IReadOnlyList<int>> PetwinColours,
    Func<string, bool> SupportsForms,
    Func<string, string?, bool> Fits,
    IReadOnlyList<string> GameEditors)
{
    /// <summary>The files a form project needs besides petwin itself.</summary>
    public IReadOnlyList<string> PetwinFiles { get; init; } = [];
}

/// <summary>The RetroBASIC target of a module. <paramref name="Before"/> keeps its place in the lists of targets.</summary>
internal sealed record BasicTargetSupport(
    string Backend, string[] Names, string[] Capabilities, string DisplayName, string? Before,
    bool WindowTemplate = true, Func<string?, string?>? Unsupported = null)
{
    /// <summary>The hardware profiles the graphics statements draw on.</summary>
    public Func<string, bool>? HasGraphics { get; init; }

    /// <summary>The names of a hardware profile that is another machine than the platform, or null for the platform's own.</summary>
    public Func<string, (string[] Names, string DisplayName)?>? Variant { get; init; }
    internal string? GraphicalWindowSurface { get; init; }
}

/// <summary>What the code assistance knows about the module's compiler.</summary>
internal sealed record CodeAssistTraits(bool Cc65 = false, bool Petwin = false, bool Poke = false, bool Cpm = false)
{
    /// <summary>The graphical window toolkit and its text-mode twin.</summary>
    public bool GfxWin { get; init; }

    /// <summary>The Commodore KERNAL and SID helpers.</summary>
    public bool Commodore { get; init; }
}

/// <summary>
/// The character set of a module whose glyphs are not the Commodore ones: its default range and cell width, the bytes
/// its hardware expects and the comment the export describes them with.
/// </summary>
internal sealed record CharsetTraits(int First, int Count, int CellWidth, Func<byte[], byte[]> Encode, string CComment);

/// <summary>A module with a serial driver for the two-machine editions of the games.</summary>
internal sealed record LinkSupport(bool Graphics = true);

/// <summary>The native desktop and LVGL runtime a source platform supplies.</summary>
internal sealed record SourceDesktop(
    string Name, string ApplicationSuffix, string BackendSuffix, string ScreenDriver, int WordProcessorCapacity,
    Func<string, (int Width, int Height)> WindowSize, Action<Dictionary<string, string>> AddLibrary,
    Action<Dictionary<string, string>> AddFullScreenLvgl)
{
    internal string? ExtraDriver { get; init; }
    internal bool WeakHandlers { get; init; } = true;
    internal Func<string?, bool> SupportsLvgl { get; init; } = static _ => true;
    internal Func<string?, bool>? IsMono { get; init; }
    internal Func<string, string>? WindowProfile { get; init; }
    internal Action<Dictionary<string, string>>? AddWindowLvgl { get; init; }
}

/// <summary>Build planning for a designer platform that needs the full source context.</summary>
internal sealed record SourceModuleBuild(
    Func<SourceBuildPlan.BuildRequest, SourceBuildPlan.BuildActions, ModuleBuildResult> Plan,
    bool AllowsEmptySources = false);

internal sealed record ModuleBuildResult(string ProgramPath, string? RunPath = null, string? RunnerPlatformId = null);

/// <summary>The floppy a module's built program is put on.</summary>
internal sealed record DiskSupport(
    FloppyMedium Medium, string ProgramExtension,
    Func<FloppyMedium, CommodoreDiskLabel?, string, byte[], byte[]> Create, string RunInstructions, bool Labelled = false)
{
    /// <summary>The formats offered, when there is more than <see cref="Medium"/>.</summary>
    public IReadOnlyList<FloppyMedium>? Choices { get; init; }
    internal Func<string, string, string>? FindProgram { get; init; }
    internal Func<FloppyMedium, bool>? VariableSize { get; init; }
    internal Func<FloppyMedium, string, string, byte[], byte[]>? CreateFromProgram { get; init; }

    /// <summary>Where older builds left the program, relative to the project folder.</summary>
    internal string? LegacyBuiltFile { get; init; }

    /// <summary>Whether the bytes are a disk image of the platform's file system.</summary>
    internal Func<byte[], bool>? IsImage { get; init; }

    /// <summary>Makes the image of a medium other than <see cref="Medium"/> from the built program.</summary>
    internal Func<FloppyMedium, string, CancellationToken, Task<ProjectDiskImage>>? ConvertAsync { get; init; }
}

/// <summary>
/// The application examples of a module: a word processor, and a spreadsheet when it names a terminal layer.
/// <paramref name="ListedBefore"/> keeps the module's place in the list of word processor platforms.
/// </summary>
internal sealed record ApplicationExamples(
    string WordProcessorDescription,
    string DefaultProfileId,
    string? ListedBefore,
    Action<Dictionary<string, string>, string>? AddWordProcessor,
    string? SpreadsheetDescription = null,
    string? SpreadsheetTerminal = null,
    Func<string, bool>? OffersWordProcessor = null)
{
    /// <summary>The designer controls of the word processor, when it is a form; it may add files for the profile.</summary>
    public Func<Dictionary<string, string>, TargetProfile, IReadOnlyList<DesignerControl>>? Controls { get; init; }
    internal bool RequiresBuildableHardware { get; init; }
    internal Action<Dictionary<string, string>, Profiles.TargetProfile?>? ConfigureSpreadsheet { get; init; }
}

/// <summary>Executable discovery and launch options for a text-stage machine.</summary>
internal sealed record MachineEmulator(string DisplayName, string Variable, string Folder, string[] Executables,
    Func<string, string, string, IReadOnlyList<string>, (IReadOnlyList<string> Arguments, string Directory)> Launch,
    bool VariableIsFolder = false);
