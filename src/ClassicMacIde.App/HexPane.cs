using ClassicMacIde.Core.Platforms;
using System.Globalization;
using System.IO;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;
using ClassicMacIde.Core.Assets;

namespace ClassicMacIde.App;

/// <summary>The Map strategy tab: hex/grid maps, terrain and unit tables, scenarios, province graphs and C export.</summary>
internal sealed class HexPane : IEditorPane
{
    private readonly IEditorHost _host;

    public string Id => EditorIds.Hex;

    /// <summary>None: a project opens its strategy map itself, loading the workspace must not.</summary>
    public IReadOnlyList<string> Extensions { get; } = [];

    public TabItem Tab { get; }

    public bool Shows(EditorLayout layout) => layout.Hex;

    /// <summary>A newly opened project has no strategy map open yet.</summary>
    public void ForgetOpenMap() => _openStrategyMapPath = null;

    public void WorkspaceLoaded() => TrackNewHexMap();

    private HexMap _map = HexMapSamples.Wargame20x15();
    private readonly HexMapControl _view;
    private readonly ComboBox _gridBox;
    private readonly ComboBox _toolBox;
    private readonly ComboBox _terrainBox;
    private readonly ComboBox _unitBox;
    private readonly ComboBox _sideBox;
    private readonly ComboBox _scenarioBox;
    private readonly TextBox _nameBox;
    private readonly TextBox _columnsBox;
    private readonly TextBox _rowsBox;
    private readonly TextBox _terrainText;
    private readonly TextBox _unitText;
    private readonly CheckBox _zocBox;
    private readonly TextBlock _status;
    private bool _updating;

