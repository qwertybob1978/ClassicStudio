using System.Globalization;
using System.IO;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Controls.Primitives;
using System.Windows.Threading;
using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Platforms;

namespace ClassicMacIde.App;

/// <summary>
/// The Entities tab: entity types, paths, spawn waves, boss phases and patrols for a level, with a canvas to draw
/// paths, a timeline to scrub or play the deterministic simulation, and C table export.
/// </summary>
internal sealed class EntitiesPane : IEditorPane
{
    private readonly IEditorHost _host;

    public string Id => EditorIds.Entities;

    public IReadOnlyList<string> Extensions { get; } = [EntityDocument.FileExtension];

    public TabItem Tab { get; }

    public bool Shows(EditorLayout layout) => layout.Entities;

    /// <summary>The level's entities; the Level editor places them on its map.</summary>
    public EntityDocument Document => _document;

    /// <summary>A hidden editor does not keep its simulation playing.</summary>
    public void LayoutApplied(EditorLayout layout)
    {
        if (!EntityEditorVisibility.IsVisible(_host.AssetPlatformId) || !layout.Entities)
        {
            _play.IsChecked = false;
        }
    }

    private EntityDocument _document = EntityDocument.SampleShmup();
    private EntitySimulator? _sim;
    private readonly EntityCanvasControl _canvas;
    private readonly ComboBox _pathBox;
    private readonly TextBox _jsonBox;
    private readonly TextBox _nameBox;
    private readonly TextBlock _status;
    private readonly Slider _timeline;
    private readonly ToggleButton _play;
    private readonly DispatcherTimer _timer;
    private bool _updating;
    private readonly ComboBox _patrolBox = new() { MinWidth = 100, Margin = new Thickness(4), DisplayMemberPath = nameof(PatrolRoute.Name) };
    private readonly ComboBox _patrolPathBox = new() { MinWidth = 120, Margin = new Thickness(4), DisplayMemberPath = nameof(EntityPath.Name) };
    private readonly CheckBox _chase = new() { Content = "Chase the player", VerticalAlignment = VerticalAlignment.Center, Margin = new Thickness(4, 0, 4, 0) };
    private readonly CheckBox _autoRoute = new() { Content = "Autoroute around walls", VerticalAlignment = VerticalAlignment.Center, Margin = new Thickness(4, 0, 4, 0) };
    private readonly TextBox _sight = new() { Width = 56, Margin = new Thickness(4) };

