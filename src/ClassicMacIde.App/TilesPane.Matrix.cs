using System.IO;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Common;
using static ClassicMacIde.App.PaneControls;

namespace ClassicMacIde.App;

internal sealed partial class TilesPane
{
    private DatasetSprite[] _matrixTiles = [];

    /// <summary>The artwork's tiles in the order the matrix shows them.</summary>
    internal IReadOnlyList<DatasetSprite> MatrixTiles => _matrixTiles;
    private TileMapControl? _tileTest;
    private ComboBox? _testPattern;
    private TextBox? _testWidth;
    private TextBox? _testHeight;
    private int _previousTestTile;

    /// <summary>The colours of the artwork, with the selected format's where the dataset has none.</summary>
    internal RetroPalette ArtPalette => _host.Art.ArtPalette((_tileFormatBox.SelectedItem as TileEditorFormat)?.Palette);

    private string TileDisplayName(int index) => !_host.Art.EditingLegacyTiles && index < _matrixTiles.Length
        ? _matrixTiles[index].Tile?.Name ?? _matrixTiles[index].Name : "";

    private string TileUsage(int index)
    {
        var count = _host.Art.MapCells(index);
        count += _host.Art.Levels.CountTileUsage(_host.Art.LoadedSpritesPath, index);
        return count == 0 ? "Unused in open maps" : $"{count} map cells";
    }

    internal void BindDataset()
    {
        if (!_host.Art.ProjectTiles(out _matrixTiles)) ApplyTileFormat();
        BindTileModel();
        var palette = _host.Art.EditingLegacyTiles && _tileFormatBox?.SelectedItem is TileEditorFormat format ? format.Palette : ArtPalette;
        _tileSwatches.Children.Clear();
        for (var index = 0; index < Math.Min(palette.Colors.Count, _host.Art.Tiles.ColorCount); index++)
        {
            var color = palette.Colors[index];
            var swatch = new Button
            {
                Width = 24,
                Height = 24,
                Margin = new Thickness(2),
                Tag = index,
                ToolTip = $"Colour {index}",
                Background = new SolidColorBrush(Color.FromRgb(color.Red, color.Green, color.Blue)),
            };
            swatch.Click += (_, _) => _tileEditor.CurrentColor = (int)swatch.Tag;
            _tileSwatches.Children.Add(swatch);
        }
        var mono = _host.MonochromeArt;
        _tileStatus.Text = $"{_host.Art.Tiles.Count} tiles, {DatasetTiles.NativeBytes(_host.Art.Tiles, _host.PlatformId, mono)} native bytes";
        _host.RefreshLevelArt();
    }

    private void AddDatasetTile(bool duplicate, IndexedBitmap? image = null)
    {
        if (_host.Art.EditingLegacyTiles) { _tileStatus.Text = "Use Game tiles to add artwork to the sprite dataset."; return; }
        _host.RecordArt();
        var tile = _host.Art.Tiles[_tileStrip.Selected];
        _host.Art.AddTiles([image ?? (duplicate ? tile : new IndexedBitmap(tile.Width, tile.Height, tile.ColorCount))], ArtPalette.Colors);
        _host.RefreshArtEditors();
        _tileStrip.Select(_matrixTiles.Length - 1);
    }

    private void MoveDatasetTile(int from, int to)
    {
        if (_host.Art.EditingLegacyTiles || from == to || from >= _matrixTiles.Length || to >= _matrixTiles.Length) return;
        _host.RecordArt();
        var selected = _tileStrip.SelectedTiles.ToArray();
        RemapTileMaps(DatasetTiles.Move(_host.Art.Dataset, selected, to));
        _host.RefreshArtEditors();
        _tileStrip.Select(to);
    }

    private void RemoveDatasetTile()
    {
        if (_host.Art.EditingLegacyTiles || _matrixTiles.Length <= 1) return;
        var selected = _tileStrip.SelectedTiles.ToArray();
        var targets = _matrixTiles.Select((_, i) => i).Except(selected).ToArray();
        if (targets.Length == 0) { _tileStatus.Text = "Keep at least one tile."; return; }
        var box = new ComboBox { ItemsSource = targets.Select(i => $"{i} {TileDisplayName(i)}"), SelectedIndex = 0 };
        var body = AssetPane();
        var lines = selected.Select(index => $"{TileDisplayName(index)}. {TileUsage(index)}.");
        body.Children.Add(new TextBlock { Text = string.Join("\n", lines) + "\nReplace references with:" });
        body.Children.Add(box);
        if (!TileDialog("Remove tile", body)) return;
        _host.RecordArt();
        RemapTileMaps(DatasetTiles.Remove(_host.Art.Dataset, selected, targets[box.SelectedIndex]));
        _host.RefreshArtEditors();
    }

