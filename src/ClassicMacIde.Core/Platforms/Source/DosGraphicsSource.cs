using System.Globalization;
using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Common;
using ClassicMacIde.Core.Generation;
using ClassicMacIde.Core.Platforms.Dos;

namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>Composes the DOS graphics backends from the common palette, font and input and audio code.</summary>
internal static class DosGraphicsSource
{
    public const string FileName = "retro_gfx_dos.c";
    private const string HiresFileName = "retro_gfx_dos_hires.c";
    private const string FontFileName = "retro_gfx_dos_font.inc";
    private const string IoFileName = "retro_gfx_dos_io.inc";
    private const string ResourcePrefix = "ClassicMacIde.Games.";
    private const string PaletteFileName = "palette.cmspal";
    private const string PaletteHeaderName = "dos_palette.h";
    private const string PaletteInclude = "#include \"" + PaletteHeaderName + "\"";
    private const string RgbTableDeclaration = "static const unsigned char gfx_rgb[16][3] = {";

    private static readonly Lazy<string> DefaultRgbTable = new(() =>
    {
        var font = ReadResource(FontFileName).ReplaceLineEndings("\n");
        var start = font.IndexOf(RgbTableDeclaration, StringComparison.Ordinal);
        return font[start..(font.IndexOf("};", start, StringComparison.Ordinal) + 2)];
    });

    private static PaletteCapabilities Vga => PaletteCapabilities.For(DosRetroPlatform.PlatformId);

    private static readonly Lazy<string> Standard = new(() => Compose(FileName, highResolution: false));
    private static readonly Lazy<string> Hires = new(() => Compose(HiresFileName, highResolution: true));

    public static string Read(bool highResolution) => (highResolution ? Hires : Standard).Value;

    public static void AddPalette(Dictionary<string, string> files)
    {
        if (!files.TryGetValue(FileName, out var backend) || HasOwnPalette(backend))
        {
            return;
        }
        var withPalette = UsePaletteHeader(backend);
        if (withPalette == backend)
        {
            return;
        }

        // The original DAC writes truncate the 8-bit values. Seed the editor with those exact 6-bit levels.
        var mode = Vga;
        var rgb = DefaultRgbTable.Value[RgbTableDeclaration.Length..]
            .Split(['{', '}', ',', ' ', '\n', ';'], StringSplitOptions.RemoveEmptyEntries)
            .Select(channel => mode.Expand(byte.Parse(channel, CultureInfo.InvariantCulture) >> 2))
            .Chunk(3).Select(channels => new ClassicMacRgbColor(channels[0], channels[1], channels[2]));
        var palette = new PaletteDocument(DosRetroPlatform.PlatformId, mode.ModeId, rgb);
        files[PaletteFileName] = palette.ToJson();
        files[PaletteHeaderName] = PaletteHeader(palette);
        files[FileName] = withPalette;
    }

    internal static bool UsesPaletteHeader(string sourceFolder)
    {
        var path = Path.Combine(sourceFolder, FileName);
        return File.Exists(path) && File.ReadAllText(path).Contains(PaletteInclude, StringComparison.Ordinal);
    }

    public static string? FindPalette(string project, string sourceFolder)
    {
        var backendPath = Path.Combine(project, sourceFolder, FileName);
        if (!File.Exists(backendPath))
        {
            return null;
        }

        var backend = File.ReadAllText(backendPath);
        return !HasOwnPalette(backend) &&
            (backend.Contains(PaletteInclude, StringComparison.Ordinal) || backend != UsePaletteHeader(backend))
            ? FindPaletteAsset(project, sourceFolder) : null;
    }

    public static IReadOnlyList<string> RefreshPalette(string project, string sourceFolder, bool updateBackend = true)
    {
        var source = Path.Combine(project, sourceFolder);
        var backendPath = Path.Combine(source, FileName);
        if (!File.Exists(backendPath))
        {
            return [];
        }

        var backend = File.ReadAllText(backendPath);
        if (HasOwnPalette(backend))
        {
            return [];
        }

        var palettePath = FindPaletteAsset(project, sourceFolder);
        var withPalette = backend;
        if (!backend.Contains(PaletteInclude, StringComparison.Ordinal))
        {
            if (!updateBackend || palettePath is null)
            {
                return [];
            }

            withPalette = UsePaletteHeader(backend);
            if (withPalette == backend)
            {
                return [];
            }
        }

        var header = palettePath is null
            ? DefaultRgbTable.Value + "\n"
            : PaletteHeader(PaletteDocument.FromJson(File.ReadAllText(palettePath)));
        var written = new List<string>();
        var headerPath = Path.Combine(source, PaletteHeaderName);
        if (WriteIfChanged(headerPath, header))
        {
            written.Add(PaletteHeaderName);
        }

        // Old projects get the include only after the header has been written successfully.
        if (backend != withPalette)
        {
            GameWorkspace.WriteAsset(backendPath, withPalette);
            written.Add(FileName);
        }

        return written;
    }

    private static string? FindPaletteAsset(string project, string sourceFolder)
    {
        var folder = Path.Combine(project, "assets", "palettes");
        return GameWorkspace.FindData(project, sourceFolder, PaletteFileName) ??
            (Directory.Exists(folder)
                ? Directory.EnumerateFiles(folder, "*" + PaletteDocument.FileExtension).Order(StringComparer.OrdinalIgnoreCase).FirstOrDefault()
                : null);
    }

    private static bool HasOwnPalette(string backend) =>
        backend.Contains("#define RETRO_MARS_PALETTE", StringComparison.Ordinal) ||
        backend.Contains("#define RETRO_HCM", StringComparison.Ordinal);

    private static string UsePaletteHeader(string backend) => backend
        .Replace(DefaultRgbTable.Value.ReplaceLineEndings("\r\n"), PaletteInclude, StringComparison.Ordinal)
        .Replace(DefaultRgbTable.Value, PaletteInclude, StringComparison.Ordinal);

    private static string PaletteHeader(PaletteDocument palette)
    {
        if (palette.Colors.Count != 16)
            throw new InvalidDataException("A DOS game palette needs exactly 16 colours.");

        var mode = Vga;
        var rows = palette.Colors.Select(mode.Snap).Select(color =>
            FormattableString.Invariant($"    {{ {color.Red}, {color.Green}, {color.Blue} }}"));
        return "/* Generated from the workspace palette. */\n" + RgbTableDeclaration + "\n" +
            string.Join(",\n", rows) + "\n};\n";
    }

    private static bool WriteIfChanged(string path, string content)
    {
        if (File.Exists(path) && File.ReadAllText(path) == content)
        {
            return false;
        }

        GameWorkspace.WriteAsset(path, content);
        return true;
    }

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