    public EntitiesPane(IEditorHost host)
    {
        _host = host;
        _canvas = new EntityCanvasControl();
        _pathBox = new ComboBox { MinWidth = 140, Margin = new Thickness(4) };
        _nameBox = new TextBox { Text = "level1", Width = 100, Margin = new Thickness(4) };
        _status = new TextBlock { Margin = new Thickness(8, 0, 8, 0), VerticalAlignment = VerticalAlignment.Center };
        _status.SetResourceReference(TextBlock.ForegroundProperty, "Theme.MutedText");
        _jsonBox = new TextBox { AcceptsReturn = true, AcceptsTab = true, FontFamily = new System.Windows.Media.FontFamily("Consolas"), VerticalScrollBarVisibility = ScrollBarVisibility.Auto, HorizontalScrollBarVisibility = ScrollBarVisibility.Auto, Width = 380 };
        _timeline = new Slider { Minimum = 0, Maximum = 1500, Width = 480, Margin = new Thickness(4), VerticalAlignment = VerticalAlignment.Center };
        _play = new ToggleButton { Content = "Play", Margin = new Thickness(2), Padding = new Thickness(8, 2, 8, 2) };
        _timer = new DispatcherTimer { Interval = TimeSpan.FromMilliseconds(33) };

        var presetPaths = new ComboBox { ItemsSource = EntityPresets.PathNames, SelectedIndex = 0, MinWidth = 110, Margin = new Thickness(4) };
        var presetWaves = new ComboBox { ItemsSource = EntityPresets.WaveNames, SelectedIndex = 0, MinWidth = 110, Margin = new Thickness(4) };
        var kind = new ComboBox { ItemsSource = Enum.GetValues<PathKind>(), SelectedIndex = 0, Margin = new Thickness(4) };
        var closed = new CheckBox { Content = "Closed", VerticalAlignment = VerticalAlignment.Center, Margin = new Thickness(4, 0, 4, 0) };
        var addPoints = new CheckBox { Content = "Click adds points", VerticalAlignment = VerticalAlignment.Center, Margin = new Thickness(4, 0, 4, 0) };

        Button Make(string text, RoutedEventHandler handler)
        {
            var button = new Button { Content = text, Margin = new Thickness(2), Padding = new Thickness(8, 2, 8, 2) };
            button.Click += handler;
            return button;
        }

        var toolbar = new WrapPanel { Margin = new Thickness(4) };
        foreach (UIElement element in new UIElement[]
        {
            _nameBox,
            Make("Shmup sample", (_, _) => LoadEntityDocument(EntityDocument.SampleShmup())),
            Make("Stealth sample", (_, _) => LoadEntityDocument(EntityDocument.SampleStealth())),
            Make("Level size from tiles", (_, _) => EntityLevelFromTiles()),
            _pathBox, kind, closed, addPoints,
            Make("New path", (_, _) => { var path = new EntityPath { Name = NextEntityName("path", _document.Paths.Select(p => p.Name)) }; _document.Paths.Add(path); RefreshEntityEditor(path); }),
            Make("Delete path", (_, _) => { if (_canvas.SelectedPath is { } p) { _document.Paths.Remove(p); RefreshEntityEditor(null); } }),
            presetPaths,
            Make("Add preset path", (_, _) => { if (EntityPresets.Path((string)presetPaths.SelectedItem) is { } p) { p.Name = NextEntityName(p.Name, _document.Paths.Select(x => x.Name)); _document.Paths.Add(p); RefreshEntityEditor(p); } }),
            presetWaves,
            Make("Add preset wave", (_, _) =>
            {
                var type = _document.Types.FirstOrDefault()?.Name;
                if (type is null) { _status.Text = "Add an entity type first."; return; }
                var wave = EntityPresets.Wave((string)presetWaves.SelectedItem, type, (int)_timeline.Value)!;
                wave.Name = NextEntityName(wave.Name, _document.Waves.Select(w => w.Name));
                _document.Waves.Add(wave);
                RefreshEntityEditor(_canvas.SelectedPath);
            }),
            Make("Validate", (_, _) => { var errors = _document.Validate(); _status.Text = errors.Count == 0 ? "Valid." : errors[0] + (errors.Count > 1 ? $" (+{errors.Count - 1} more)" : string.Empty); }),
            Make("Save", SaveEntities_Click),
            Make("Load", LoadEntities_Click),
            Make("Export C", ExportEntities_Click),
            _status,
        })
        {
            toolbar.Children.Add(element);
        }

        _pathBox.SelectionChanged += (_, _) => { if (!_updating) { _canvas.SelectedPath = _pathBox.SelectedItem as EntityPath; SyncPathControls(); _canvas.InvalidateVisual(); } };
        void SyncPathControls()
        {
            _updating = true;
            kind.SelectedItem = _canvas.SelectedPath?.Kind ?? PathKind.Polyline;
            closed.IsChecked = _canvas.SelectedPath?.Closed ?? false;
            _updating = false;
        }

        kind.SelectionChanged += (_, _) => { if (!_updating && _canvas.SelectedPath is { } p) { p.Kind = (PathKind)kind.SelectedItem; PathEdited(); } };
        closed.Click += (_, _) => { if (_canvas.SelectedPath is { } p) { p.Closed = closed.IsChecked == true; PathEdited(); } };
        addPoints.Click += (_, _) => _canvas.AddPointMode = addPoints.IsChecked == true;
        _canvas.DocumentEdited += (_, _) => PathEdited();
        _timeline.ValueChanged += (_, _) => { if (!_updating) { ScrubEntities((int)_timeline.Value); } };
        _play.Checked += (_, _) => _timer.Start();
        _play.Unchecked += (_, _) => _timer.Stop();
        _timer.Tick += (_, _) =>
        {
            _sim ??= new EntitySimulator(_document);
            _sim.Step();
            _updating = true;
            _timeline.Value = _sim.Tick;
            _updating = false;
            _canvas.Simulation = _sim;
            _canvas.InvalidateVisual();
            _status.Text = $"Tick {_sim.Tick}, {_sim.Entities.Count} entities, {_sim.AlertCount} alerts";
        };

        var applyJson = Make("Apply JSON", (_, _) =>
        {
            try { LoadEntityDocument(EntityDocument.FromJson(_jsonBox.Text)); _status.Text = "Applied."; }
            catch (InvalidDataException error) { _status.Text = error.Message; }
        });
        var side = new DockPanel { Margin = new Thickness(4) };
        var sideTitle = new TextBlock { Text = "Types, waves, boss phases, patrols (JSON)", Margin = new Thickness(4) };
        DockPanel.SetDock(sideTitle, Dock.Top);
        side.Children.Add(sideTitle);
        DockPanel.SetDock(applyJson, Dock.Bottom);
        side.Children.Add(applyJson);
        side.Children.Add(_jsonBox);

        var timeline = new StackPanel { Orientation = Orientation.Horizontal, Margin = new Thickness(4) };
        timeline.Children.Add(new TextBlock { Text = "Timeline", Margin = new Thickness(4), VerticalAlignment = VerticalAlignment.Center });
        timeline.Children.Add(_timeline);
        timeline.Children.Add(_play);

        var patrols = new WrapPanel { Margin = new Thickness(4, 0, 4, 0) };
        foreach (UIElement element in new UIElement[]
        {
            Label("Patrol"), _patrolBox,
            Make("New patrol", (_, _) => NewPatrol()),
            Make("Delete patrol", (_, _) => { if (_patrolBox.SelectedItem is PatrolRoute p) { _document.Patrols.Remove(p); RefreshEntityEditor(_canvas.SelectedPath); ScrubEntities((int)_timeline.Value); } }),
            Label("Path"), _patrolPathBox, _chase, Label("Sight range (0 = anywhere)"), _sight, _autoRoute,
        })
        {
            patrols.Children.Add(element);
        }

        _chase.ToolTip = "The entity leaves its path to pursue the player while the player is within the sight range.";
        _autoRoute.ToolTip = "Find the way around walls between two path points instead of walking straight.";
        _patrolBox.SelectionChanged += (_, _) => { if (!_updating) { SyncPatrolControls(); } };
        _patrolPathBox.SelectionChanged += (_, _) => EditPatrol(p => { if (_patrolPathBox.SelectedItem is EntityPath path) { p.Path = path.Name; } });
        _chase.Click += (_, _) => EditPatrol(p => p.Chase = _chase.IsChecked == true);
        _autoRoute.Click += (_, _) => EditPatrol(p => p.AutoRoute = _autoRoute.IsChecked == true);
        _sight.LostKeyboardFocus += (_, _) => EditSight();
        _sight.KeyDown += (_, e) => { if (e.Key == System.Windows.Input.Key.Enter) { EditSight(); } };

        var layout = new DockPanel();
        DockPanel.SetDock(toolbar, Dock.Top);
        layout.Children.Add(toolbar);
        DockPanel.SetDock(patrols, Dock.Top);
        layout.Children.Add(patrols);
        DockPanel.SetDock(timeline, Dock.Bottom);
        layout.Children.Add(timeline);
        DockPanel.SetDock(side, Dock.Right);
        layout.Children.Add(side);
        layout.Children.Add(new ScrollViewer
        {
            HorizontalScrollBarVisibility = ScrollBarVisibility.Auto,
            VerticalScrollBarVisibility = ScrollBarVisibility.Auto,
            Content = new Border { Margin = new Thickness(8), HorizontalAlignment = HorizontalAlignment.Left, VerticalAlignment = VerticalAlignment.Top, Child = _canvas },
        });

        Tab = new TabItem { Header = "Entities", Content = layout };
        LoadEntityDocument(_document);
    }

