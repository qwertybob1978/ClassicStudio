using ClassicMacIde.Core.Generation;

namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>Composes the DOS graphics backends from the common palette, font and input and audio code.</summary>
internal static class DosGraphicsSource
{
    public const string FileName = "retro_gfx_dos.c";
    private const string HiresFileName = "retro_gfx_dos_hires.c";
    private const string FontFileName = "retro_gfx_dos_font.inc";
    private const string IoFileName = "retro_gfx_dos_io.inc";
    private const string ResourcePrefix = "ClassicMacIde.Games.";

    private static readonly Lazy<string> Standard = new(() => Compose(FileName, highResolution: false));
    private static readonly Lazy<string> Hires = new(() => Compose(HiresFileName, highResolution: true));

    public static string Read(bool highResolution) => (highResolution ? Hires : Standard).Value;

    private static string Compose(string name, bool highResolution)
    {
        // The native source uses includes. The generated project carries their contents inside the backend file.
        var template = ReadResource(name)
            .Replace($"#include \"{FontFileName}\"", "/*@FONT@*/", StringComparison.Ordinal)
            .Replace($"#include \"{IoFileName}\"", "/*@IO@*/", StringComparison.Ordinal);
        return StrictTemplate.Render(name, template, new Dictionary<string, string>(StringComparer.Ordinal)
        {
            ["FONT"] = Part(FontFileName, highResolution),
            ["IO"] = Part(IoFileName, highResolution),
        });
    }

    private static string Part(string name, bool highResolution)
    {
        var code = ReadResource(name);
        if (highResolution) return code.TrimEnd();
        if (!code.EndsWith('\n')) throw new InvalidOperationException($"DOS source component '{name}' needs a final line break.");
        return code.EndsWith("\r\n", StringComparison.Ordinal) ? code[..^2] : code[..^1];
    }

    private static string ReadResource(string name) =>
        EmbeddedSource.ReadText(typeof(DosGraphicsSource).Assembly, ResourcePrefix + name);
}
