using ClassicMacIde.Core.Common;

namespace ClassicMacIde.Core.Assets;

/// <summary>
/// The artwork one workspace window works on: the sprite datasets with their saved texts and the palette of the
/// active one. It holds no user interface and writes no file.
/// </summary>
public sealed class ArtDocument
{
    private readonly Dictionary<string, SpriteDataset> _datasets = new(StringComparer.OrdinalIgnoreCase);
    private readonly Dictionary<string, string> _saved = new(StringComparer.OrdinalIgnoreCase);
    private string? _emptyBaseline;

    /// <summary>The dataset the editors draw on. It has no file while <see cref="LoadedSpritesPath"/> is null.</summary>
    public SpriteDataset Dataset { get; private set; } = new();

    public string? LoadedSpritesPath { get; private set; }

    /// <summary>Every dataset read in this workspace, by file, with its unsaved changes.</summary>
    public IReadOnlyDictionary<string, SpriteDataset> Datasets => _datasets;

    /// <summary>Forgets the artwork, before another workspace is read.</summary>
    public void Reset()
    {
        _datasets.Clear();
        _saved.Clear();
        LoadedSpritesPath = null;
        Dataset = new SpriteDataset();
        _emptyBaseline = null;
    }

    /// <summary>
    /// Makes the dataset of a file the active one. A file read for the first time gets the tile properties its tiles
    /// lack, and that text is its saved state. True when another dataset became active.
    /// </summary>
    public bool LoadDataset(string path, Func<string> read)
    {
        if (!_datasets.TryGetValue(path, out var dataset))
        {
            dataset = SpriteDataset.FromJson(read());
            foreach (var tile in DatasetTiles.Items(dataset))
                tile.Tile ??= new TileProperties(tile.Name);
            _datasets.Add(path, dataset);
            _saved[path] = dataset.ToJson();
        }

        var changed = !ReferenceEquals(dataset, Dataset);
        Dataset = dataset;
        LoadedSpritesPath = path;
        return changed;
    }

    /// <summary>The dataset of the first file with this name, in any folder, or null.</summary>
    public SpriteDataset? DatasetNamed(string fileName) => _datasets.FirstOrDefault(pair =>
        string.Equals(Path.GetFileName(pair.Key), fileName, StringComparison.OrdinalIgnoreCase)).Value;

    /// <summary>Puts an earlier state of the active dataset back.</summary>
    public void ReplaceDataset(SpriteDataset dataset)
    {
        Dataset = dataset;
        if (LoadedSpritesPath is { } path) _datasets[path] = dataset;
    }

    /// <summary>
    /// After the workspace was read: what was laid over the active dataset while reading counts as saved. Without a
    /// dataset file, the untitled dataset as it is now is not worth a file.
    /// </summary>
    public void CaptureLoadedBaseline(bool paletteApplied)
    {
        if (paletteApplied && LoadedSpritesPath is { } path) _saved[path] = Dataset.ToJson();
        if (LoadedSpritesPath is null) _emptyBaseline = Dataset.ToJson();
    }

    /// <summary>The datasets that differ from their files, and the untitled one when it holds art.</summary>
    /// <param name="untitledPath">Where the untitled dataset would be saved, or null without an assets folder.</param>
    public IEnumerable<(string Path, string Contents)> Changes(string? untitledPath)
    {
        foreach (var (path, data) in _datasets)
        {
            var contents = data.ToJson();
            if (_saved.GetValueOrDefault(path) != contents) yield return (path, contents);
        }

        if (LoadedSpritesPath is null && untitledPath is not null &&
            (Dataset.Sprites.Count != 0 || Dataset.Palette.Count != 0))
        {
            var contents = Dataset.ToJson();
            if (contents != _emptyBaseline) yield return (untitledPath, contents);
        }
    }

    /// <summary>A dataset file was written. The first one written becomes the file of the untitled dataset.</summary>
    public void MarkSaved(string path, string contents)
    {
        _saved[path] = contents;
        if (LoadedSpritesPath is null)
        {
            LoadedSpritesPath = path;
            _datasets[path] = Dataset;
        }
    }

    /// <summary>
    /// The sprite of the active dataset with this name and shape. A sprite of the same name and another shape is
    /// replaced, and the dataset palette is filled from the format's palette as far as the sprite needs it.
    /// </summary>
    public DatasetSprite UpsertSprite(string name, IndexedBitmap bitmap, string platformId,
        IReadOnlyList<ClassicMacRgbColor> formatPalette)
    {
        Dataset.PlatformId = platformId;
        if (Dataset.Palette.Count == 0) Dataset.Palette.AddRange(formatPalette);
        if (Dataset.Palette.Count < bitmap.ColorCount)
            Dataset.Palette.AddRange(formatPalette.Skip(Dataset.Palette.Count).Take(bitmap.ColorCount - Dataset.Palette.Count));
        var sprite = Dataset.Sprites.FirstOrDefault(item => item.Name == name && item.Width == bitmap.Width &&
            item.Height == bitmap.Height && item.ColorCount == bitmap.ColorCount);
        if (sprite is null)
        {
            Dataset.Sprites.RemoveAll(item => item.Name == name);
            sprite = new DatasetSprite(name, bitmap.Width, bitmap.Height, $"indexed-{bitmap.ColorCount}", bitmap.ColorCount);
            Dataset.Sprites.Add(sprite);
        }

        return sprite;
    }

    /// <summary>The colours the artwork is shown in: the dataset palette, else the given format's.</summary>
    public RetroPalette ArtPalette(RetroPalette? formatPalette) => Dataset.Palette.Count >= 2
        ? new RetroPalette(Dataset.Palette, false)
        : formatPalette ?? RetroPalette.Commodore64;

    /// <summary>Throws when an imported palette is too short for a sprite of the active dataset.</summary>
    public void CheckPaletteSize(IReadOnlyCollection<ClassicMacRgbColor> colors)
    {
        if (colors.Count < Dataset.Sprites.Select(sprite => sprite.ColorCount).DefaultIfEmpty(2).Max())
            throw new InvalidDataException("The palette has too few entries for the current artwork.");
    }

    public void ReplacePalette(IEnumerable<ClassicMacRgbColor> colors, bool overrideLegacy)
    {
        var incoming = colors.ToArray();
        Dataset.Palette.Clear();
        Dataset.Palette.AddRange(incoming);
        Dataset.PaletteOverridesLegacy |= overrideLegacy;
    }

    /// <summary>
    /// Changes one colour of the palette an editor shows. A list of default colours becomes the dataset palette first
    /// when <paramref name="keep"/> is set. Returns the list that was changed and the colour the entry had.
    /// </summary>
    public (List<ClassicMacRgbColor> Colors, ClassicMacRgbColor Before) SetPaletteColor(
        List<ClassicMacRgbColor> shown, int index, ClassicMacRgbColor color, bool keep)
    {
        if (!ReferenceEquals(shown, Dataset.Palette) && keep)
        {
            Dataset.Palette.AddRange(shown);
            shown = Dataset.Palette;
        }

        Dataset.PaletteOverridesLegacy = true;
        var before = shown[index];
        shown[index] = color;
        return (shown, before);
    }
}
