using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Platforms.Toolchains;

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
    IReadOnlyList<string> GameEditors);

/// <summary>The RetroBASIC target of a module. <paramref name="Before"/> keeps its place in the lists of targets.</summary>
internal sealed record BasicTargetSupport(
    string Backend, string[] Names, string[] Capabilities, string DisplayName, string? Before);

/// <summary>What the code assistance knows about the module's compiler.</summary>
internal sealed record CodeAssistTraits(bool Cc65 = false, bool Petwin = false);

/// <summary>The floppy a module's built program is put on.</summary>
internal sealed record DiskSupport(
    FloppyMedium Medium, string ProgramExtension, Func<string, byte[], byte[]> Create, string RunInstructions);

/// <summary>The application examples (spreadsheet and word processor) of a module.</summary>
internal sealed record ApplicationExamples(
    string SpreadsheetDescription,
    string SpreadsheetTerminal,
    string WordProcessorDescription,
    string DefaultProfileId,
    Action<Dictionary<string, string>, string> AddWordProcessor);
