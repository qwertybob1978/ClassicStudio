using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Common;

namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>How the ZX Spectrum shows game art: one ink and one paper in every 8 x 8 screen cell.</summary>
internal static class SpectrumArt
{
    private const int Key = 16; // the transparent palette entry of the game art datasets

    /// <summary>Logical colour to Spectrum colour (GRB bits, 64 = bright); the same table as retro_gfx_spectrum.c.</summary>
    private static readonly int[] Colours = [0, 71, 66, 69, 67, 4, 65, 70, 6, 2, 67, 1, 7, 68, 5, 7];

    internal static IReadOnlyList<ClassicMacRgbColor> Palette() => [.. Enumerable.Range(0, 16).Select(colour =>
    {
        var value = Colours[colour];
        var level = (byte)((value & 64) != 0 ? 255 : 215);
        return new ClassicMacRgbColor((value & 2) != 0 ? level : (byte)0, (value & 4) != 0 ? level : (byte)0, (value & 1) != 0 ? level : (byte)0);
    })];

    internal static void Reduce(IndexedBitmap bitmap, int scale)
    {
        foreach (var cell in Cells(bitmap, 8 / scale, 8 / scale))
        {
            var colours = cell.Select(p => (int)bitmap.Get(p.X, p.Y)).Where(c => c < Key).ToArray();
            if (colours.Length == 0) continue;
            var paper = colours.Contains(0) ? 0 : Most(colours);
            var others = colours.Where(c => Colours[c] != Colours[paper]).ToArray();
            var ink = others.Length == 0 ? paper : Most(others);
            foreach (var (x, y) in cell)
            {
                var colour = bitmap.Get(x, y);
                if (colour < Key) bitmap.Set(x, y, Colours[colour] == Colours[paper] ? paper : ink);
            }
        }
    }

    internal static IReadOnlyList<string> Problems(string name, IndexedBitmap bitmap, int scale)
    {
        var size = 8 / scale;
        return Cells(bitmap, size, size)
            .Where(cell => cell.Select(p => (int)bitmap.Get(p.X, p.Y)).Where(c => c < Key).Select(c => Colours[c]).Distinct().Count() > 2)
            .Select(cell => $"{name}: the {size} x {size} cell at {cell[0].X},{cell[0].Y} uses more than two colours " +
                "(a Spectrum screen cell has one ink and one paper).")
            .ToArray();
    }

    private static int Most(int[] colours) => colours.GroupBy(c => c).OrderByDescending(g => g.Count()).ThenBy(g => g.Key).First().Key;

    private static IEnumerable<(int X, int Y)[]> Cells(IndexedBitmap bitmap, int width, int height)
    {
        for (var top = 0; top < bitmap.Height; top += height)
        {
            for (var left = 0; left < bitmap.Width; left += width)
            {
                yield return [.. from y in Enumerable.Range(top, Math.Min(height, bitmap.Height - top))
                             from x in Enumerable.Range(left, Math.Min(width, bitmap.Width - left))
                             select (x, y)];
            }
        }
    }
}
