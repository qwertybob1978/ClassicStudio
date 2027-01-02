using System.IO;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Data;
using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Platforms;
using static ClassicMacIde.App.PaneControls;

namespace ClassicMacIde.App;

/// <summary>
/// The Track tab: a pseudo-3D racing circuit as road segments (length, curve, hill) with a live projected road view and
/// a plan of the whole lap; objects, checkpoints and rival cars live in the JSON panel. Exports C tables.
/// </summary>
internal sealed class TrackPane : DocumentPane
{
    public override bool Shows(EditorLayout layout) => layout.Track;

    private TrackDocument _document = TrackDocument.Sample();
    private readonly TrackCanvasControl _canvas;
    private readonly DataGrid _grid;
    private readonly TextBox _name;
    private readonly TextBox _json;
    private readonly Slider _position;
    private bool _updating;

    public TrackPane(IEditorHost host)
        : base(host, EditorIds.Track, "Track", TrackDocument.FileExtension)
    {
        _canvas = new TrackCanvasControl();
        _name = new TextBox { Text = _document.Name, Width = 100, Margin = new Thickness(4) };
        _json = GameJsonBox();
        _position = new Slider { Minimum = 0, Maximum = 400, Width = 420, Margin = new Thickness(4), VerticalAlignment = VerticalAlignment.Center };
        _grid = new DataGrid { AutoGenerateColumns = false, CanUserAddRows = false, Margin = new Thickness(4), MinWidth = 260 };
        foreach (var column in new[] { "Length", "Curve", "Hill" })
        {
            _grid.Columns.Add(new DataGridTextColumn { Header = column, Binding = new Binding(column) { Mode = BindingMode.TwoWay }, Width = 80 });
        }

        _grid.CellEditEnding += (_, _) => _grid.Dispatcher.BeginInvoke(new Action(Edited), System.Windows.Threading.DispatcherPriority.Background);

        void Append(int curve, int hill, string label) => Add(new TrackSegment { Length = 20, Curve = curve, Hill = hill }, label);

        var toolbar = new WrapPanel { Margin = new Thickness(4) };
        foreach (UIElement element in new UIElement[]
        {
            _name,
            GameButton("Straight", (_, _) => Append(0, 0, "straight")),
            GameButton("Left", (_, _) => Append(-50, 0, "left")),
            GameButton("Right", (_, _) => Append(50, 0, "right")),
            GameButton("Climb", (_, _) => Append(0, 50, "climb")),
            GameButton("Descend", (_, _) => Append(0, -50, "descend")),
            GameButton("Delete segment", (_, _) =>
            {
                if (_grid.SelectedItem is TrackSegment segment && _document.Segments.Count > 1)
                {
                    var index = _document.Segments.IndexOf(segment);
                    _document.Segments.Remove(segment);
                    _document.Checkpoints = _document.Checkpoints.Where(c => c != index).Select(c => c > index ? c - 1 : c).ToList();
                    Refresh();
                }
            }),
            GameButton("Validate", (_, _) => Edited()),
            GameButton("Save", (_, _) => Save()),
            GameButton("Load", (_, _) => LoadNamed()),
            GameButton("Export C", (_, _) => Export()),
            Status,
        })
        {
            toolbar.Children.Add(element);
        }

        _position.ValueChanged += (_, _) =>
        {
            if (_updating) return;
            _canvas.Position = (int)_position.Value;
            _canvas.InvalidateVisual();
        };

        var apply = GameButton("Apply JSON", (_, _) =>
        {
            try { Load(TrackDocument.FromJson(_json.Text)); Status.Text = "Applied."; }
            catch (InvalidDataException error) { Status.Text = error.Message; }
        });
        var side = GameSidePanel("Objects, checkpoints, cars, laps and road width (JSON)", _json, apply);
        DockPanel.SetDock(side, Dock.Right);

        var position = new StackPanel { Orientation = Orientation.Horizontal, Margin = new Thickness(4) };
        position.Children.Add(new TextBlock { Text = "Position on the lap", Margin = new Thickness(4), VerticalAlignment = VerticalAlignment.Center });
        position.Children.Add(_position);

        var layout = new DockPanel();
        DockPanel.SetDock(toolbar, Dock.Top);
        layout.Children.Add(toolbar);
        layout.Children.Add(side);
        DockPanel.SetDock(position, Dock.Bottom);
        layout.Children.Add(position);
        DockPanel.SetDock(_grid, Dock.Left);
        layout.Children.Add(_grid);
        layout.Children.Add(new ScrollViewer
        {
            HorizontalScrollBarVisibility = ScrollBarVisibility.Auto,
            VerticalScrollBarVisibility = ScrollBarVisibility.Auto,
            Content = new Border { Margin = new Thickness(8), HorizontalAlignment = HorizontalAlignment.Left, VerticalAlignment = VerticalAlignment.Top, Child = _canvas },
        });

        Tab.Content = layout;
        Load(_document);
    }

    private void Add(TrackSegment segment, string label)
    {
        _document.Segments.Add(segment);
        Refresh();
        Status.Text = "Added a " + label + " segment.";
    }

    private void Load(TrackDocument document)
    {
        _document = document;
        _canvas.Track = document;
        Refresh();
    }

    private void Refresh()
    {
        _updating = true;
        _name.Text = _document.Name;
        _grid.ItemsSource = null;
        _grid.ItemsSource = _document.Segments;
        _position.Maximum = Math.Max(_document.TotalSlices - 1, 1);
        _updating = false;
        Edited();
    }

    private void Edited()
    {
        if (_updating)
        {
            return;
        }

        _json.Text = _document.ToJson();
        _position.Maximum = Math.Max(_document.TotalSlices - 1, 1);
        var problems = _document.Validate();
        Status.Text = problems.Count == 0
            ? $"Valid: {_document.Segments.Count} segments, {_document.TotalSlices} slices."
            : problems[0] + (problems.Count > 1 ? $" (+{problems.Count - 1} more)" : string.Empty);
        _canvas.Position = (int)_position.Value;
        _canvas.InvalidateVisual();
    }

    protected override string DocumentName() => _document.Name = GameAssetName(_name.Text, "track1");

    protected override string DocumentText() => _document.ToJson();

    protected override void Write(string path) => _document.Save(path);

    protected override void Read(string text, string path) => Load(TrackDocument.FromJson(text));

    private void Export()
    {
        if (NamedPath(".track.h") is not { } path)
        {
            return;
        }

        try
        {
            File.WriteAllText(path, _document.ToC(Host.PlatformId));
            Status.Text = "Exported " + Path.GetFileName(path);
            if (Host.ProjectFolder is { } project &&
                Path.Combine(project, Host.SourceFolder) is var source &&
                File.Exists(Path.Combine(source, "race_engine.h")))
            {
                // A racing game reads its road from src/race_track.h (generic names, limits checked).
                File.WriteAllText(Path.Combine(source, RaceTrackExporter.HeaderName), RaceTrackExporter.ToHeader(_document, Host.PlatformId));
                Status.Text += " and " + RaceTrackExporter.HeaderName;
            }

            Host.RefreshProjectTree();
        }
        catch (ArgumentException error)
        {
            Status.Text = error.Message;
        }
    }
}
