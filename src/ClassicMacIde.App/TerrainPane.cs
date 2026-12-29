using System.IO;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Platforms;
using static ClassicMacIde.App.PaneControls;

namespace ClassicMacIde.App;

/// <summary>
/// The Terrain tab: paint and generate a height-field landscape, set its light and water, place the mission's objects
/// and walk through it in the game's renderer.
/// </summary>
internal sealed class TerrainPane : DocumentPane
{
    public override bool Shows(EditorLayout layout) => layout.Terrain;

    private enum TerrainTool { Raise, Lower, Flatten, Smooth, Roughen, Paint, River, Place, Remove, Look }

    private TerrainDocument _document = TerrainDocument.Create(128);
    private readonly TerrainMapCanvas _map;
    private readonly TerrainViewControl _view;
    private readonly TextBox _name;
    private readonly TextBlock _problems;
    private readonly ComboBox _tool, _material, _object, _size;
    private readonly Slider _radius, _strength, _target;
    private readonly List<(Slider Slider, Func<TerrainDocument, int> Read, Action<TerrainDocument, int> Write)> _settings = [];
    private readonly Stack<string> _undo = new();
    private readonly Stack<string> _redo = new();
    private (int X, int Y)? _river;
    private bool _updating;

    public TerrainPane(IEditorHost host)
        : base(host, EditorIds.Terrain, "Terrain", TerrainDocument.FileExtension)
    {
        _map = new TerrainMapCanvas();
        _view = new TerrainViewControl();
        _name = new TextBox { Text = "landscape", Width = 110, Margin = new Thickness(4) };
        _problems = new TextBlock { TextWrapping = TextWrapping.Wrap, Margin = new Thickness(4), Width = 220 };
        _tool = new ComboBox { ItemsSource = Enum.GetValues<TerrainTool>(), SelectedIndex = 0, Width = 90, Margin = new Thickness(4) };
        _material = new ComboBox { ItemsSource = TerrainDocument.MaterialNames, SelectedIndex = 4, Width = 80, Margin = new Thickness(4) };
        _object = new ComboBox { ItemsSource = TerrainDocument.ObjectTypes, SelectedIndex = 2, Width = 90, Margin = new Thickness(4) };
        _size = new ComboBox { ItemsSource = new[] { 64, 128, 256 }, SelectedItem = 128, Width = 60, Margin = new Thickness(4) };
        var mode = new ComboBox { ItemsSource = Enum.GetValues<TerrainMapMode>(), SelectedIndex = 0, Width = 90, Margin = new Thickness(4) };
        mode.SelectionChanged += (_, _) => { _map.Mode = (TerrainMapMode)mode.SelectedItem; _map.Refresh(); };

        var toolbar = new WrapPanel { Margin = new Thickness(4) };
        foreach (UIElement element in new UIElement[]
        {
            _name,
            GameButton("New", (_, _) => TerrainChange(() => _document = TerrainDocument.Create((int)_size.SelectedItem))),
            _size,
            GameButton("Load", (_, _) => LoadFile()),
            GameButton("Save", (_, _) => Save()),
            GameButton("Export C", (_, _) => TerrainExport()),
            GameButton("Undo", (_, _) => TerrainHistory(_undo, _redo)),
            GameButton("Redo", (_, _) => TerrainHistory(_redo, _undo)),
            TerrainLabel("View"), mode,
            GameButton("Zoom -", (_, _) => _map.SetZoom(_map.Zoom - 1)),
            GameButton("Zoom +", (_, _) => _map.SetZoom(_map.Zoom + 1)),
            Status,
        })
        {
            toolbar.Children.Add(element);
        }

        var tools = new StackPanel { Margin = new Thickness(4), Width = 240 };
        void Row(string label, UIElement element)
        {
            var row = new DockPanel();
            var text = TerrainLabel(label);
            text.Width = 80;
            row.Children.Add(text);
            row.Children.Add(element);
            tools.Children.Add(row);
        }

        Slider Range(string label, int low, int high, int value)
        {
            var slider = new Slider { Minimum = low, Maximum = high, Value = value, IsSnapToTickEnabled = true, TickFrequency = 1, Width = 150 };
            slider.ToolTip = value.ToString();
            slider.ValueChanged += (_, _) => slider.ToolTip = ((int)slider.Value).ToString();
            Row(label, slider);
            return slider;
        }

        Row("Tool", _tool);
        _radius = Range("Radius", 1, 32, 4);
        _strength = Range("Strength", 1, 32, 6);
        _target = Range("Flatten to", 0, 255, 80);
        Row("Material", _material);
        Row("Object", _object);

        void Setting(string label, int low, int high, Func<TerrainDocument, int> read, Action<TerrainDocument, int> write)
        {
            var slider = Range(label, low, high, read(_document));
            _settings.Add((slider, read, write));
            // one undo step for a drag of the slider
            slider.ValueChanged += (_, _) =>
            {
                if (_updating || read(_document) == (int)slider.Value) { return; }
                if (!slider.IsMouseCaptureWithin) { TerrainRemember(); }
                write(_document, (int)slider.Value);
                TerrainRefresh();
            };
            slider.PreviewMouseLeftButtonDown += (_, _) => TerrainRemember();
        }

        Setting("Light angle", 0, 359, d => d.Light.Angle, (d, v) => d.Light.Angle = v);
        Setting("Light height", 0, 89, d => d.Light.Elevation, (d, v) => d.Light.Elevation = v);
        Setting("Ambient", -16, 24, d => d.Light.Ambient, (d, v) => d.Light.Ambient = v);
        Setting("Ground noise", 0, 8, d => d.Light.BumpNoise, (d, v) => d.Light.BumpNoise = v);
        Setting("Water level", 0, 255, d => d.WaterLevel, (d, v) => d.WaterLevel = v);
        Setting("Snow line", 0, 255, d => d.SnowLine, (d, v) => d.SnowLine = v);
        Setting("Wade depth", 0, 32, d => d.WadeDepth, (d, v) => d.WadeDepth = v);

        var generators = new WrapPanel();
        void Generator(string text, Action action) => generators.Children.Add(GameButton(text, (_, _) => TerrainChange(action)));
        Generator("Fractal", () => _document.Heights = TerrainMath.Fractal(_document.Size, ++_document.Seed, 54, 40, 230));
        Generator("Erode", () => TerrainMath.Erode(_document, 4));
        Generator("Terraces", () => TerrainMath.Terraces(_document, 16));
        Generator("Island", () => TerrainMath.Island(_document));
        Generator("Auto materials", () => Array.Clear(_document.Materials));
        Generator("Resample to size", () => _document = TerrainMath.Resample(_document, (int)_size.SelectedItem));
        tools.Children.Add(generators);
        tools.Children.Add(_problems);

        _map.CellInput += TerrainInput;
        _map.CellHover += (x, y) =>
        {
            var surface = TerrainMath.Bake(_document)[y * _document.Size + x];
            Status.Text = $"{x},{y}  height {TerrainMath.Height(_document, x, y)}  {TerrainDocument.MaterialNames[surface >> 5]}  shade {surface & 31}";
        };
        _map.CellReleased += (x, y) =>
        {
            if (_river is { } from)
            {
                TerrainMath.River(_document, from.X, from.Y, x, y, Math.Max(1, (int)_radius.Value / 2),
                    Math.Max(0, _document.WaterLevel - 8), _document.Seed);
                _river = null;
            }

            TerrainRefresh();
        };

        var views = new DockPanel();
        var view = new Border { Child = _view, Margin = new Thickness(8), VerticalAlignment = VerticalAlignment.Top, HorizontalAlignment = HorizontalAlignment.Left };
        DockPanel.SetDock(view, Dock.Right);
        views.Children.Add(view);
        views.Children.Add(new ScrollViewer
        {
            HorizontalScrollBarVisibility = ScrollBarVisibility.Auto,
            VerticalScrollBarVisibility = ScrollBarVisibility.Auto,
            Content = new Border { Margin = new Thickness(8), HorizontalAlignment = HorizontalAlignment.Left, VerticalAlignment = VerticalAlignment.Top, Child = _map },
        });

        var layout = new DockPanel();
        DockPanel.SetDock(toolbar, Dock.Top);
        layout.Children.Add(toolbar);
        var side = new ScrollViewer { Content = tools, VerticalScrollBarVisibility = ScrollBarVisibility.Auto };
        DockPanel.SetDock(side, Dock.Left);
        layout.Children.Add(side);
        layout.Children.Add(views);
        layout.KeyDown += (_, e) =>
        {
            if ((Keyboard.Modifiers & ModifierKeys.Control) == 0 || e.Key is not (Key.Z or Key.Y)) { return; }
            if (e.Key == Key.Z) { TerrainHistory(_undo, _redo); } else { TerrainHistory(_redo, _undo); }
            e.Handled = true;
        };

        Tab.Content = layout;
        Tab.Visibility = Visibility.Collapsed;
        TerrainRefresh();
    }

