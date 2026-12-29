using System.IO;
using System.Windows;
using System.Windows.Controls;
using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Platforms;
using static ClassicMacIde.App.PaneControls;

namespace ClassicMacIde.App;

/// <summary>
/// The Scene tab: graphic adventure rooms with hotspots (drag on the screen to draw one), the inventory, the exits between
/// rooms, a playthrough check that every room and item can be reached, and C table export.
/// </summary>
internal sealed class ScenePane : DocumentPane
{
    public override bool Shows(EditorLayout layout) => layout.Scene;

    private SceneDocument _document = SceneDocument.Sample();
    private readonly SceneCanvasControl _canvas;
    private readonly ComboBox _box;
    private readonly TextBox _name;
    private readonly TextBox _json;
    private readonly ListBox _playthrough;
    private readonly Dictionary<string, TextBox> _fields = [];
    private bool _updating;

    public ScenePane(IEditorHost host)
        : base(host, EditorIds.Scene, "Scenes", SceneDocument.FileExtension)
    {
        _canvas = new SceneCanvasControl();
        _box = new ComboBox { MinWidth = 120, Margin = new Thickness(4) };
        _name = new TextBox { Text = _document.Name, Width = 100, Margin = new Thickness(4) };
        _json = GameJsonBox();
        _playthrough = new ListBox { Height = 80, Margin = new Thickness(4) };

        var toolbar = new WrapPanel { Margin = new Thickness(4) };
        foreach (UIElement element in new UIElement[]
        {
            _name, _box,
            GameButton("New scene", (_, _) =>
            {
                var scene = new Scene { Name = NextName("room", _document.Scenes.Select(s => s.Name)) };
                _document.Scenes.Add(scene);
                Refresh(scene);
            }),
            GameButton("Delete scene", (_, _) =>
            {
                if (_canvas.Scene is { } scene && _document.Scenes.Count > 1)
                {
                    _document.Scenes.Remove(scene);
                    foreach (var spot in _document.Scenes.SelectMany(s => s.Hotspots).Where(h => h.Goto == scene.Name)) spot.Goto = string.Empty;
                    if (_document.Start == scene.Name) _document.Start = _document.Scenes[0].Name;
                    Refresh(null);
                }
            }),
            GameButton("Make start", (_, _) => { if (_canvas.Scene is { } scene) { _document.Start = scene.Name; Edited(); } }),
            GameButton("Delete hotspot", (_, _) =>
            {
                if (_canvas.Scene is { } scene && _canvas.Selected is { } spot)
                {
                    scene.Hotspots.Remove(spot);
                    _canvas.Selected = null;
                    ShowSelection();
                    Edited();
                }
            }),
            GameButton("Playthrough check", (_, _) => Playthrough()),
            GameButton("Save", (_, _) => Save()),
            GameButton("Load", (_, _) => LoadNamed()),
            GameButton("Export C", (_, _) => Export()),
            Status,
        })
        {
            toolbar.Children.Add(element);
        }

        _box.SelectionChanged += (_, _) =>
        {
            if (_updating) return;
            _canvas.Scene = _box.SelectedItem as Scene;
            _canvas.Selected = null;
            ShowSelection();
            _canvas.InvalidateVisual();
        };
        _canvas.Edited += (_, _) => { ShowSelection(); Edited(); };
        _canvas.SelectionChanged += (_, _) => ShowSelection();

        var form = new StackPanel { Margin = new Thickness(4) };
        form.Children.Add(new TextBlock { Text = "Selected hotspot (drag on the screen to draw a new one)", Margin = new Thickness(4) });
        foreach (var field in new[] { "Name", "Look", "Use", "Take", "Needs", "Goto" })
        {
            var box = new TextBox { Margin = new Thickness(4, 1, 4, 1), Width = 230 };
            box.LostFocus += (_, _) => ApplyFields();
            _fields[field] = box;
            var row = new StackPanel { Orientation = Orientation.Horizontal };
            row.Children.Add(new TextBlock { Text = field, Width = 46, VerticalAlignment = VerticalAlignment.Center });
            row.Children.Add(box);
            form.Children.Add(row);
        }

        form.Children.Add(new TextBlock { Text = "Take = item picked up, Needs = item that must be held, Goto = scene it leads to. Items are listed in the JSON.", TextWrapping = TextWrapping.Wrap, Margin = new Thickness(4), Width = 330 });

        var apply = GameButton("Apply JSON", (_, _) =>
        {
            try { Load(SceneDocument.FromJson(_json.Text)); Status.Text = "Applied."; }
            catch (InvalidDataException error) { Status.Text = error.Message; }
        });
        var jsonSide = GameSidePanel("Items, screen size and all scenes (JSON)", _json, apply);
        var side = new DockPanel { Width = 360 };
        DockPanel.SetDock(form, Dock.Top);
        side.Children.Add(form);
        DockPanel.SetDock(_playthrough, Dock.Bottom);
        side.Children.Add(_playthrough);
        side.Children.Add(jsonSide);
        DockPanel.SetDock(side, Dock.Right);

        var layout = new DockPanel();
        DockPanel.SetDock(toolbar, Dock.Top);
        layout.Children.Add(toolbar);
        layout.Children.Add(side);
        layout.Children.Add(new ScrollViewer
        {
            HorizontalScrollBarVisibility = ScrollBarVisibility.Auto,
            VerticalScrollBarVisibility = ScrollBarVisibility.Auto,
            Content = new Border { Margin = new Thickness(8), HorizontalAlignment = HorizontalAlignment.Left, VerticalAlignment = VerticalAlignment.Top, Child = _canvas },
        });

        Tab.Content = layout;
        Load(_document);
    }

