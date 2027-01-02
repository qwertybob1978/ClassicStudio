using System.Collections.Immutable;
using System.Text.Json;
using ClassicMacIde.Core.Common;

namespace ClassicMacIde.Core.Assets;

/// <summary>
/// The artwork one workspace window works on: the sprite datasets with their saved texts, the palette of the
/// active one, the tiles and map of the tile editor, the levels and the art history the editors share. It holds no
/// user interface and writes no file.
/// </summary>
public sealed class ArtDocument
{
    private readonly Dictionary<string, SpriteDataset> _datasets = new(StringComparer.OrdinalIgnoreCase);
    private readonly Dictionary<string, string> _saved = new(StringComparer.OrdinalIgnoreCase);
    private string? _emptyBaseline;
    private readonly Dictionary<string, ProjectPalette> _projectPalettes = new(StringComparer.OrdinalIgnoreCase);
    private ImmutableDictionary<string, ProjectPalette> _paletteEdits =
        ImmutableDictionary.Create<string, ProjectPalette>(StringComparer.OrdinalIgnoreCase);

    private sealed record ProjectPalette(string Text, PaletteDocument Document);

    /// <summary>The map of a .tiles.json set aside while a .cmmap is the map shown.</summary>
    private string _heldMap = "";

    private readonly Stack<ArtState> _undo = new();
    private readonly Stack<ArtState> _redo = new();

    private sealed record ArtState(string Dataset, string Map, string? MapPath, string? LegacyTiles,
        Dictionary<OpenLevelFile, int[]> LevelArt,
        ImmutableDictionary<string, ProjectPalette> PaletteEdits);

    /// <summary>The dataset the editors draw on. It has no file while <see cref="LoadedSpritesPath"/> is null.</summary>
    public SpriteDataset Dataset { get; private set; } = new();

    public string? LoadedSpritesPath { get; private set; }

    /// <summary>Every dataset read in this workspace, by file, with its unsaved changes.</summary>
    public IReadOnlyDictionary<string, SpriteDataset> Datasets => _datasets;

    /// <summary>The tiles being drawn and painted with: the dataset's, the legacy set, or a blank set of a format.</summary>
    public TileSet Tiles { get; private set; } = new(8, 8, 2, 64);

    /// <summary>The tile set of the open .tiles.json, or null.</summary>
    public TileSet? LegacyTiles { get; private set; }

    /// <summary>Whether <see cref="Tiles"/> is the legacy set instead of the dataset's tiles.</summary>
    public bool EditingLegacyTiles { get; set; }

    public TileMap Map { get; private set; } = new(40, 25);

    /// <summary>The workspace's levels, which take their tile art from the datasets. Reading levels replaces them.</summary>
    public LevelWorkspace Levels { get; } = new();

    /// <summary>
    /// Forgets the artwork and its history, before another workspace is read. The levels stay until the next ones
    /// are read.
    /// </summary>
    public void Reset()
    {
        _datasets.Clear();
        _saved.Clear();
        _projectPalettes.Clear();
        _paletteEdits = _paletteEdits.Clear();
        LoadedSpritesPath = null;
        Dataset = new SpriteDataset();
        _emptyBaseline = null;
        ClearHistory();
        LegacyTiles = null;
        EditingLegacyTiles = false;
        Tiles = new TileSet(8, 8, 2, 1);
        Map = new TileMap(8, 6);
    }

    /// <summary>
    /// Makes the dataset of a file the active one. A file read for the first time gets the tile properties its tiles
    /// lack, and that text is its saved state. Another dataset becoming active ends the art history.
    /// </summary>
    public void LoadDataset(string path, Func<string> read)
    {
        if (!_datasets.TryGetValue(path, out var dataset))
        {
            dataset = SpriteDataset.FromJson(read());
            foreach (var tile in DatasetTiles.Items(dataset))
                tile.Tile ??= new TileProperties(tile.Name);
            _datasets.Add(path, dataset);
            _saved[path] = dataset.ToJson();
        }

        if (!ReferenceEquals(dataset, Dataset)) ClearHistory();
        Dataset = dataset;
        LoadedSpritesPath = path;
    }

    /// <summary>The dataset of the first file with this name, in any folder, or null.</summary>
    public SpriteDataset? DatasetNamed(string fileName) => _datasets.FirstOrDefault(pair =>
        string.Equals(Path.GetFileName(pair.Key), fileName, StringComparison.OrdinalIgnoreCase)).Value;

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

