using System.IO;
using System.Text;
using System.Windows;
using System.Windows.Controls;
using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Common;
using ClassicMacIde.Core.Platforms;
using ClassicMacIde.Core.Platforms.Source;
using ClassicMacIde.Core.Testing;

using static ClassicMacIde.App.PaneControls;

namespace ClassicMacIde.App;

/// <summary>
/// The Tiles tab: a character/tile set editor plus a map painter (text screens, maps and scrolling levels)
/// for the C64, Apple II and Amiga. Assets live in <c>assets</c> beside the project and export as C arrays.
/// </summary>
internal sealed partial class TilesPane : IEditorPane
{
    /// <summary>The id under which the workspace tracks the map of a .cmmap file.</summary>
    internal const string MapAsset = EditorIds.Tiles + ".map";

    private readonly IArtHost _host;

    public string Id => EditorIds.Tiles;

    public IReadOnlyList<string> Extensions { get; } = [".tiles.json", ".cmmap"];

    public TabItem Tab { get; }

    public bool Shows(EditorLayout layout) => layout.Tiles;

    private static readonly TileEditorFormat[] TileFormats =
    [
        new("c64", "C64 characters 8x8 (hires)", 8, 8, 2, 40, 25, RetroPalette.Commodore64),
        new("c64", "C64 characters 4x8 (multicolor)", 4, 8, 4, 40, 25, RetroPalette.Commodore64),
        new("apple2", "Apple II Hi-Res tiles 7x8", 7, 8, 2, 40, 24, RetroPalette.GrayRamp(2)),
        new("archimedes", "Acorn tiles 8x8 (16 colors)", 8, 8, 16, 40, 32, RetroPalette.Commodore64),
        new("amiga", "Amiga tiles 16x16 (4 colors)", 16, 16, 4, 20, 16, RetroPalette.GrayRamp(4)),
        new("msx", "MSX1 screen 2 tiles 8x8 (2 colours per row)", 8, 8, 16, 32, 24, RetroPalette.Tms9918),
        new("msx", "MSX2 screen 5 tiles 8x8", 8, 8, 16, 32, 24, RetroPalette.Msx2Game),
        new("megadrive", "Mega Drive patterns 8x8 (16 colours)", 8, 8, 16, 40, 28, RetroPalette.MegaDrive),
        new("portable", ClassicMacIde.Core.Platforms.Source.WorkshopGameAssets.TileFormat, 8, 8, 16, 12, 8, RetroPalette.Commodore64),
    ];

    private readonly TileStripControl _tileStrip;
    private readonly TileMapControl _tileMapView;
    private readonly PixelEditorControl _tileEditor;
    private readonly ComboBox _tileFormatBox;
    private readonly TextBox _tileNameBox;
    private readonly TextBlock _tileStatus;
    private readonly WrapPanel _tileSwatches;
    private readonly CheckBox _tileLevelBox;

