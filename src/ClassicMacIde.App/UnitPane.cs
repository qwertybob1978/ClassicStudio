using System.IO;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Common;
using ClassicMacIde.Core.Platforms;
using static ClassicMacIde.App.PaneControls;

namespace ClassicMacIde.App;

/// <summary>The Unit editor: the sprite layers that make each unit of the strategy game, with a composed preview.</summary>
internal sealed class UnitPane : IEditorPane
{
    private readonly IEditorHost _host;
    private readonly StackPanel _unitInspector = AssetPane();
    private readonly ListBox _unitList = new() { MinWidth = 120, DisplayMemberPath = nameof(UnitBlueprint.Id) };
    private readonly Image _unitImage = new() { Stretch = Stretch.Uniform, Height = 190, Width = 190 };
    private readonly Slider _unitFrame = new() { Minimum = 0, Maximum = 4, TickFrequency = 1, IsSnapToTickEnabled = true };
    private readonly TextBlock _unitStatus = GameStatus();
    private UnitDocument _unit = new();
    private string? _unitPath, _project;

    public UnitPane(IEditorHost host)
    {
        _host = host;
        var art = AssetPane();
        art.Children.Add(_unitImage);
        RenderOptions.SetBitmapScalingMode(_unitImage, BitmapScalingMode.NearestNeighbor);
        AssetHeading(art, "Preview frame");
        art.Children.Add(_unitFrame);
        _unitFrame.ValueChanged += (_, _) => RefreshUnitPreview();
        _unitList.SelectionChanged += (_, _) => RefreshUnitInspector();
        var center = new DockPanel();
        DockPanel.SetDock(_unitList, Dock.Left);
        center.Children.Add(_unitList);
        center.Children.Add(art);
        Tab = new TabItem
        {
            Header = "Unit",
            Visibility = Visibility.Collapsed,
            Content = AssetEditorLayout(MarsEditorParts.Split(center, _unitInspector), _unitStatus,
                GameButton("Load", (_, _) => AssetEditorAction(_unitStatus, () => { if (AssetEditorKit.PickAsset(_host, "Unit documents", UnitDocument.FileExtension) is { } path) Open(path); })),
                GameButton("Save", (_, _) => AssetEditorAction(_unitStatus, Save)),
                GameButton("Add unit", (_, _) =>
                {
                    var index = _unit.Units.Count + 1;
                    while (_unit.Units.Any(u => u.Id == "unit" + index)) index++;
                    var blueprint = new UnitBlueprint { Id = "unit" + index };
                    _unit.Units.Add(blueprint);
                    BindUnits(blueprint);
                }),
                GameButton("Validate", (_, _) => AssetEditorAction(_unitStatus, () =>
                {
                    var errors = _unit.Validate(MarsSpriteSource());
                    _unitStatus.Text = errors.Count == 0 ? "Unit definitions are valid." : string.Join(Environment.NewLine, errors);
                }))),
        };
        // The art may have been edited in the Sprites editor since the unit was opened.
        ((FrameworkElement)Tab.Content).IsVisibleChanged += (_, e) => { if (e.NewValue is true) RefreshUnitPreview(); };
    }

    public string Id => EditorIds.Unit;

    public IReadOnlyList<string> Extensions { get; } = [UnitDocument.FileExtension];

    public TabItem Tab { get; }

    public bool Shows(EditorLayout layout) => layout.Unit;

    /// <summary>Another project or machine reads its own document, if it has one.</summary>
    public void LayoutApplied(EditorLayout layout)
    {
        var key = _host.ProjectFolder + "|" + _host.AssetPlatformId;
        if (_project == key) return;
        _project = key;
        // Unsaved edits of the document being replaced stay with its file.
        _host.DetachAsset(Id);
        _unitPath = AssetEditorKit.Files(_host, UnitDocument.FileExtension).FirstOrDefault();
        _unit = new UnitDocument();
        AssetEditorAction(_unitStatus, () => { if (_unitPath is not null) _unit = UnitDocument.Load(_unitPath); });
        BindUnits();
    }

    public void WorkspaceLoaded() => _host.TrackNewAsset("mars", UnitDocument.FileExtension, Id, () => _unit.ToJson());

    private void Save()
    {
        _host.SaveAsset("mars", UnitDocument.FileExtension, ref _unitPath, _unit.ToJson(), _unitStatus);
        if (_unitPath is { } path) _host.MarkAssetSaved(path, Id, () => _unit.ToJson());
    }

