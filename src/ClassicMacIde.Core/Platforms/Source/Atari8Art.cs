using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Common;

namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>How the Atari 8-bit shows the game art: two-pixel-wide pixels of four colours, dithered over two lines.</summary>
internal static class Atari8Art
{
    private const int Key = 16; // the transparent palette entry of the game art datasets

    /// <summary>Logical colour to Atari pixel value on even and on odd lines; the same tables as retro_gfx_atari.c.</summary>
    private static readonly int[] Even = [0, 3, 1, 2, 1, 2, 2, 1, 1, 1, 1, 0, 3, 2, 2, 3];
    private static readonly int[] Odd = [0, 3, 1, 3, 2, 2, 0, 3, 1, 0, 3, 2, 0, 3, 2, 3];
    private static readonly int[] Weight = [0, 15, 9, 11, 7, 8, 4, 14, 10, 3, 12, 1, 5, 13, 6, 2];

    /// <summary>The logical colour that draws each Atari pixel value without dithering: black, orange, teal, white.</summary>
    private static readonly int[] Pure = [0, 8, 5, 1];

    private static readonly ClassicMacRgbColor[] PixelColors =
        [new(0, 0, 0), new(200, 120, 60), new(46, 158, 122), new(236, 236, 236)];

    /// <summary>How the machine shows each of the 16 logical colours.</summary>
    internal static IReadOnlyList<ClassicMacRgbColor> Colors { get; } = [.. Enumerable.Range(0, 16).Select(colour =>
    {
        var (a, b) = (PixelColors[Even[colour]], PixelColors[Odd[colour]]);
        return new ClassicMacRgbColor((byte)((a.Red + b.Red) / 2), (byte)((a.Green + b.Green) / 2), (byte)((a.Blue + b.Blue) / 2));
    })];

    /// <summary>Redraws a picture the way the backend would show it.</summary>
    internal static void Reduce(IndexedBitmap bitmap, int scale)
    {
        var wide = scale == 2 ? 1 : 2;
        for (var y = 0; y < bitmap.Height; y++)
        {
            for (var x = 0; x + wide <= bitmap.Width; x += wide)
            {
                var pair = Enumerable.Range(x, wide).Select(i => (int)bitmap.Get(i, y)).Where(c => c < Key).ToArray();
                var value = Key;
                if (pair.Length > 0)
                {
                    var pick = pair.MaxBy(c => Weight[c]);
                    value = Pure[(y & 1) == 0 ? Even[pick] : Odd[pick]];
                }

                for (var i = 0; i < wide; i++)
                {
                    bitmap.Set(x + i, y, value);
                }
            }
        }
    }

    /// <summary>What of the picture the machine cannot show; empty when it can.</summary>
    internal static IReadOnlyList<string> Problems(string name, IndexedBitmap bitmap, int scale)
    {
        if (scale == 2)
        {
            return [];
        }

        for (var y = 0; y < bitmap.Height; y++)
        {
            for (var x = 0; x + 1 < bitmap.Width; x += 2)
            {
                if (bitmap.Get(x, y) != bitmap.Get(x + 1, y))
                {
                    return [$"{name}: the pixels at {x},{y} and {x + 1},{y} differ (an Atari pixel in this mode is two wide)."];
                }
            }
        }

        return [];
    }
}
