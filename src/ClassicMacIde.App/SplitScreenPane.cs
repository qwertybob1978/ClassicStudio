using System.IO;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;
using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Platforms;
using static ClassicMacIde.App.PaneControls;

namespace ClassicMacIde.App;

/// <summary>
/// The Split screen tab: set the line where the screen is cut, the mode and colours of both parts, paint the picture and
/// type the text, as the C64 or C128 shows it.
/// </summary>
internal sealed class SplitScreenPane : DocumentPane
{
    public override bool Shows(EditorLayout layout) => layout.Split;

    private enum SplitTool { Pen, Fill, Text }

    private SplitScreenDocument _document = new();
    private readonly SplitScreenCanvas _canvas;
    private readonly TextBox _name;
    private readonly TextBlock _problems;
    private readonly ComboBox _tool;
    private readonly Slider _rowSlider;
    private readonly ComboBox _topMode, _bottomMode, _topBorder, _bottomBorder, _topBackground, _bottomBackground;
    private int _color = 1;
    private readonly List<Border> _swatches = [];
    private readonly Stack<string> _undo = new(), _redo = new();
    private bool _updating;

    public SplitScreenPane(IEditorHost host)
        : base(host, EditorIds.Split, "Split screen", SplitScreenDocument.FileExtension)
    {
        _canvas = new SplitScreenCanvas();
        _name = new TextBox { Text = "screen", Width = 110, Margin = new Thickness(4) };
        _problems = new TextBlock { TextWrapping = TextWrapping.Wrap, Margin = new Thickness(4), Width = 220 };
        _tool = new ComboBox { ItemsSource = Enum.GetValues<SplitTool>(), SelectedIndex = 0, Width = 70, Margin = new Thickness(4) };
        _tool.SelectionChanged += (_, _) =>
        {
            _canvas.ShowCursor = (SplitTool)_tool.SelectedItem == SplitTool.Text;
            _canvas.InvalidateVisual();
        };
        var grid = new CheckBox { Content = "Cells", VerticalAlignment = VerticalAlignment.Center, Margin = new Thickness(4) };
        grid.Click += (_, _) => { _canvas.ShowGrid = grid.IsChecked == true; _canvas.InvalidateVisual(); };

        var toolbar = new WrapPanel { Margin = new Thickness(4) };
        foreach (UIElement element in new UIElement[]
        {
            _name,
            GameButton("New", (_, _) => SplitChange(() => _document = new SplitScreenDocument())),
            GameButton("Load", (_, _) => LoadFile()),
            GameButton("Save", (_, _) => Save()),
            GameButton("Export C", (_, _) => SplitExport()),
            GameButton("Undo", (_, _) => SplitHistory(_undo, _redo)),
            GameButton("Redo", (_, _) => SplitHistory(_redo, _undo)),
            PaneLabel("Tool"), _tool, grid,
            GameButton("Zoom -", (_, _) => _canvas.SetZoom(_canvas.Zoom - 1)),
            GameButton("Zoom +", (_, _) => _canvas.SetZoom(_canvas.Zoom + 1)),
            Status,
        })
        {
            toolbar.Children.Add(element);
        }

        var side = new StackPanel { Margin = new Thickness(4), Width = 240 };
        void Row(string label, UIElement element)
        {
            var row = new DockPanel { Margin = new Thickness(0, 2, 0, 2) };
            var text = PaneLabel(label);
            text.Width = 90;
            row.Children.Add(text);
            row.Children.Add(element);
            side.Children.Add(row);
        }

        _rowSlider = new Slider { Minimum = 1, Maximum = 24, IsSnapToTickEnabled = true, TickFrequency = 1, Width = 140, Value = _document.SplitRow };
        _rowSlider.ValueChanged += (_, _) =>
        {
            if (_updating || (int)_rowSlider.Value == _document.SplitRow) return;
            if (!_rowSlider.IsMouseCaptureWithin) SplitRemember();
            _document.SplitRow = (int)_rowSlider.Value;
            SplitRefresh();
        };
        _rowSlider.PreviewMouseLeftButtonDown += (_, _) => SplitRemember();
        Row("Split row", _rowSlider);

        ComboBox Choice(string label, System.Collections.IEnumerable items, Action<int> write)
        {
            var box = new ComboBox { ItemsSource = items, Width = 120 };
            box.SelectionChanged += (_, _) =>
            {
                if (_updating || box.SelectedIndex < 0) return;
                SplitChange(() => write(box.SelectedIndex));
            };
            Row(label, box);
            return box;
        }

        var colors = Enumerable.Range(0, 16).Select(c => $"{c} {SplitColorNames[c]}").ToArray();
        _topMode = Choice("Top mode", Enum.GetNames<SplitMode>(), i => _document.Top.Mode = (SplitMode)i);
        _topBorder = Choice("Top border", colors, i => _document.Top.Border = i);
        _topBackground = Choice("Top paper", colors, i => _document.Top.Background = i);
        _bottomMode = Choice("Bottom mode", Enum.GetNames<SplitMode>(), i => _document.Bottom.Mode = (SplitMode)i);
        _bottomBorder = Choice("Bottom border", colors, i => _document.Bottom.Border = i);
        _bottomBackground = Choice("Bottom paper", colors, i => _document.Bottom.Background = i);

        side.Children.Add(PaneLabel("Ink (right click picks from the picture)"));
        var swatches = new WrapPanel { Width = 224, HorizontalAlignment = HorizontalAlignment.Left };
        for (var i = 0; i < 16; i++)
        {
            var color = i;
            var swatch = new Border
            {
                Width = 24,
                Height = 24,
                Margin = new Thickness(2),
                BorderThickness = new Thickness(2),
                Background = new SolidColorBrush(SplitScreenCanvas.Vic(i)),
                ToolTip = colors[i],
            };
            swatch.MouseLeftButtonDown += (_, _) => SelectSplitColor(color);
            _swatches.Add(swatch);
            swatches.Children.Add(swatch);
        }

        side.Children.Add(swatches);
        side.Children.Add(_problems);
        side.Children.Add(new TextBlock
        {
            Margin = new Thickness(4),
            TextWrapping = TextWrapping.Wrap,
            Text = "Drag the dashed line to move the split. A hi-res cell holds two colours; a multicolour cell the paper and three more.",
        });

        _canvas.PixelInput += SplitInput;
        _canvas.PixelHover += (x, y) =>
            Status.Text = $"pixel {x},{y}  cell {x / 8},{y / 8}  {_document.PartAt(y / 8).Mode}";
        _canvas.SplitDragStarted += SplitRemember;
        _canvas.SplitDragged += row =>
        {
            if (row == _document.SplitRow) return;
            _document.SplitRow = row;
            SplitRefresh();
        };
        _canvas.CharacterTyped += character =>
        {
            if ((SplitTool)_tool.SelectedItem != SplitTool.Text) return;
            var (column, row) = _canvas.TextCursor;
            if (_document.PartAt(row).Mode != SplitMode.Text) return;
            SplitRemember();
            _document.Type(column, row, character, _color);
            MoveSplitCursor(1, 0);
            SplitRefresh();
        };
        _canvas.CursorKey += SplitKey;

        var layout = new DockPanel();
        DockPanel.SetDock(toolbar, Dock.Top);
        layout.Children.Add(toolbar);
        var scroll = new ScrollViewer { Content = side, VerticalScrollBarVisibility = ScrollBarVisibility.Auto };
        DockPanel.SetDock(scroll, Dock.Left);
        layout.Children.Add(scroll);
        layout.Children.Add(new ScrollViewer
        {
            HorizontalScrollBarVisibility = ScrollBarVisibility.Auto,
            VerticalScrollBarVisibility = ScrollBarVisibility.Auto,
            Content = new Border { Margin = new Thickness(8), HorizontalAlignment = HorizontalAlignment.Left, VerticalAlignment = VerticalAlignment.Top, Child = _canvas },
        });
        layout.PreviewKeyDown += (_, e) =>
        {
            if ((Keyboard.Modifiers & ModifierKeys.Control) == 0 || e.Key is not (Key.Z or Key.Y)) return;
            if (e.Key == Key.Z) SplitHistory(_undo, _redo); else SplitHistory(_redo, _undo);
            e.Handled = true;
        };

        Tab.Content = layout;
        Tab.Visibility = Visibility.Collapsed;
        SelectSplitColor(_color);
        SplitRefresh();
    }