    private static TextBlock TerrainLabel(string text) => new() { Text = text, VerticalAlignment = VerticalAlignment.Center, Margin = new Thickness(4, 0, 4, 0) };

    private void TerrainInput(int x, int y, bool first, bool eyedropper)
    {
        var tool = (TerrainTool)_tool.SelectedItem;
        if (eyedropper)
        {
            _target.Value = TerrainMath.Height(_document, x, y);
            _material.SelectedIndex = _document.Materials[y * _document.Size + x];
            _view.Place(x, y);
            return;
        }

        if (tool == TerrainTool.Look)
        {
            _view.Place(x, y);
            return;
        }

        if (tool == TerrainTool.River)
        {
            if (first) { TerrainRemember(); _river = (x, y); }
            return;
        }

        if (tool is TerrainTool.Place or TerrainTool.Remove)
        {
            if (!first) { return; }
            TerrainRemember();
            var type = (string)_object.SelectedItem;
            if (tool == TerrainTool.Remove) { _document.Objects.RemoveAll(o => Math.Abs(o.X - x) <= 3 && Math.Abs(o.Y - y) <= 3); }
            else
            {
                if (type is "start" or "extraction") { _document.Objects.RemoveAll(o => o.Type == type); }
                _document.Objects.Add(new TerrainObject { Type = type, X = x, Y = y });
            }

            return;
        }

        if (first) { TerrainRemember(); }
        var brush = Enum.Parse<TerrainMath.Brush>(tool.ToString());
        TerrainMath.Apply(_document, brush, x, y, (int)_radius.Value, (int)_strength.Value,
            brush == TerrainMath.Brush.Paint ? _material.SelectedIndex : (int)_target.Value);
        _map.Refresh();
    }