    private static TextBlock Label(string text) => new() { Text = text, Margin = new Thickness(4), VerticalAlignment = VerticalAlignment.Center };

    private void NewPatrol()
    {
        if (_document.Types.FirstOrDefault() is not { } type || (_canvas.SelectedPath ?? _document.Paths.FirstOrDefault()) is not { } path)
        {
            _status.Text = "Add an entity type and a path first.";
            return;
        }

        var patrol = new PatrolRoute { Name = NextEntityName("patrol", _document.Patrols.Select(p => p.Name)), Type = type.Name, Path = path.Name };
        _document.Patrols.Add(patrol);
        RefreshEntityEditor(_canvas.SelectedPath);
        _patrolBox.SelectedItem = patrol;
        ScrubEntities((int)_timeline.Value);
    }

    private void SyncPatrolControls()
    {
        var wasUpdating = _updating;
        _updating = true;
        var patrol = _patrolBox.SelectedItem as PatrolRoute;
        _patrolPathBox.IsEnabled = _chase.IsEnabled = _autoRoute.IsEnabled = _sight.IsEnabled = patrol is not null;
        _patrolPathBox.SelectedItem = patrol is null ? null : _document.FindPath(patrol.Path);
        _chase.IsChecked = patrol?.Chase ?? false;
        _autoRoute.IsChecked = patrol?.AutoRoute ?? false;
        _sight.Text = patrol?.VisionRange.ToString(CultureInfo.InvariantCulture) ?? string.Empty;
        _updating = wasUpdating;
    }