    public TilesPane(IArtHost host)
    {
        _host = host;
        _tileStrip = new TileStripControl { AllowMultiple = true, NameOf = TileDisplayName, UsageOf = TileUsage };
        _tileStrip.ReorderRequested += MoveDatasetTile;
        _tileMapView = new TileMapControl();
        _tileEditor = new PixelEditorControl { CellSize = 14 };
        _tileFormatBox = new ComboBox { ItemsSource = TileFormats.Where(f => f.PlatformId == "c64").ToArray(), SelectedIndex = 0, MinWidth = 230, Margin = new Thickness(4) };
        _tileNameBox = new TextBox { Text = "tiles1", Width = 120, Margin = new Thickness(4) };
        _tileStatus = new TextBlock { Margin = new Thickness(8, 0, 8, 0), VerticalAlignment = VerticalAlignment.Center };
        _tileStatus.SetResourceReference(TextBlock.ForegroundProperty, "Theme.MutedText");
        _tileSwatches = new WrapPanel { Margin = new Thickness(4) };
        _tileLevelBox = new CheckBox { Content = "Scrolling level (3 screens wide)", Margin = new Thickness(6, 0, 6, 0), VerticalAlignment = VerticalAlignment.Center };
        _tileLevelBox.Checked += (_, _) => ApplyTileFormat();
        _tileLevelBox.Unchecked += (_, _) => ApplyTileFormat();

        Button Make(string text, RoutedEventHandler handler)
        {
            var button = new Button { Content = text, Margin = new Thickness(2), Padding = new Thickness(8, 2, 8, 2) };
            button.Click += handler;
            return button;
        }

        var fill = new CheckBox { Content = "Fill map", Margin = new Thickness(6, 0, 6, 0), VerticalAlignment = VerticalAlignment.Center };
        fill.Checked += (_, _) => _tileMapView.FillMode = true;
        fill.Unchecked += (_, _) => _tileMapView.FillMode = false;
        var toolbar = new WrapPanel { Margin = new Thickness(4) };
        foreach (UIElement element in new UIElement[]
        {
            _tileFormatBox, _tileNameBox, _tileLevelBox, fill,
            Make("Add tile", (_, _) => AddDatasetTile(false)),
            Make("Duplicate tile", (_, _) => AddDatasetTile(true)),
            Make("Copy tiles", (_, _) => CopyDatasetTiles()),
            Make("Paste tiles", (_, _) => PasteDatasetTiles()),
            Make("Swap tiles", (_, _) => SwapDatasetTiles()),
            Make("Remove tile", (_, _) => RemoveDatasetTile()),
            Make("Tile properties", (_, _) => EditTileProperties()),
            Make("Game tiles", (_, _) => { _host.Art.EditingLegacyTiles = false; BindDataset(); }),
            Make("Legacy map", (_, _) => { _host.Art.EditingLegacyTiles = _host.Art.LegacyTiles is not null; BindDataset(); }),
            Make("Import PNG", (_, _) => ImportDatasetTile()),
            Make("Undo art", (_, _) => _host.UndoArt()),
            Make("Redo art", (_, _) => _host.RedoArt()),
            Make("Clear tile", (_, _) => { _host.RecordArt(); _tileEditor.Bitmap.Fill(0); _tileEditor.InvalidateVisual(); RefreshViews(); }),
            Make("Clear map", (_, _) => { if (_tileMapView.CanPaint) { _host.RecordArt(); _host.Art.Map.Fill(0); _tileMapView.InvalidateVisual(); _host.RefreshDirty(); } }),
            Make("Save art", (_, _) => AssetEditorAction(_tileStatus, () => _host.SaveArt())),
            Make("Export .tiles.json", SaveTiles_Click),
            Make("Import .tiles.json", LoadTiles_Click),
            Make("Copy legacy tiles to art", (_, _) => CopyLegacyTilesToArt()),
            Make("Export C", ExportTiles_Click),
            _tileStatus,
        })
        {
            toolbar.Children.Add(element);
        }

        _tileFormatBox.SelectionChanged += (_, _) => ApplyTileFormat();
        _tileStrip.SelectionChanged += (_, _) =>
        {
            _tileEditor.Bitmap = _host.Art.Tiles[_tileStrip.Selected];
            _tileMapView.SelectedTile = Math.Min(_tileStrip.Selected, (_host.Art.LegacyTiles ?? _host.Art.Tiles).Count - 1);
            RefreshTileTest();
        };
        _tileEditor.PreviewMouseDown += (_, _) => _host.RecordArt();
        _tileEditor.BitmapChanged += (_, _) => RefreshViews();
        _tileMapView.PreviewMouseDown += (_, _) => { if (_tileMapView.CanPaint) _host.RecordArt(); };
        _tileMapView.MapChanged += (_, _) => _host.RefreshDirty();

        var left = new DockPanel { Margin = new Thickness(8), Width = 280 };
        DockPanel.SetDock(_tileSwatches, Dock.Top);
        left.Children.Add(_tileSwatches);
        var editorHost = new Border { Margin = new Thickness(0, 4, 0, 8), HorizontalAlignment = HorizontalAlignment.Left, Child = _tileEditor };
        DockPanel.SetDock(editorHost, Dock.Top);
        left.Children.Add(editorHost);
        var zoom = new Slider { Minimum = 1, Maximum = 8, Value = 3, TickFrequency = 1, IsSnapToTickEnabled = true, ToolTip = "Tile matrix zoom" };
        zoom.ValueChanged += (_, _) => { _tileStrip.Scale = zoom.Value; _tileStrip.Refresh(); };
        DockPanel.SetDock(zoom, Dock.Top);
        left.Children.Add(zoom);
        left.Children.Add(new ScrollViewer { VerticalScrollBarVisibility = ScrollBarVisibility.Auto, HorizontalScrollBarVisibility = ScrollBarVisibility.Auto, Content = _tileStrip });

        var layout = new DockPanel();
        DockPanel.SetDock(toolbar, Dock.Top);
        layout.Children.Add(toolbar);
        DockPanel.SetDock(left, Dock.Left);
        layout.Children.Add(left);
        var test = CreateTileTest();
        DockPanel.SetDock(test, Dock.Right);
        layout.Children.Add(test);
        layout.Children.Add(new ScrollViewer
        {
            HorizontalScrollBarVisibility = ScrollBarVisibility.Auto,
            VerticalScrollBarVisibility = ScrollBarVisibility.Auto,
            Content = new Border { Margin = new Thickness(8), HorizontalAlignment = HorizontalAlignment.Left, VerticalAlignment = VerticalAlignment.Top, Child = _tileMapView },
        });

        Tab = new TabItem { Header = "Tiles", Content = layout };
        ApplyTileFormat();
    }

