using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Common;

using ClassicMacIde.Core.Generation;

namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>
/// The "Split screen" template of the C64, C64 Ultimate and C128: a bitmap picture above a text panel, cut by the
/// splitscreen C library (<c>platforms/c64/splitscreen</c>). The screen is the <c>assets/split/screen.cmsplit</c> asset,
/// edited in the Split screen editor and exported to <c>split_screen.h</c>.
/// </summary>
public static class SplitScreenProject
{
    public const string TemplateId = "split-screen";
    public const string AssetName = "screen" + SplitScreenDocument.FileExtension;
    public const string HeaderName = "split_screen.h";

    /// <summary>The interrupt handler; its presence makes the build assemble and link it.</summary>
    public const string InterruptFile = "splitscreen_irq.s";

    public static readonly string[] LibraryFiles = ["splitscreen.h", "splitscreen.c", InterruptFile];

    public static RetroProjectTemplate Template { get; } = new(TemplateId, "Split screen (raster split)",
        "A bitmap picture on top and a text panel below, cut by a raster interrupt. Set the split line and design both parts in the Split screen editor.",
        RetroSoftwareType.Desktop);

    /// <summary>The VIC-II displays: the C64 in its standard profile, the C64 Ultimate and the C128 in 40 columns.</summary>
    public static bool Offers(string profileId) =>
        profileId == "c64-pal" || profileId == Petwin.C128Native.Vic40 || profileId.StartsWith("c64u-", StringComparison.Ordinal);

    public static string Library(string fileName)
    {
        using var stream = typeof(SplitScreenProject).Assembly.GetManifestResourceStream("splitscreen/" + fileName)
            ?? throw new InvalidOperationException($"Missing split screen resource '{fileName}'.");
        using var reader = new StreamReader(stream);
        return reader.ReadToEnd();
    }

    public static Dictionary<string, string> Files()
    {
        var files = LibraryFiles.ToDictionary(name => name, Library);
        var sample = Sample();
        files[AssetName] = sample.ToJson();
        files[HeaderName] = sample.ToHeader();
        files["main.c"] = Main;
        return files;
    }

    /// <summary>Writes <c>split_screen.h</c> again from the edited asset; returns the files that changed.</summary>
    public static IReadOnlyList<string> Refresh(string projectDirectory, string sourceFolder)
    {
        var source = Path.Combine(projectDirectory, sourceFolder);
        if (!File.Exists(Path.Combine(source, InterruptFile)) || GameWorkspace.FindData(projectDirectory, sourceFolder, AssetName) is not { } asset)
        {
            return [];
        }

        var header = LicenseHeader.Apply(HeaderName, SplitScreenDocument.FromJson(File.ReadAllText(asset)).ToHeader());
        return MacProjectSourceWriter.WriteIfChanged(Path.Combine(source, HeaderName), header) ? [HeaderName] : [];
    }

    /// <summary>The starting picture: a ridge under a night sky above a text panel.</summary>
    public static SplitScreenDocument Sample()
    {
        var document = new SplitScreenDocument { SplitRow = 17 };
        var height = document.SplitRow * 8;
        for (var y = 0; y < height; y++)
        {
            var line = new char[SplitScreenDocument.Width];
            for (var x = 0; x < line.Length; x++)
            {
                var ridge = 96 + Math.Abs(x % 96 - 48) / 2 - Math.Abs((x + 17) % 40 - 20) / 4;
                var star = y < 72 && (x * 7 + y * 13) % 211 == 0;
                line[x] = y >= ridge ? (y >= ridge + 3 && (x + y) % 5 == 0 ? '8' : '9') : star ? '1' : '0';
            }

            document.Pixels[y] = new string(line);
        }

        // A two colour cell keeps the ridge sharp: make every cell hold what the machine can show.
        for (var y = 0; y < height; y += 8)
            for (var x = 0; x < SplitScreenDocument.Width; x += 8) document.Paint(x, y, document.Pixel(x, y));
        var row = document.SplitRow;
        void Write(int at, string text, int color)
        {
            for (var i = 0; i < text.Length && i < SplitScreenDocument.Columns; i++) document.Type(i, at, text[i], color);
        }

        Write(row, "----------------------------------------", 14);
        Write(row + 1, " Split screen: picture above, text here", 7);
        Write(row + 3, " Edit both parts in the Split screen", 1);
        Write(row + 4, " editor, move the split line, build.", 1);
        Write(row + 6, " Press a key to end.", 15);
        return document;
    }

    private static readonly string Main = SourceTemplate.Read("c64_split_main.c");
}