    /// <summary>Remembers the original file so palette edits can follow art undo and redo across saves.</summary>
    public void TrackProjectPalette(string path, string text, PaletteDocument document) =>
        _projectPalettes.TryAdd(path, new ProjectPalette(text, document));

    /// <summary>Replaces the pending palette with the complete document just exported to disk.</summary>
    public void RecordProjectPaletteExport(string path, string text, PaletteDocument document)
    {
        var palette = new ProjectPalette(text, document);
        if (!_projectPalettes.TryAdd(path, palette))
        {
            _paletteEdits = _paletteEdits.SetItem(path, palette);
        }
    }

    /// <summary>Copies the edited colour into the pending project palette, independent of the dataset shown later.</summary>
    public void MirrorProjectPaletteEntry(string path, int index)
    {
        if (!_projectPalettes.TryGetValue(path, out var original))
        {
            return;
        }

        var palette = _paletteEdits.GetValueOrDefault(path, original);
        var document = palette.Document;
        if (document.Colors.Count != PaletteEntryCount(document.ModeId, Dataset.Palette.Count) ||
            (uint)index >= (uint)document.Colors.Count ||
            document.Colors[index] == Dataset.Palette[index])
        {
            return;
        }

        var colors = document.Colors.ToArray();
        colors[index] = Dataset.Palette[index];
        if (document.PlatformId == original.Document.PlatformId && document.ModeId == original.Document.ModeId &&
            colors.SequenceEqual(original.Document.Colors))
        {
            _paletteEdits = _paletteEdits.Remove(path);
            return;
        }

        var changed = new PaletteDocument(document.PlatformId, document.ModeId, colors);
        _paletteEdits = _paletteEdits.SetItem(path, new ProjectPalette(changed.ToJson(), changed));
    }

    /// <summary>The project palette with its pending edits.</summary>
    public string ProjectPaletteText(string path) => (_paletteEdits.GetValueOrDefault(path) ?? _projectPalettes[path]).Text;

    /// <summary>Whether the dataset uses a trailing transparency key after VGA's sixteen hardware colours.</summary>
    public bool HasVgaTransparencyKey(string modeId) =>
        modeId == "vga" && Dataset.Palette.Count == 17 &&
        Dataset.Sprites.Any(sprite => sprite.ColorCount == 17 && sprite.ColorMode == "indexed-16+key");

    /// <summary>The number of entries to export or mirror into the hardware palette.</summary>
    public int PaletteEntryCount(string modeId, int count) =>
        HasVgaTransparencyKey(modeId) && count == 17 ? 16 : count;

    /// <summary>Extends a VGA hardware palette with the transparency key from the current artwork.</summary>
    public IReadOnlyList<ClassicMacRgbColor> PaletteForArtwork(IReadOnlyList<ClassicMacRgbColor> colors, string modeId) =>
        colors.Count == 16 && HasVgaTransparencyKey(modeId) ? [.. colors, Dataset.Palette[16]] : colors;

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

    /// <summary>A tile format sets the tiles and the map only while neither the dataset nor a legacy set has tiles.</summary>
    public bool TilesFollowTheFormat => LegacyTiles is null && DatasetTiles.Items(Dataset).Length == 0;

    public void NewTiles(int tileWidth, int tileHeight, int colors, int columns, int rows)
    {
        Tiles = new TileSet(tileWidth, tileHeight, colors, 64);
        Map = new TileMap(columns, rows);
    }

    /// <summary>
    /// Makes <see cref="Tiles"/> the legacy set while it is edited, else the dataset's tiles, which share their pixels
    /// with the sprite frames. False when there are neither.
    /// </summary>
    public bool ProjectTiles(out DatasetSprite[] items)
    {
        items = DatasetTiles.Items(Dataset);
        if (EditingLegacyTiles && LegacyTiles is { } legacy)
            Tiles = legacy;
        else if (items.Length != 0)
            Tiles = new TileSet(items.Select(tile => tile.Frames[0]));
        else
            return false;
        return true;
    }

    /// <summary>Shows the tiles and the map of a .tiles.json.</summary>
    public void LoadLegacyTiles(TileSet tiles, TileMap map, bool edit)
    {
        LegacyTiles = tiles;
        EditingLegacyTiles = edit;
        Tiles = tiles;
        Map = map;
    }

    /// <summary>
    /// Shows a map file in place of the current map. The set grows to every tile the map uses. The map it replaces
    /// is set aside for the .tiles.json unless a map file was already shown.
    /// </summary>
    public void ShowMap(TileMap map, bool mapFileShown)
    {
        var last = map.MaxTile();
        while (Tiles.Count <= last) Tiles.Add();
        if (!mapFileShown) _heldMap = Map.ToJson();
        Map = map;
    }