    public HexPane(IEditorHost host)
    {
        _host = host;
        _view = new HexMapControl();
        _nameBox = new TextBox { Text = "river_war", Width = 100, Margin = new Thickness(4) };
        _columnsBox = new TextBox { Text = "20", Width = 36, Margin = new Thickness(2) };
        _rowsBox = new TextBox { Text = "15", Width = 36, Margin = new Thickness(2) };
        _gridBox = new ComboBox { ItemsSource = new[] { "Hex pointy", "Hex flat", "Square" }, SelectedIndex = 0, Margin = new Thickness(4) };
        _toolBox = new ComboBox { ItemsSource = Enum.GetValues<HexTool>(), SelectedIndex = 0, Margin = new Thickness(4), ToolTip = "Left button applies, right button erases" };
        _terrainBox = new ComboBox { MinWidth = 90, Margin = new Thickness(4) };
        _unitBox = new ComboBox { MinWidth = 90, Margin = new Thickness(4) };
        _sideBox = new ComboBox { MinWidth = 70, Margin = new Thickness(4) };
        _scenarioBox = new ComboBox { MinWidth = 130, Margin = new Thickness(4) };
        _zocBox = new CheckBox { Content = "Zones of control", Margin = new Thickness(6, 0, 6, 0), VerticalAlignment = VerticalAlignment.Center };
        _terrainText = new TextBox { AcceptsReturn = true, Height = 120, Margin = new Thickness(4), FontFamily = new FontFamily("Consolas"), VerticalScrollBarVisibility = ScrollBarVisibility.Auto };
        _unitText = new TextBox { AcceptsReturn = true, Height = 90, Margin = new Thickness(4), FontFamily = new FontFamily("Consolas"), VerticalScrollBarVisibility = ScrollBarVisibility.Auto };
        _status = new TextBlock { Margin = new Thickness(8, 0, 8, 0), VerticalAlignment = VerticalAlignment.Center };
        _status.SetResourceReference(TextBlock.ForegroundProperty, "Theme.MutedText");
        var zoom = new Slider { Minimum = 8, Maximum = 48, Value = 20, Width = 100, Margin = new Thickness(4), ToolTip = "Zoom" };

        Button Make(string text, RoutedEventHandler handler)
        {
            var button = new Button { Content = text, Margin = new Thickness(2), Padding = new Thickness(8, 2, 8, 2) };
            button.Click += handler;
            return button;
        }

        TextBlock Label(string text) => new() { Text = text, Margin = new Thickness(6, 0, 0, 0), VerticalAlignment = VerticalAlignment.Center };

        var toolbar = new WrapPanel { Margin = new Thickness(4) };
        foreach (UIElement element in new UIElement[]
        {
            _nameBox, _gridBox, _columnsBox, _rowsBox,
            Make("New map", (_, _) => NewHexMap()),
            Make("Sample", (_, _) => { LoadHexMap(HexMapSamples.Wargame20x15()); TrackNewHexMap(); }),
            Make("Save", SaveHex_Click), Make("Load", LoadHex_Click), Make("Export C", ExportHex_Click), Make("Check", CheckHex_Click),
            Label("Tool"), _toolBox, Label("Terrain"), _terrainBox, Label("Unit"), _unitBox, Label("Side"), _sideBox,
            Label("Scenario"), _scenarioBox, Make("Add scenario", (_, _) => AddHexScenario()),
            _zocBox, Label("Zoom"), zoom, _status,
        })
        {
            toolbar.Children.Add(element);
        }

        var apply = Make("Apply tables", (_, _) => ApplyHexTables());
        var side = new StackPanel { Width = 330, Margin = new Thickness(8) };
        side.Children.Add(new TextBlock { Text = "Terrain: name, glyph, defence %, cost per unit class (255 = impassable)", TextWrapping = TextWrapping.Wrap });
        side.Children.Add(_terrainText);
        side.Children.Add(new TextBlock { Text = "Unit types: name, glyph, class index, move, attack, defence", TextWrapping = TextWrapping.Wrap });
        side.Children.Add(_unitText);
        side.Children.Add(new TextBlock { Text = "Classes and sides are edited in the .cmhex file; provinces: Province tool adds, Link tool joins two.", TextWrapping = TextWrapping.Wrap });
        side.Children.Add(apply);

        _view.Edited += (_, _) => _status.Text = string.Empty;
        zoom.ValueChanged += (_, _) => _view.CellSize = zoom.Value;
        _toolBox.SelectionChanged += (_, _) => { if (_toolBox.SelectedItem is HexTool tool) { _view.Tool = tool; } };
        _terrainBox.SelectionChanged += (_, _) => _view.TerrainIndex = Math.Max(0, _terrainBox.SelectedIndex);
        _unitBox.SelectionChanged += (_, _) => _view.UnitTypeIndex = Math.Max(0, _unitBox.SelectedIndex);
        _sideBox.SelectionChanged += (_, _) => _view.Side = Math.Max(0, _sideBox.SelectedIndex);
        _scenarioBox.SelectionChanged += (_, _) =>
        {
            _view.ScenarioIndex = Math.Max(0, _scenarioBox.SelectedIndex);
            _view.InvalidateVisual();
        };
        _zocBox.Checked += (_, _) => { if (!_updating) { _map.Rules.ZonesOfControl = true; } };
        _zocBox.Unchecked += (_, _) => { if (!_updating) { _map.Rules.ZonesOfControl = false; } };

        var layout = new DockPanel();
        DockPanel.SetDock(toolbar, Dock.Top);
        layout.Children.Add(toolbar);
        DockPanel.SetDock(side, Dock.Right);
        layout.Children.Add(side);
        layout.Children.Add(new ScrollViewer
        {
            HorizontalScrollBarVisibility = ScrollBarVisibility.Auto,
            VerticalScrollBarVisibility = ScrollBarVisibility.Auto,
            Content = new Border { Margin = new Thickness(8), HorizontalAlignment = HorizontalAlignment.Left, VerticalAlignment = VerticalAlignment.Top, Child = _view },
        });

        Tab = new TabItem { Header = "Map strategy", Content = layout };
        LoadHexMap(_map);
        ApplyPlatform(_host.AssetPlatformId);
    }

    /// <summary>Shows the tab only on platforms that export strategy maps; the editor layout decides afterwards.</summary>
    public void ApplyPlatform(string platformId) =>
        Tab.Visibility = HexEditorPlatforms.IsVisible(platformId) ? Visibility.Visible : Visibility.Collapsed;

    private void LoadHexMap(HexMap map)
    {
        _updating = true;
        try
        {
            _openStrategyMapPath = null;
            _host.DetachAsset(Id);
            _map = map;
            if (_map.Scenarios.Count == 0)
            {
                _map.Scenarios.Add(new Scenario { Name = "Scenario 1" });
            }

            _nameBox.Text = map.Name;
            _gridBox.SelectedIndex = (int)map.Grid;
            _columnsBox.Text = map.Columns.ToString(CultureInfo.InvariantCulture);
            _rowsBox.Text = map.Rows.ToString(CultureInfo.InvariantCulture);
            _zocBox.IsChecked = map.Rules.ZonesOfControl;
            _view.Map = map;
            RefreshHexLists();
        }
        finally
        {
            _updating = false;
        }
    }