    private static string NextName(string stem, IEnumerable<string> existing)
    {
        var used = existing.ToHashSet();
        for (var i = 1; ; i++)
        {
            if (!used.Contains(stem + i)) return stem + i;
        }
    }

    private void Load(SceneDocument document)
    {
        _document = document;
        _canvas.Document = document;
        Refresh(document.Scenes.FirstOrDefault(scene => scene.Name == document.Start) ?? document.Scenes.FirstOrDefault());
    }

    private void Refresh(Scene? selected)
    {
        _updating = true;
        _name.Text = _document.Name;
        _box.ItemsSource = null;
        _box.ItemsSource = _document.Scenes;
        _box.DisplayMemberPath = "Name";
        selected ??= _document.Scenes.FirstOrDefault();
        _box.SelectedItem = selected;
        _canvas.Scene = selected;
        _canvas.Selected = null;
        _updating = false;
        ShowSelection();
        _json.Text = _document.ToJson();
        _canvas.InvalidateMeasure();
        _canvas.InvalidateVisual();
    }

    private void ShowSelection()
    {
        var spot = _canvas.Selected;
        _updating = true;
        foreach (var (field, box) in _fields)
        {
            box.IsEnabled = spot is not null;
            box.Text = spot is null ? string.Empty : field switch
            {
                "Name" => spot.Name,
                "Look" => spot.Look,
                "Use" => spot.Use,
                "Take" => spot.Take,
                "Needs" => spot.Needs,
                _ => spot.Goto,
            };
        }

        _updating = false;
    }

    private void ApplyFields()
    {
        if (_updating || _canvas.Selected is not { } spot)
        {
            return;
        }

        spot.Name = _fields["Name"].Text;
        spot.Look = _fields["Look"].Text;
        spot.Use = _fields["Use"].Text;
        spot.Take = _fields["Take"].Text;
        spot.Needs = _fields["Needs"].Text;
        spot.Goto = _fields["Goto"].Text;
        Edited();
    }

    private void Edited()
    {
        _json.Text = _document.ToJson();
        var problems = _document.Validate();
        Status.Text = problems.Count == 0 ? "Valid." : problems[0] + (problems.Count > 1 ? $" (+{problems.Count - 1} more)" : string.Empty);
        _canvas.InvalidateVisual();
    }

    private void Playthrough()
    {
        _document.Name = GameAssetName(_name.Text, _document.Name);
        var problems = _document.Validate();
        if (problems.Count > 0)
        {
            _playthrough.ItemsSource = problems;
            Status.Text = "Fix the problems first.";
            return;
        }

        var report = _document.Playthrough();
        var lines = report.UnreachableScenes.Select(name => "Scene never reached: " + name)
            .Concat(report.UnobtainableItems.Select(name => "Item can never be obtained: " + name))
            .Concat(report.DeadHotspots.Select(name => "Hotspot can never be used: " + name)).ToList();
        if (lines.Count == 0) lines.Add("Every scene can be entered, every item obtained and every action used.");
        _playthrough.ItemsSource = lines;
        Status.Text = report.IsPlayable ? "Playable." : "Not fully playable.";
    }

    protected override string DocumentName() => _document.Name = GameAssetName(_name.Text, "adventure1");

    protected override string DocumentText() => _document.ToJson();

    protected override void Write(string path) => _document.Save(path);

    protected override void Read(string text, string path) => Load(SceneDocument.FromJson(text));

    private void Export()
    {
        if (NamedPath(".scene.h") is not { } path)
        {
            return;
        }

        try
        {
            if (_document.Name == "hcm_rooms" && Host.ProjectFolder is { } project)
            {
                var source = Path.Combine(project, Host.SourceFolder);
                if (File.Exists(Path.Combine(source, "hcm_engine.h"))) path = Path.Combine(source, "hcm_rooms.scene.h");
            }
            File.WriteAllText(path, _document.ToC(Host.AssetPlatformId));
            Status.Text = "Exported " + Path.GetFileName(path);
            Host.RefreshProjectTree();
        }
        catch (ArgumentException error)
        {
            Status.Text = error.Message;
        }
    }
}