    private IndexedBitmap[] _tileClipboard = [];

    private void CopyDatasetTiles() =>
        _tileClipboard = _tileStrip.SelectedTiles.Order().Select(index => _host.Art.Tiles[index].Clone()).ToArray();

    private void PasteDatasetTiles()
    {
        if (_host.Art.EditingLegacyTiles || _tileClipboard.Length == 0) return;
        if (_tileClipboard.Any(tile => tile.Width != _host.Art.Tiles.TileWidth || tile.Height != _host.Art.Tiles.TileHeight ||
            tile.ColorCount != _host.Art.Tiles.ColorCount))
        {
            _tileStatus.Text = "The copied tiles have a different size or colour count.";
            return;
        }
        _host.RecordArt();
        _host.Art.AddTiles(_tileClipboard, ArtPalette.Colors);
        _host.RefreshArtEditors();
        _tileStrip.Select(_matrixTiles.Length - 1);
    }

    private void CopyLegacyTilesToArt()
    {
        if (_host.Art.LegacyTiles is not { } legacy) return;
        _host.Art.EditingLegacyTiles = false;
        BindDataset();
        _tileClipboard = Enumerable.Range(0, legacy.Count).Select(index => legacy[index]).ToArray();
        PasteDatasetTiles();
    }

    private void SwapDatasetTiles()
    {
        if (_host.Art.EditingLegacyTiles || _tileStrip.SelectedTiles.Count != 2) return;
        var selected = _tileStrip.SelectedTiles.ToArray();
        _host.RecordArt();
        RemapTileMaps(DatasetTiles.Swap(_host.Art.Dataset, selected[0], selected[1]));
        _host.RefreshArtEditors();
    }

    private void RemapTileMaps(int[] indexes)
    {
        _host.Art.Levels.RemapArt(_host.Art.LoadedSpritesPath, indexes);
        _host.Art.RemapMap(indexes);
    }

    private void EditTileProperties()
    {
        if (_host.Art.EditingLegacyTiles || _matrixTiles.Length == 0) return;
        var tile = _matrixTiles[_tileStrip.Selected];
        var properties = tile.Tile ?? new TileProperties(tile.Name);
        var body = AssetPane();
        var name = new TextBox { Text = properties.Name };
        var group = new TextBox { Text = properties.Group };
        var solid = new CheckBox { Content = "Solid", IsChecked = properties.Solid };
        var hazard = new CheckBox { Content = "Hazard", IsChecked = properties.Hazard };
        var animated = new CheckBox { Content = "Animated", IsChecked = properties.Animated };
        AssetHeading(body, "Name");
        body.Children.Add(name);
        AssetHeading(body, "Group");
        body.Children.Add(group);
        body.Children.Add(solid);
        body.Children.Add(hazard);
        body.Children.Add(animated);
        if (!TileDialog("Tile properties", body) || string.IsNullOrWhiteSpace(name.Text)) return;
        _host.RecordArt();
        tile.Tile = new TileProperties(name.Text.Trim(), solid.IsChecked == true, hazard.IsChecked == true,
            animated.IsChecked == true, group.Text.Trim());
        _host.RefreshArtEditors();
    }

    private bool TileDialog(string title, Panel body) => ArtControls.Dialog(_host.Window, title, body);

    private void ImportDatasetTile()
    {
        if (AssetEditorKit.PickAsset(_host, "Tile image", ".png") is not { } path) return;
        AssetEditorAction(_tileStatus, () =>
        {
            var source = BitmapFrame.Create(new Uri(path), BitmapCreateOptions.None, BitmapCacheOption.OnLoad);
            var image = new FormatConvertedBitmap(source, PixelFormats.Bgr32, null, 0);
            var tile = new IndexedBitmap(_host.Art.Tiles.TileWidth, _host.Art.Tiles.TileHeight, _host.Art.Tiles.ColorCount);
            if (image.PixelWidth != tile.Width || image.PixelHeight != tile.Height)
                throw new InvalidDataException($"Choose a {tile.Width} x {tile.Height} image.");
            var pixels = new int[tile.Width * tile.Height];
            image.CopyPixels(pixels, tile.Width * sizeof(int), 0);
            var colors = ArtPalette.Colors.Take(tile.ColorCount).ToArray();
            for (var i = 0; i < pixels.Length; i++)
            {
                var pixel = pixels[i];
                int Distance(ClassicMacRgbColor color)
                {
                    var r = color.Red - ((pixel >> 16) & 255);
                    var g = color.Green - ((pixel >> 8) & 255);
                    var b = color.Blue - (pixel & 255);
                    return r * r + g * g + b * b;
                }
                tile.Set(i % tile.Width, i / tile.Width, Enumerable.Range(0, colors.Length).MinBy(j => Distance(colors[j])));
            }
            AddDatasetTile(false, tile);
        });
    }