    private void EditPatrol(Action<PatrolRoute> edit)
    {
        if (!_updating && _patrolBox.SelectedItem is PatrolRoute patrol)
        {
            edit(patrol);
            PathEdited();
        }
    }

    private void EditSight()
    {
        if (_updating || _patrolBox.SelectedItem is not PatrolRoute patrol)
        {
            return;
        }

        if (double.TryParse(_sight.Text, NumberStyles.Float, CultureInfo.InvariantCulture, out var range) && range >= 0 && double.IsFinite(range))
        {
            if (range != patrol.VisionRange)
            {
                EditPatrol(p => p.VisionRange = range);
            }
        }
        else
        {
            _status.Text = "The sight range is a number of pixels, 0 or more.";
            SyncPatrolControls();
        }
    }

    private static string NextEntityName(string stem, IEnumerable<string> existing)
    {
        var used = existing.ToHashSet();
        var name = stem;
        for (var i = 2; used.Contains(name); i++)
        {
            name = stem + i;
        }

        return name;
    }

    private void LoadEntityDocument(EntityDocument document)
    {
        _document = document;
        _canvas.Document = document;
        _nameBox.Text = document.Name;
        RefreshEntityEditor(document.Paths.FirstOrDefault());
        ScrubEntities(0);
    }

    private void RefreshEntityEditor(EntityPath? selected)
    {
        _updating = true;
        _pathBox.ItemsSource = null;
        _pathBox.ItemsSource = _document.Paths;
        _pathBox.DisplayMemberPath = "Name";
        _pathBox.SelectedItem = selected;
        _canvas.SelectedPath = selected;
        var patrol = Math.Max(0, _patrolBox.SelectedIndex);
        _patrolBox.ItemsSource = null;
        _patrolBox.ItemsSource = _document.Patrols;
        _patrolBox.SelectedIndex = Math.Min(patrol, _document.Patrols.Count - 1);
        _patrolPathBox.ItemsSource = null;
        _patrolPathBox.ItemsSource = _document.Paths;
        SyncPatrolControls();
        _jsonBox.Text = _document.ToJson();
        _updating = false;
        _canvas.InvalidateMeasure();
        _canvas.InvalidateVisual();
    }