    /// <summary>What a tracked .tiles.json holds now.</summary>
    /// <param name="loaded">The set read from the file, for when the legacy set was given up since.</param>
    /// <param name="mapFileShown">A map file is shown, so the file keeps the map set aside.</param>
    public string LegacyTilesText(string format, TileSet loaded, bool mapFileShown) =>
        TilesDocument(format, LegacyTiles ?? loaded, mapFileShown ? _heldMap : Map.ToJson());

    /// <summary>
    /// What a project with no tile art of its own saves as a new .tiles.json: empty without a format, with dataset
    /// tiles, or while the tiles and the map are blank.
    /// </summary>
    public string NewTilesText(string? format, bool mapFileShown)
    {
        if (format is null || DatasetTiles.Items(Dataset).Length != 0) return "";
        var map = mapFileShown ? _heldMap : Map.ToJson();
        var blank = Tiles.ToJson() == new TileSet(Tiles.TileWidth, Tiles.TileHeight, Tiles.ColorCount, Tiles.Count).ToJson() &&
            (mapFileShown || map == new TileMap(Map.Columns, Map.Rows).ToJson());
        return blank ? "" : TilesDocument(format, Tiles, map);
    }

    /// <summary>The tiles and the map as shown, for an export.</summary>
    public string ShownTilesText(string format) => TilesDocument(format, Tiles, Map.ToJson());

    private static string TilesDocument(string format, TileSet tiles, string map) =>
        JsonSerializer.Serialize(new { Format = format, Tiles = tiles.ToJson(), Map = map });

    /// <summary>Adds copies of the bitmaps as dataset tiles; a dataset without a palette takes the given one first.</summary>
    public void AddTiles(IEnumerable<IndexedBitmap> bitmaps, IEnumerable<ClassicMacRgbColor> palette)
    {
        if (Dataset.Palette.Count == 0) Dataset.Palette.AddRange(palette);
        foreach (var bitmap in bitmaps) DatasetTiles.Add(Dataset, bitmap);
    }

    public int MapCells(int tile)
    {
        var count = 0;
        for (var y = 0; y < Map.Rows; y++)
        {
            for (var x = 0; x < Map.Columns; x++)
            {
                if (Map.Get(x, y) == tile) count++;
            }
        }

        return count;
    }

    /// <summary>Renumbers the map after the dataset tiles moved. The map of a legacy set keeps its numbers.</summary>
    public void RemapMap(int[] indexes)
    {
        if (LegacyTiles is not null) return;
        for (var y = 0; y < Map.Rows; y++)
        {
            for (var x = 0; x < Map.Columns; x++)
            {
                var old = Map.Get(x, y);
                if (old < indexes.Length) Map.Set(x, y, indexes[old]);
            }
        }
    }

    /// <summary>Keeps the art as it is now for undo. Call it before a change.</summary>
    /// <param name="mapPath">The map file shown, or null while the map belongs to the tiles.</param>
    public void RecordHistory(string? mapPath)
    {
        _undo.Push(Capture(mapPath));
        _redo.Clear();
    }

    public void ClearHistory()
    {
        _undo.Clear();
        _redo.Clear();
    }

    /// <summary>Puts the previous art back. False when there is none.</summary>
    public bool Undo(string? mapPath) => Restore(_undo, _redo, mapPath);

    public bool Redo(string? mapPath) => Restore(_redo, _undo, mapPath);

    private ArtState Capture(string? mapPath) => new(Dataset.ToJson(), Map.ToJson(), mapPath, LegacyTiles?.ToJson(),
        Levels.CaptureArt(LoadedSpritesPath), _paletteEdits);

    private bool Restore(Stack<ArtState> from, Stack<ArtState> to, string? mapPath)
    {
        if (from.Count == 0) return false;
        to.Push(Capture(mapPath));
        var state = from.Pop();
        Dataset = SpriteDataset.FromJson(state.Dataset);
        _paletteEdits = state.PaletteEdits;
        if (LoadedSpritesPath is { } path) _datasets[path] = Dataset;
        // A step taken while another map was open must not put that map into this one's file.
        if (string.Equals(state.MapPath, mapPath, StringComparison.OrdinalIgnoreCase)) Map = TileMap.FromJson(state.Map);
        LegacyTiles = state.LegacyTiles is { } legacy ? TileSet.FromJson(legacy) : null;
        LevelWorkspace.RestoreArt(state.LevelArt);
        return true;
    }
}