    public void Open(string path)
    {
        _unit = UnitDocument.FromJson(_host.ReadAsset(path, Id));
        _unitPath = path;
        _host.TrackAsset(path, Id, () => _unit.ToJson());
        BindUnits();
        if (!_host.ReadingWorkspace) _host.ShowWindow(Id);
        _unitStatus.Text = "Loaded " + Path.GetFileName(path);
    }

    private void BindUnits(UnitBlueprint? select = null)
    {
        _unitList.ItemsSource = _unit.Units.ToArray();
        _unitList.SelectedItem = select ?? _unit.Units.FirstOrDefault();
    }

    private SpriteDataset? MarsSpriteSource()
    {
        var file = AssetEditorKit.Files(_host, ".cmsprites").FirstOrDefault(path => Path.GetFileName(path) == _unit.SpriteSet);
        return file is null ? null : _host.SpriteArt(file);
    }

    private void RefreshUnitInspector()
    {
        _unitInspector.Children.Clear();
        if (_unitList.SelectedItem is not UnitBlueprint unit) { _unitImage.Source = null; return; }
        _unitInspector.DataContext = unit;
        AssetField(_unitInspector, "ID", nameof(UnitBlueprint.Id), RefreshUnitPreview);
        AssetField(_unitInspector, "Stats ID", nameof(UnitBlueprint.DataRef), RefreshUnitPreview);
        AssetField(_unitInspector, "Width", nameof(UnitBlueprint.Width), RefreshUnitPreview);
        AssetField(_unitInspector, "Height", nameof(UnitBlueprint.Height), RefreshUnitPreview);
        AssetField(_unitInspector, "Squad", nameof(UnitBlueprint.Members), RefreshUnitPreview);
        AssetHeading(_unitInspector, "Sprite layers");
        var layers = AssetGrid(false, ("Sprite", nameof(UnitLayer.Sprite)), ("X", nameof(UnitLayer.X)), ("Y", nameof(UnitLayer.Y)));
        AssetEditorAction(_unitStatus, () =>
        {
            var choices = MarsSpriteSource()?.Sprites.Where(s => s.Tile is null).Select(s => s.Name).ToArray() ?? [];
            layers.Columns[0] = new DataGridComboBoxColumn
            {
                Header = "Sprite",
                ItemsSource = choices,
                SelectedItemBinding = AssetBinding(nameof(UnitLayer.Sprite)),
                Width = new(3, DataGridLengthUnitType.Star)
            };
            _unitInspector.Children.Add(GameButton("Add layer", (_, _) =>
            {
                if (unit.Layers.Count >= 8 || choices.Length == 0) return;
                unit.Layers.Add(new UnitLayer { Sprite = choices[0] });
                layers.ItemsSource = unit.Layers.ToArray();
                RefreshUnitPreview();
            }));
        });
        layers.ItemsSource = unit.Layers.ToArray();
        AssetEditCommitted(layers, RefreshUnitPreview);
        _unitInspector.Children.Add(layers);
        _unitInspector.Children.Add(GameButton("Remove layer", (_, _) =>
        {
            if (layers.SelectedItem is not UnitLayer layer) return;
            unit.Layers.Remove(layer);
            layers.ItemsSource = unit.Layers.ToArray();
            RefreshUnitPreview();
        }));
        _unitInspector.Children.Add(GameButton("Remove unit", (_, _) => { _unit.Units.Remove(unit); BindUnits(); }));
        RefreshUnitPreview();
    }

    private void RefreshUnitPreview() => AssetEditorAction(_unitStatus, () =>
    {
        _unitImage.Source = null;
        if (_unitList.SelectedItem is not UnitBlueprint unit || unit.Width is < 1 or > 3 || unit.Height is < 1 or > 3 ||
            unit.Layers is null || MarsSpriteSource() is not { } sprites || sprites.Palette.Count == 0) return;
        var bitmap = _unit.Compose(unit, sprites, (int)_unitFrame.Value);
        var stride = bitmap.Width * 4;
        var pixels = new byte[stride * bitmap.Height];
        for (var y = 0; y < bitmap.Height; y++)
            for (var x = 0; x < bitmap.Width; x++)
            {
                var ink = bitmap.Get(x, y);
                if (ink == 0 || ink >= sprites.Palette.Count) continue;
                var color = sprites.Palette[ink];
                var offset = y * stride + x * 4;
                pixels[offset] = color.Blue;
                pixels[offset + 1] = color.Green;
                pixels[offset + 2] = color.Red;
                pixels[offset + 3] = 255;
            }
        _unitImage.Source = BitmapSource.Create(bitmap.Width, bitmap.Height, 96, 96, PixelFormats.Bgra32, null, pixels, stride);
    });
}