    /// <summary>The formats the format box offers.</summary>
    internal IEnumerable<TileEditorFormat> Formats => _tileFormatBox.Items.Cast<TileEditorFormat>();

    /// <summary>Offers the formats of a platform; the first one becomes the selected format.</summary>
    internal void OfferFormats(string platformId, SourceRetroPlatform? module, EditorLayout layout)
    {
        _tileFormatBox.ItemsSource = (module?.TileFormats ?? []).Concat(TileFormats.Where(format => format.PlatformId == platformId ||
            (format.PlatformId == "portable" && layout.Tiles))).ToArray();
        _tileFormatBox.SelectedIndex = _tileFormatBox.Items.Count > 0 ? 0 : -1;
    }

    internal TileMapControl MapView => _tileMapView;

    public void Open(string path)
    {
        if (path.EndsWith(".cmmap", StringComparison.OrdinalIgnoreCase))
        {
            _host.OpenGeneratedMap(path);
            return;
        }

        Load(path);
        if (!_host.ReadingWorkspace) _host.Show(Id);
    }

    /// <summary>Says something on the editor's status line.</summary>
    internal void Say(string text) => _tileStatus.Text = text;

    internal TileEditorFormat CurrentFormat => (TileEditorFormat)_tileFormatBox.SelectedItem;

    private string TileName => System.Text.RegularExpressions.Regex.IsMatch(_tileNameBox.Text, "^[A-Za-z_][A-Za-z0-9_]*$") ? _tileNameBox.Text : "tiles1";

    internal void RefreshViews()
    {
        var index = _tileStrip.Selected;
        _tileStrip.InvalidateTile(index);
        _tileMapView.InvalidateTile(index);
        _tileTest?.InvalidateTile(index);
        _host.RefreshLevelArt();
        _host.RefreshDirty();
    }

    internal void ApplyTileFormat()
    {
        if (_tileFormatBox.SelectedItem is null)
        {
            return;
        }

        if (!_host.Art.TilesFollowTheFormat) return;
        var format = CurrentFormat;
        _host.DetachAsset(MapAsset);
        _host.Art.NewTiles(format.TileWidth, format.TileHeight, format.Colors,
            format.Columns * (_tileLevelBox.IsChecked == true ? 3 : 1), format.Rows);
        BindTileModel();
        _tileSwatches.Children.Clear();
        for (var index = 0; index < Math.Min(format.Colors, format.Palette.Colors.Count); index++)
        {
            var color = format.Palette.Colors[index];
            var swatch = new Button
            {
                Width = 24,
                Height = 24,
                Margin = new Thickness(2),
                Background = new System.Windows.Media.SolidColorBrush(System.Windows.Media.Color.FromRgb(color.Red, color.Green, color.Blue)),
                ToolTip = $"Color {index}",
                Tag = index,
            };
            swatch.Click += (_, _) => _tileEditor.CurrentColor = (int)swatch.Tag;
            _tileSwatches.Children.Add(swatch);
        }

        _tileStatus.Text = "Pick a tile, draw it, then paint it into the map. Right button erases.";
    }