    private void RefreshHexLists()
    {
        _terrainBox.ItemsSource = _map.Terrain.Select(t => t.Name).ToList();
        _terrainBox.SelectedIndex = 0;
        _unitBox.ItemsSource = _map.UnitTypes.Select(t => t.Name).ToList();
        _unitBox.SelectedIndex = _map.UnitTypes.Count > 0 ? 0 : -1;
        _sideBox.ItemsSource = _map.Sides.ToList();
        _sideBox.SelectedIndex = 0;
        _scenarioBox.ItemsSource = _map.Scenarios.Select(s => s.Name).ToList();
        _scenarioBox.SelectedIndex = 0;
        _terrainText.Text = string.Join(Environment.NewLine, _map.Terrain.Select(t => $"{t.Name}, {t.Glyph}, {t.Defence}, {string.Join(" ", t.MoveCosts)}"));
        _unitText.Text = string.Join(Environment.NewLine, _map.UnitTypes.Select(u => $"{u.Name}, {u.Glyph}, {u.UnitClass}, {u.Move}, {u.Attack}, {u.Defence}"));
    }

    private void NewHexMap()
    {
        if (!int.TryParse(_columnsBox.Text, out var columns) || !int.TryParse(_rowsBox.Text, out var rows)
            || columns is < 1 or > HexMap.MaxSize || rows is < 1 or > HexMap.MaxSize)
        {
            _status.Text = "Columns and rows must be 1 to 255.";
            return;
        }

        var name = System.Text.RegularExpressions.Regex.IsMatch(_nameBox.Text, "^[A-Za-z_][A-Za-z0-9_]{0,15}$") ? _nameBox.Text : "map1";
        var map = new HexMap(name, (MapGrid)Math.Max(0, _gridBox.SelectedIndex), columns, rows);
        map.Terrain.Add(new TerrainType { Name = "Water", Glyph = "~", MoveCosts = [HexMap.Impassable] });
        map.Terrain.Add(new TerrainType { Name = "Forest", Glyph = "f", Defence = 25, MoveCosts = [2] });
        map.UnitTypes.Add(new UnitType { Name = "Infantry", Glyph = "I" });
        LoadHexMap(map);
        TrackNewHexMap();
    }

    /// <summary>A map that came from no file is saved under its own name.</summary>
    private void TrackNewHexMap() => _host.TrackNewAsset(_map.Name, HexMap.FileExtension, Id, () => _map.ToJson());

    private void AddHexScenario()
    {
        _map.Scenarios.Add(new Scenario { Name = "Scenario " + (_map.Scenarios.Count + 1).ToString(CultureInfo.InvariantCulture) });
        _scenarioBox.ItemsSource = _map.Scenarios.Select(s => s.Name).ToList();
        _scenarioBox.SelectedIndex = _map.Scenarios.Count - 1;
    }

    /// <summary>Re-reads the two text tables (one entry per line) into the map's terrain and unit-type lists.</summary>
    private void ApplyHexTables()
    {
        try
        {
            var classes = _map.UnitClasses.Count;
            var terrain = new List<TerrainType>();
            foreach (var line in _terrainText.Text.Split('\n', StringSplitOptions.RemoveEmptyEntries | StringSplitOptions.TrimEntries))
            {
                var parts = line.Split(',', StringSplitOptions.TrimEntries);
                var costs = parts[3].Split(' ', StringSplitOptions.RemoveEmptyEntries).Select(int.Parse).ToArray();
                terrain.Add(new TerrainType { Name = parts[0], Glyph = parts[1], Defence = int.Parse(parts[2], CultureInfo.InvariantCulture), MoveCosts = costs });
            }

            var units = new List<UnitType>();
            foreach (var line in _unitText.Text.Split('\n', StringSplitOptions.RemoveEmptyEntries | StringSplitOptions.TrimEntries))
            {
                var p = line.Split(',', StringSplitOptions.TrimEntries);
                units.Add(new UnitType { Name = p[0], Glyph = p[1], UnitClass = int.Parse(p[2], CultureInfo.InvariantCulture), Move = int.Parse(p[3], CultureInfo.InvariantCulture), Attack = int.Parse(p[4], CultureInfo.InvariantCulture), Defence = int.Parse(p[5], CultureInfo.InvariantCulture) });
            }

            _map.Terrain = terrain;
            _map.UnitTypes = units;
            _ = classes;
            var problems = _map.Validate();
            _status.Text = problems.Count == 0 ? "Tables applied." : problems[0];
            var terrainIndex = _terrainBox.SelectedIndex;
            _terrainBox.ItemsSource = terrain.Select(t => t.Name).ToList();
            _terrainBox.SelectedIndex = Math.Min(Math.Max(0, terrainIndex), terrain.Count - 1);
            _unitBox.ItemsSource = units.Select(t => t.Name).ToList();
            _unitBox.SelectedIndex = units.Count > 0 ? 0 : -1;
            _view.InvalidateVisual();
        }
        catch (Exception error) when (error is FormatException or IndexOutOfRangeException or OverflowException)
        {
            _status.Text = "Bad table line: " + error.Message;
        }
    }