    private FrameworkElement CreateTileTest()
    {
        _tileTest = new TileMapControl { Scale = 3, Grid = true, HighlightSeams = true };
        _testPattern = new ComboBox
        {
            ItemsSource = new[] { "Repeat", "Checkerboard", "Horizontal pair", "Vertical pair", "2 x 2 quad", "Paint" },
            SelectedIndex = 0,
        };
        _testWidth = new TextBox { Text = "8", Width = 34, ToolTip = "Columns" };
        _testHeight = new TextBox { Text = "6", Width = 34, ToolTip = "Rows" };
        var dock = new DockPanel { Margin = new Thickness(6), Width = 270 };
        var tools = AssetPane();
        AssetHeading(tools, "Tile test matrix");
        tools.Children.Add(_testPattern);
        var dimensions = new WrapPanel();
        dimensions.Children.Add(_testWidth);
        dimensions.Children.Add(_testHeight);
        dimensions.Children.Add(GameButton("Resize", (_, _) => RefreshTileTest()));
        tools.Children.Add(dimensions);
        foreach (var (title, initial, setter) in new (string, bool, Action<bool>)[]
        {
            ("Grid", true, value => _tileTest.Grid = value),
            ("Highlight seams", true, value => _tileTest.HighlightSeams = value),
            ("Wrap edges", false, value => _tileTest.WrapSeams = value),
        })
        {
            var toggle = new CheckBox { Content = title, IsChecked = initial };
            toggle.Click += (_, _) => { setter(toggle.IsChecked == true); _tileTest.InvalidateVisual(); };
            tools.Children.Add(toggle);
        }
        DockPanel.SetDock(tools, Dock.Top);
        dock.Children.Add(tools);
        dock.Children.Add(new ScrollViewer { Content = _tileTest, HorizontalScrollBarVisibility = ScrollBarVisibility.Auto });
        _testPattern.SelectionChanged += (_, _) => RefreshTileTest();
        return dock;
    }

    private void RefreshTileTest()
    {
        if (_tileTest is null || _testPattern is null) return;
        var selected = _tileStrip.Selected;
        var previous = Math.Clamp(_tileTest.SelectedTile == selected ? _previousTestTile : _tileTest.SelectedTile, 0, _host.Art.Tiles.Count - 1);
        _previousTestTile = previous;
        _tileTest.SelectedTile = selected;
        _tileTest.Tiles = _host.Art.Tiles;
        _tileTest.Dither = _host.Art.EditingLegacyTiles ? null : ArtControls.Dither(_host.MonochromeArt, ArtPalette);
        _tileTest.Palette = _host.Art.EditingLegacyTiles && _tileFormatBox?.SelectedItem is TileEditorFormat format ? format.Palette : ArtPalette;
        _tileTest.CanPaint = _testPattern.SelectedIndex == 5;
        var width = int.TryParse(_testWidth!.Text, out var w) ? Math.Clamp(w, 1, 64) : 8;
        var height = int.TryParse(_testHeight!.Text, out var h) ? Math.Clamp(h, 1, 64) : 6;
        if (_tileTest.CanPaint)
        {
            if (_tileTest.Map.Columns != width || _tileTest.Map.Rows != height)
                _tileTest.Map = _tileTest.Map.Window(0, 0, width, height);
            return;
        }
        var map = new TileMap(width, height);
        for (var y = 0; y < height; y++)
            for (var x = 0; x < width; x++)
            {
                var tile = _testPattern.SelectedIndex switch
                {
                    1 => (x + y) % 2 == 0 ? selected : previous,
                    2 => x % 2 == 0 ? selected : previous,
                    3 => y % 2 == 0 ? selected : previous,
                    4 => (selected + x % 2 + 2 * (y % 2)) % _host.Art.Tiles.Count,
                    _ => selected,
                };
                map.Set(x, y, tile);
            }
        _tileTest.Map = map;
    }
}
