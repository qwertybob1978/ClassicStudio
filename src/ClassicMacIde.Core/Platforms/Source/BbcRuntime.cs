using System.Text;
using ClassicMacIde.Core.Generation;

namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>
/// cc65 ships no BBC Micro library, so the build writes its own start-up code and linker configuration to
/// <c>build/</c> and links the program against cc65's <c>none</c> library. The program loads at $1900 (PAGE with a
/// disc filing system) and keeps its C stack below the MODE 7 screen at $7C00.
/// </summary>
internal static class BbcRuntime
{
    public const int LoadAddress = 0x1900;

    // The starter used the C# checkout line ending, while the assembly and config were explicitly LF.
    private const string StarterLineEnding = """


        """;

    public static string StartupSource { get; } = Read("bbc_crt0.s");
    public static string LinkerConfig { get; } = Read("bbc.cfg");

    /// <summary>The starter program: MODE 7 text through OSWRCH, a key through OSRDCH.</summary>
    public static string MainSource(string title)
    {
        const string name = "bbc_main.c";
        var text = Read(name);
        return StrictTemplate.Render(name, text[..^1].ReplaceLineEndings(StarterLineEnding),
            new Dictionary<string, string>(StringComparer.Ordinal) { ["TITLE"] = title });
    }

    private static string Read(string name)
    {
        using var stream = EmbeddedSource.Open(typeof(BbcRuntime).Assembly, "ClassicMacIde.Platforms.Source.Bbc." + name);
        using var reader = new StreamReader(stream, Encoding.UTF8, detectEncodingFromByteOrderMarks: false);
        return reader.ReadToEnd();
    }
}