    private string? _openStrategyMapPath;

    public void Open(string path)
    {
        _host.Show(Id);
        try
        {
            var map = HexMap.FromJson(_host.ReadAsset(path, Id));
            var problems = map.Validate();
            if (problems.Count != 0)
            {
                throw new InvalidDataException(problems[0]);
            }
            LoadHexMap(map);
            _openStrategyMapPath = path;
            _host.TrackAsset(path, Id, () => _map.ToJson());
            _status.Text = "Loaded " + Path.GetFileName(path);
        }
        catch (Exception error) when (error is InvalidDataException or IOException or UnauthorizedAccessException)
        {
            _status.Text = "Could not load: " + error.Message;
        }
    }

    private string? HexPath(string extension)
    {
        if (_host.AssetsDirectory is not { } directory)
        {
            _status.Text = "Open or save a project first; assets are stored beside it.";
            return null;
        }

        Directory.CreateDirectory(directory);
        return GameWorkspace.ResolveAssetPath(directory, _map.Name + extension);
    }

    private void SaveHex_Click(object sender, RoutedEventArgs e)
    {
        if ((_openStrategyMapPath ?? HexPath(HexMap.FileExtension)) is { } path)
        {
            _map.Save(path);
            _host.MarkAssetSaved(path, Id, () => _map.ToJson());
            _status.Text = "Saved " + Path.GetFileName(path);
            _host.RefreshProjectTree();
        }
    }

    private void LoadHex_Click(object sender, RoutedEventArgs e)
    {
        var name = System.Text.RegularExpressions.Regex.IsMatch(_nameBox.Text, "^[A-Za-z_][A-Za-z0-9_]{0,15}$") ? _nameBox.Text : _map.Name;
        if (_host.AssetsDirectory is not { } directory)
        {
            _status.Text = "Open or save a project first; assets are stored beside it.";
            return;
        }

        var path = _openStrategyMapPath ?? GameWorkspace.ResolveAssetPath(directory, name + HexMap.FileExtension);
        if (!File.Exists(path))
        {
            _status.Text = "No saved map with that name.";
            return;
        }

        Open(path);
    }

    private void ExportHex_Click(object sender, RoutedEventArgs e)
    {
        var exportPath = _openStrategyMapPath is { } mapPath &&
            Path.GetFileName(mapPath).Equals("watershed.cmhex", StringComparison.OrdinalIgnoreCase) &&
            File.Exists(Path.Combine(Path.GetDirectoryName(mapPath)!, "watershed_map.h"))
            ? Path.Combine(Path.GetDirectoryName(mapPath)!, "watershed_map.h")
            : HexPath(".map.h");
        if (exportPath is not { } path)
        {
            return;
        }

        try
        {
            File.WriteAllText(path, HexMapExporters.ToC(_map, _host.AssetPlatformId));
            _status.Text = "Exported " + Path.GetFileName(path);
            _host.RefreshProjectTree();
        }
        catch (ArgumentException error)
        {
            _status.Text = error.Message;
        }
    }

    private void CheckHex_Click(object sender, RoutedEventArgs e)
    {
        var problems = _map.Validate().Concat(HexPathfinder.CheckMap(_map)).ToList();
        _status.Text = problems.Count == 0 ? "Map is valid; every unit can reach an objective." : $"{problems.Count} problem(s): {problems[0]}";
    }
}
