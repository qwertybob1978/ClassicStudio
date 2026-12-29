using System.IO;
using System.Windows;
using System.Windows.Controls;
using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Platforms;
using static ClassicMacIde.App.PaneControls;

namespace ClassicMacIde.App;

/// <summary>
/// The Charset tab (Commodore 64/128, Apple II, Amiga): an 8x8 character set sheet with a pixel editor, flip, roll,
/// invert and copy tools, and C table and raw binary export in the platform's own bit order.
/// </summary>
internal sealed class CharsetPane : IEditorPane
{
    private readonly IEditorHost _host;

    public string Id => EditorIds.Charset;

    public IReadOnlyList<string> Extensions { get; } = [CharsetDocument.FileExtension];

    public TabItem Tab { get; }

    public bool Shows(EditorLayout layout) => layout.Charset;

    private CharsetDocument _document = CharsetDocument.Sample("c64");
    private readonly CharsetCanvasControl _canvas;
    private readonly TextBox _name;
    private readonly ComboBox _mode;
    private readonly TextBlock _status;
    private byte[]? _clipboard;
    private bool _updating;

    public CharsetPane(IEditorHost host)
    {
        _host = host;
        _canvas = new CharsetCanvasControl { Document = _document };
        _name = new TextBox { Text = _document.Name, Width = 100, Margin = new Thickness(4) };
        _mode = new ComboBox { ItemsSource = Enum.GetValues<CharsetMode>(), SelectedItem = CharsetMode.Hires, Margin = new Thickness(4), MinWidth = 100 };
        _status = GameStatus();

        void Change(Action<CharsetDocument, int> action, string label)
        {
            action(_document, _canvas.Glyph);
            _canvas.InvalidateVisual();
            _status.Text = $"{label} character {_document.First + _canvas.Glyph}.";
        }

        var ink = new ComboBox { ItemsSource = new[] { 1, 2, 3 }, SelectedIndex = 0, Width = 44, Margin = new Thickness(4) };
        ink.SelectionChanged += (_, _) => _canvas.Ink = (int)ink.SelectedItem;
        var toolbar = new WrapPanel { Margin = new Thickness(4) };
        foreach (UIElement element in new UIElement[]
        {
            _name, _mode, new TextBlock { Text = "Ink", VerticalAlignment = VerticalAlignment.Center }, ink,
            GameButton("Clear", (_, _) => Change((c, g) => c.Clear(g), "Cleared")),
            GameButton("Invert", (_, _) => Change((c, g) => c.Invert(g), "Inverted")),
            GameButton("Flip H", (_, _) => Change((c, g) => c.FlipHorizontal(g), "Flipped")),
            GameButton("Flip V", (_, _) => Change((c, g) => c.FlipVertical(g), "Flipped")),
            GameButton("Left", (_, _) => Change((c, g) => c.Roll(g, -1, 0), "Rolled")),
            GameButton("Right", (_, _) => Change((c, g) => c.Roll(g, 1, 0), "Rolled")),
            GameButton("Up", (_, _) => Change((c, g) => c.Roll(g, 0, -1), "Rolled")),
            GameButton("Down", (_, _) => Change((c, g) => c.Roll(g, 0, 1), "Rolled")),
            GameButton("Copy", (_, _) => { _clipboard = _document.GetGlyph(_canvas.Glyph); _status.Text = "Copied."; }),
            GameButton("Paste", (_, _) => { if (_clipboard is { } glyph) Change((c, g) => c.SetGlyph(g, glyph), "Pasted into"); }),
            GameButton("Sample set", (_, _) => Load(CharsetDocument.Sample(_host.AssetPlatformId))),
            GameButton("Save", (_, _) => Save()),
            GameButton("Load", (_, _) => LoadNamed()),
            GameButton("Export C", (_, _) => Export()),
            _status,
        })
        {
            toolbar.Children.Add(element);
        }

        _mode.SelectionChanged += (_, _) =>
        {
            if (_updating || _mode.SelectedItem is not CharsetMode mode) return;
            if (mode == CharsetMode.Multicolor && !CharsetPlatforms.SupportsMulticolor(_document.Platform))
            {
                _status.Text = "Multicolour characters exist only on the Commodore platforms.";
                _updating = true;
                _mode.SelectedItem = CharsetMode.Hires;
                _updating = false;
                return;
            }

            _document.Mode = mode;
            _canvas.InvalidateMeasure();
            _canvas.InvalidateVisual();
        };
        _canvas.SelectionChanged += (_, _) => _status.Text = $"Character {_document.First + _canvas.Glyph}";

        var layout = new DockPanel();
        DockPanel.SetDock(toolbar, Dock.Top);
        layout.Children.Add(toolbar);
        layout.Children.Add(new ScrollViewer
        {
            HorizontalScrollBarVisibility = ScrollBarVisibility.Auto,
            VerticalScrollBarVisibility = ScrollBarVisibility.Auto,
            Content = new Border { Margin = new Thickness(8), HorizontalAlignment = HorizontalAlignment.Left, VerticalAlignment = VerticalAlignment.Top, Child = _canvas },
        });

        Tab = new TabItem { Header = "Charset", Content = layout };
    }

    private void Load(CharsetDocument document)
    {
        _document = document;
        _updating = true;
        _name.Text = document.Name;
        _mode.SelectedItem = document.Mode;
        _updating = false;
        _canvas.Document = document;
    }

    /// <summary>The character set being edited; the Config preview draws its text with it.</summary>
    public CharsetDocument Document => _document;

    /// <summary>Follows the project's platform: the charset's range, cell width and bit order are the platform's.</summary>
    public void LayoutApplied(EditorLayout layout)
    {
        if (!CharsetPlatforms.Supports(_host.AssetPlatformId) || _document.Platform == _host.AssetPlatformId)
        {
            return;
        }

        Load(CharsetDocument.Sample(_host.AssetPlatformId));
    }

    private string? NamedPath(string extension)
    {
        _document.Name = GameAssetName(_name.Text, "font1");
        return _host.AssetPath(_document.Name + extension, _status);
    }

    private void Save()
    {
        if (NamedPath(CharsetDocument.FileExtension) is { } path)
        {
            _document.Save(path);
            _status.Text = "Saved " + Path.GetFileName(path);
            _host.RefreshProjectTree();
        }
    }

    private void LoadNamed()
    {
        if (NamedPath(CharsetDocument.FileExtension) is { } path)
        {
            Open(path);
        }
    }

    public void Open(string path)
    {
        var document = CharsetDocument.FromJson(_host.ReadAsset(path, Id));
        if (!CharsetPlatforms.Supports(document.Platform))
        {
            throw new InvalidDataException($"The charset is for '{document.Platform}', which has no charset editor.");
        }

        Load(document);
        _host.TrackAsset(path, Id, () => _document.ToJson());
        _host.Show(Id);
        _status.Text = "Loaded " + Path.GetFileName(path);
    }

    private void Export()
    {
        if (NamedPath(".charset.h") is not { } path)
        {
            return;
        }

        try
        {
            _document.Platform = CharsetPlatforms.Supports(_host.AssetPlatformId) ? _host.AssetPlatformId : _document.Platform;
            File.WriteAllText(path, _document.ToC());
            File.WriteAllBytes(Path.ChangeExtension(path, ".chr").Replace(".charset.chr", ".chr"), _document.ToBinary());
            _status.Text = "Exported " + Path.GetFileName(path) + " and the raw .chr file.";
            _host.RefreshProjectTree();
        }
        catch (Exception error) when (error is ArgumentException or InvalidOperationException)
        {
            _status.Text = error.Message;
        }
    }
}