    private static readonly string[] SplitColorNames =
    [
        "black", "white", "red", "cyan", "purple", "green", "blue", "yellow",
        "orange", "brown", "light red", "dark grey", "grey", "light green", "light blue", "light grey",
    ];

    private void SelectSplitColor(int color)
    {
        _color = color;
        for (var i = 0; i < _swatches.Count; i++)
        {
            _swatches[i].BorderBrush = i == color ? Brushes.OrangeRed : Brushes.Gray;
        }
    }

    private void SplitInput(int x, int y, bool first, bool eyedropper)
    {
        var part = _document.PartAt(y / 8);
        var tool = (SplitTool)_tool.SelectedItem;
        if (tool == SplitTool.Text)
        {
            _canvas.TextCursor = (x / 8, y / 8);
            if (eyedropper) SelectSplitColor(_document.TextColor(x / 8, y / 8));
            _canvas.InvalidateVisual();
            return;
        }

        if (eyedropper)
        {
            SelectSplitColor(part.Mode == SplitMode.Text ? _document.TextColor(x / 8, y / 8) : _document.Pixel(x, y));
            return;
        }

        if (part.Mode == SplitMode.Text)
        {
            Status.Text = "This part is text: choose the Text tool.";
            return;
        }

        if (first) SplitRemember();
        if (tool == SplitTool.Fill)
        {
            if (first) SplitFill(x, y);
        }
        else
        {
            _document.Paint(x, y, _color);
        }

        _canvas.Refresh();
        Host.RefreshDirty();
    }