    internal void BindTileModel()
    {
        var palette = _host.Art.EditingLegacyTiles && _tileFormatBox?.SelectedItem is TileEditorFormat format ? format.Palette : ArtPalette;
        _tileStrip.Palette = palette;
        _tileStrip.Columns = Math.Max(4, 280 / (int)(TileDrawing.TileDrawWidth(_host.Art.Tiles, _tileStrip.Scale) + 2));
        _tileStrip.Tiles = _host.Art.Tiles;
        _tileMapView.Palette = palette;
        _tileMapView.Tiles = _host.Art.LegacyTiles ?? _host.Art.Tiles;
        _tileMapView.CanPaint = _host.Art.LegacyTiles is null || _host.Art.EditingLegacyTiles;
        _tileMapView.Map = _host.Art.Map;
        _tileEditor.Palette = palette;
        _tileEditor.CurrentColor = 1;
        _tileStrip.Select(_tileStrip.Selected);
    }

    /// <summary>
    /// A project with no tile art of its own: what is drawn in the Tiles editor is saved as a new .tiles.json, so that it
    /// is not lost. Nothing is written while the tiles and the map are blank.
    /// </summary>
    internal void TrackNewTiles() => _host.TrackNewAsset("tiles1", ".tiles.json", Id, () =>
        _host.Art.NewTilesText((_tileFormatBox?.SelectedItem as TileEditorFormat)?.Name, _host.OpenMapPath is not null));

    private bool TryGetTilePath(string extension, out string path)
    {
        path = string.Empty;
        if (_host.AssetsDirectory is not { } directory)
        {
            _tileStatus.Text = "Open or save a project first; assets are stored beside it.";
            return false;
        }

        Directory.CreateDirectory(directory);
        path = GameWorkspace.EnsureAssetPath(directory, TileName + extension);
        return true;
    }

    private void SaveTiles_Click(object sender, RoutedEventArgs e)
    {
        if (TryGetTilePath(".tiles.json", out var path))
        {
            File.WriteAllText(path, _host.Art.ShownTilesText(CurrentFormat.Name));
            _tileStatus.Text = "Saved " + Path.GetFileName(path);
            _host.RefreshProjectTree();
        }
    }

    private void LoadTiles_Click(object sender, RoutedEventArgs e)
    {
        if (AssetEditorKit.PickAsset(_host, "Tile maps", ".tiles.json") is { } path) Load(path);
    }

    internal void Load(string path)
    {
        try
        {
            using var document = System.Text.Json.JsonDocument.Parse(_host.ReadAsset(path, Id));
            var formatName = document.RootElement.GetProperty("Format").GetString();
            var format = _tileFormatBox.Items.OfType<TileEditorFormat>().FirstOrDefault(item => item.Name == formatName);
            if (format is null)
            {
                throw new InvalidDataException("This tile format is unavailable on the active platform.");
            }

            var tiles = TileSet.FromJson(document.RootElement.GetProperty("Tiles").GetString()!);
            var map = TileMap.FromJson(document.RootElement.GetProperty("Map").GetString()!);
            if (tiles.TileWidth != format.TileWidth || tiles.TileHeight != format.TileHeight ||
                tiles.ColorCount != format.Colors)
            {
                throw new InvalidDataException("Saved tiles do not match the specified format.");
            }

            if (path.EndsWith(".tiles.json", StringComparison.OrdinalIgnoreCase))
                _tileNameBox.Text = Path.GetFileName(path)[..^".tiles.json".Length];
            _tileFormatBox.SelectedItem = format;
            _host.DetachAsset(MapAsset);
            // Without tile art in the sprite set, this file is the art: its map can be painted.
            _host.Art.LoadLegacyTiles(tiles, map, edit: !_host.ReadingWorkspace || DatasetTiles.Items(_host.Art.Dataset).Length == 0);
            BindTileModel();
            _host.TrackAsset(path, Id, () => _host.Art.LegacyTilesText(format.Name, tiles, _host.OpenMapPath is not null));
            _tileStatus.Text = "Loaded " + Path.GetFileName(path);
        }
        catch (Exception error) when (error is InvalidDataException or IOException or UnauthorizedAccessException or System.Text.Json.JsonException or FormatException or KeyNotFoundException or InvalidOperationException or ArgumentException or OverflowException)
        {
            if (_host.ReadingWorkspace) throw;
            _tileStatus.Text = "Could not load: " + error.Message;
        }
    }