    private void PathEdited()
    {
        _jsonBox.Text = _document.ToJson();
        ScrubEntities((int)_timeline.Value);
    }

    private void ScrubEntities(int tick)
    {
        _sim = new EntitySimulator(_document);
        _sim.Run(tick);
        _canvas.Simulation = _sim;
        _canvas.InvalidateVisual();
    }

    private void EntityLevelFromTiles()
    {
        if (_host.AssetsDirectory is not { } directory || !Directory.Exists(directory))
        {
            _status.Text = "No assets folder yet.";
            return;
        }

        foreach (var file in Directory.EnumerateFiles(directory, "*.tiles.json", SearchOption.AllDirectories))
        {
            if (EntityDocument.LevelSizeFromTilesJson(File.ReadAllText(file)) is { } size)
            {
                _document.LevelWidth = size.Width;
                _document.LevelHeight = size.Height;
                RefreshEntityEditor(_canvas.SelectedPath);
                _status.Text = $"Level {size.Width}x{size.Height} from {Path.GetFileName(file)}.";
                return;
            }
        }

        _status.Text = "No saved tile map found.";
    }

    private bool TryGetEntityPath(string extension, out string path)
    {
        path = string.Empty;
        if (_host.AssetsDirectory is not { } directory)
        {
            _status.Text = "Open or save a project first; assets are stored beside it.";
            return false;
        }

        var name = System.Text.RegularExpressions.Regex.IsMatch(_nameBox.Text, "^[A-Za-z_][A-Za-z0-9_]*$") ? _nameBox.Text : "level1";
        Directory.CreateDirectory(directory);
        path = GameWorkspace.ResolveAssetPath(directory, name + extension);
        return true;
    }

    private void SaveEntities_Click(object sender, RoutedEventArgs e)
    {
        if (TryGetEntityPath(EntityDocument.FileExtension, out var path))
        {
            _document.Name = Path.GetFileNameWithoutExtension(path);
            _document.Save(path);
            _host.MarkAssetSaved(path, Id, () => _document.ToJson());
            _status.Text = "Saved " + Path.GetFileName(path);
            _host.RefreshProjectTree();
        }
    }

    private void LoadEntities_Click(object sender, RoutedEventArgs e)
    {
        if (!TryGetEntityPath(EntityDocument.FileExtension, out var path))
        {
            return;
        }

        Open(path);
    }

    public void Open(string path)
    {
        try
        {
            LoadEntityDocument(EntityDocument.FromJson(_host.ReadAsset(path, Id)));
            _host.TrackAsset(path, Id, () => _document.ToJson());
            _nameBox.Text = Path.GetFileNameWithoutExtension(path);
            _host.Show(Id);
            _status.Text = "Loaded " + Path.GetFileName(path);
        }
        catch (Exception error) when (error is InvalidDataException or IOException)
        {
            if (_host.ReadingWorkspace) throw;
            _status.Text = "Could not load: " + error.Message;
        }
    }

    private void ExportEntities_Click(object sender, RoutedEventArgs e)
    {
        if (!TryGetEntityPath(".entities.h", out var path))
        {
            return;
        }

        try
        {
            File.WriteAllText(path, EntityExporters.ToC(_document, _host.AssetPlatformId, Path.GetFileNameWithoutExtension(path).Replace(".entities", string.Empty)));
            _status.Text = "Exported " + Path.GetFileName(path);
            _host.RefreshProjectTree();
        }
        catch (ArgumentException error)
        {
            _status.Text = error.Message;
        }
    }
}