    /// <summary>Flood fill inside the part of the clicked pixel.</summary>
    private void SplitFill(int x, int y)
    {
        var part = _document.PartAt(y / 8);
        var width = part.Mode == SplitMode.Multicolor ? 2 : 1;
        x -= x % width;
        var from = _document.Pixel(x, y);
        if (from == _color) return;
        var seen = new bool[SplitScreenDocument.Width, SplitScreenDocument.Height];
        var area = new List<(int X, int Y)>();
        var open = new Stack<(int X, int Y)>();
        open.Push((x, y));
        while (open.Count > 0)
        {
            var (px, py) = open.Pop();
            if (px < 0 || py < 0 || px >= SplitScreenDocument.Width || py >= SplitScreenDocument.Height || seen[px, py] ||
                _document.PartAt(py / 8) != part || _document.Pixel(px, py) != from) continue;
            seen[px, py] = true;
            area.Add((px, py));
            open.Push((px + width, py));
            open.Push((px - width, py));
            open.Push((px, py + 1));
            open.Push((px, py - 1));
        }

        foreach (var (px, py) in area) _document.Paint(px, py, _color);
    }

    private void MoveSplitCursor(int dx, int dy)
    {
        var (column, row) = _canvas.TextCursor;
        var at = Math.Clamp(row * SplitScreenDocument.Columns + column + dx + dy * SplitScreenDocument.Columns,
            0, SplitScreenDocument.Columns * SplitScreenDocument.Rows - 1);
        _canvas.TextCursor = (at % SplitScreenDocument.Columns, at / SplitScreenDocument.Columns);
        _canvas.InvalidateVisual();
    }

    private void SplitKey(Key key)
    {
        if ((SplitTool)_tool.SelectedItem != SplitTool.Text) return;
        switch (key)
        {
            case Key.Left: MoveSplitCursor(-1, 0); break;
            case Key.Right: MoveSplitCursor(1, 0); break;
            case Key.Up: MoveSplitCursor(0, -1); break;
            case Key.Down: MoveSplitCursor(0, 1); break;
            case Key.Return: MoveSplitCursor(-_canvas.TextCursor.Column, 1); break;
            default:
                if (key == Key.Back) MoveSplitCursor(-1, 0);
                var (column, row) = _canvas.TextCursor;
                if (_document.PartAt(row).Mode != SplitMode.Text) return;
                SplitRemember();
                _document.Type(column, row, ' ', _color);
                if (key == Key.Space) MoveSplitCursor(1, 0);
                SplitRefresh();
                break;
        }
    }

    private void SplitRemember()
    {
        var state = _document.ToJson();
        if (_undo.TryPeek(out var last) && last == state) return;
        _undo.Push(state);
        _redo.Clear();
    }

    private void SplitChange(Action change)
    {
        SplitRemember();
        change();
        SplitRefresh();
    }

    private void SplitHistory(Stack<string> from, Stack<string> to)
    {
        if (from.Count == 0) return;
        to.Push(_document.ToJson());
        _document = SplitScreenDocument.FromJson(from.Pop());
        SplitRefresh();
    }

    private void SplitRefresh()
    {
        if (_canvas is null) return;
        _updating = true;
        _rowSlider.Value = _document.SplitRow;
        _topMode.SelectedIndex = (int)_document.Top.Mode;
        _bottomMode.SelectedIndex = (int)_document.Bottom.Mode;
        _topBorder.SelectedIndex = _document.Top.Border;
        _bottomBorder.SelectedIndex = _document.Bottom.Border;
        _topBackground.SelectedIndex = _document.Top.Background;
        _bottomBackground.SelectedIndex = _document.Bottom.Background;
        _updating = false;
        _canvas.Show(_document);
        _problems.Text = string.Join("\n", _document.Validate());
        Host.RefreshDirty();
    }

    private void SplitExport()
    {
        if (Host.AssetPath(Core.Platforms.Source.SplitScreenProject.HeaderName, Status) is not { } fallback) return;
        try
        {
            // A split screen program takes the header in its sources; other projects get it beside the asset.
            var source = Host.ProjectFolder is { } folder ? Path.Combine(folder, Host.SourceFolder) : null;
            var path = source is not null && File.Exists(Path.Combine(source, Core.Platforms.Source.SplitScreenProject.InterruptFile))
                ? Path.Combine(source, Core.Platforms.Source.SplitScreenProject.HeaderName)
                : fallback;
            File.WriteAllText(path, _document.ToHeader());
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
        var name = GameAssetName(_name.Text, "screen");
        _name.Text = name;
        return name;
    }

    protected override string DocumentText() => _document.ToJson();

    protected override void Write(string path)
    {
        File.WriteAllText(path, _document.ToJson());
        Host.TrackAsset(path, Id, DocumentText);
    }

    private void LoadFile()
    {
        if (NamedPath(SplitScreenDocument.FileExtension) is not { } path) return;
        try { Open(path); }
        catch (Exception error) when (AssetFileError(error)) { Status.Text = error.Message; }
    }

    protected override void Read(string text, string path)
    {
        _document = SplitScreenDocument.FromJson(text);
        _name.Text = Path.GetFileNameWithoutExtension(path);
        _undo.Clear();
        _redo.Clear();
    }

    protected override void Tracked() => SplitRefresh();

    protected override void BringForward()
    {
        if (!Host.ReadingWorkspace) Host.ShowWindow(Id);
    }
}