    private void ExportTiles_Click(object sender, RoutedEventArgs e)
    {
        if (!TryGetTilePath(".tiles.h", out var path))
        {
            return;
        }

        try
        {
            var name = TileName;
            var format = CurrentFormat.Name;
            var msx = CurrentFormat.PlatformId == "msx";
            var export = (RetroPlatformCatalog.FindBuiltIn(CurrentFormat.PlatformId) as SourceRetroPlatform)?.ExportTileArt;
            var megaDrive = CurrentFormat.PlatformId == "megadrive";
            var characters = msx || export is not null || megaDrive ? [] : format == ClassicMacIde.Core.Platforms.Source.WorkshopGameAssets.TileFormat
                ? Enumerable.Range(0, _host.Art.Tiles.Count).SelectMany(i => AssetExporters.ToChunky(_host.Art.Tiles[i])).ToArray()
                : format.StartsWith("C64", StringComparison.Ordinal) ? TileExporters.ToCommodore64Charset(_host.Art.Tiles)
                : format.StartsWith("Apple", StringComparison.Ordinal) ? TileExporters.ToAppleHiResShapes(_host.Art.Tiles)
                : TileExporters.ToAmigaInterleavedTiles(_host.Art.Tiles, 2);
            var text = new StringBuilder();
            text.AppendLine($"/* {format}: {_host.Art.Tiles.Count} tiles, map {_host.Art.Map.Columns}x{_host.Art.Map.Rows} (generated by the Tiles editor) */");
            text.AppendLine($"#define {name.ToUpperInvariant()}_TILES {_host.Art.Tiles.Count}");
            text.AppendLine($"#define {name.ToUpperInvariant()}_COLUMNS {_host.Art.Map.Columns}");
            text.AppendLine($"#define {name.ToUpperInvariant()}_ROWS {_host.Art.Map.Rows}");
            text.Append(megaDrive
                ? MegaDriveArtExporter.TilesC(name, [.. Enumerable.Range(0, _host.Art.Tiles.Count).Select(i => _host.Art.Tiles[i])])
                : export is not null
                ? export(name, [.. Enumerable.Range(0, _host.Art.Tiles.Count).Select(i => _host.Art.Tiles[i])])
                : msx
                ? MsxSpriteExporters.TilesC(name, [.. Enumerable.Range(0, _host.Art.Tiles.Count).Select(i => _host.Art.Tiles[i])], format.StartsWith("MSX2", StringComparison.Ordinal))
                : AssetExporters.ToCArray(name + "_chars", characters, 8));
            text.Append(AssetExporters.ToCArray(name + "_map", TileExporters.ToScreenBytes(_host.Art.Map), _host.Art.Map.Columns));
            text.Append(AssetExporters.ToCArray(name + "_map_columns", TileExporters.ToColumnMajorBytes(_host.Art.Map), _host.Art.Map.Rows));
            File.WriteAllText(path, text.ToString());
            _tileStatus.Text = "Exported " + Path.GetFileName(path);
            _host.RefreshProjectTree();
        }
        catch (ArgumentException error)
        {
            _tileStatus.Text = error.Message;
        }
    }
}