    private void TerrainRemember()
    {
        var state = _document.ToJson();
        if (_undo.TryPeek(out var last) && last == state) { return; }
        _undo.Push(state);
        _redo.Clear();
    }

    private void TerrainChange(Action change)
    {
        TerrainRemember();
        change();
        TerrainRefresh();
    }

    private void TerrainHistory(Stack<string> from, Stack<string> to)
    {
        if (from.Count == 0) { return; }
        to.Push(_document.ToJson());
        _document = TerrainDocument.FromJson(from.Pop());
        TerrainRefresh();
    }

    private PaletteDocument TerrainPalette()
    {
        if (Host.AssetsDirectory is { } assets)
        {
            var path = GameWorkspace.ResolveAssetPath(assets, Path.GetFileName(_document.Palette));
            try
            {
                if (File.Exists(path)) { return PaletteDocument.FromJson(File.ReadAllText(path)); }
            }
            catch (Exception error) when (AssetFileError(error))
            {
                Status.Text = error.Message;
            }
        }

        return Core.Platforms.Source.RidgefallProject.DefaultPalette();
    }

    private void TerrainRefresh()
    {
        if (_map is null) { return; }
        _updating = true;
        foreach (var (slider, read, _) in _settings) { slider.Value = read(_document); }
        _size.SelectedItem = _document.Size;
        _updating = false;

        var bases = TerrainPalette().Colors.ToArray();
        _map.Show(_document, TerrainRenderer.Palette(bases, 100));
        _view.Show(_document, phase => TerrainRenderer.Palette(bases, 100, phase));

        var problems = _document.Validate().Concat(TerrainMath.Playability(_document)).ToArray();
        _problems.Text = (problems.Length == 0 ? "The map is playable." : string.Join("\n", problems)) +
            $"\nIn the game: {_document.Size * _document.Size * 2 / 1024} KB.";
        Host.RefreshDirty();
    }

    private void TerrainExport()
    {
        var name = GameAssetName(_name.Text, "landscape");
        if (Host.AssetPath("terrain_" + name + ".h", Status) is not { } path) { return; }
        try
        {
            File.WriteAllText(path, TerrainExporters.Header(_document, name));
            Status.Text = "Exported " + Path.GetFileName(path);
            Host.RefreshProjectTree();
        }
        catch (Exception error) when (AssetFileError(error))
        {
            Status.Text = error.Message;
        }
    }

    protected override string DocumentName()
    {
        var name = GameAssetName(_name.Text, "landscape");
        _name.Text = name;
        return name;
    }

    protected override string DocumentText() => _document.ToJson();

    protected override void Write(string path)
    {
        _document.Save(path);
        Host.TrackAsset(path, Id, DocumentText);
    }

    private void LoadFile()
    {
        if (NamedPath(TerrainDocument.FileExtension) is not { } path) { return; }
        try { Open(path); }
        catch (Exception error) when (AssetFileError(error)) { Status.Text = error.Message; }
    }

    protected override void Read(string text, string path)
    {
        _document = TerrainDocument.FromJson(text);
        _name.Text = Path.GetFileNameWithoutExtension(path);
        _undo.Clear();
        _redo.Clear();
    }

    protected override void Tracked()
    {
        TerrainRefresh();
        if (_document.Objects.FirstOrDefault(o => o.Type == "start") is { } start) { _view.Place(start.X, start.Y); }
    }

    protected override void BringForward()
    {
        if (!Host.ReadingWorkspace) { Host.ShowWindow(Id); }
    }
}
