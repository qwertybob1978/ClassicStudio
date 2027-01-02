using System.IO;
using System.Windows;
using System.Windows.Controls;
using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Platforms;
using ClassicMacIde.Core.Sound;
using static ClassicMacIde.App.PaneControls;

namespace ClassicMacIde.App;

/// <summary>
/// The Charset tab (Commodore 64/128, Apple II, Amiga): an 8x8 character set sheet with a pixel editor, flip, roll,
/// invert and copy tools, and C table and raw binary export in the platform's own bit order.
/// </summary>
internal sealed class CharsetPane : DocumentPane
{
    public override bool Shows(EditorLayout layout) => layout.Charset;

    private CharsetDocument _document = CharsetDocument.Sample("c64");
    private readonly CharsetCanvasControl _canvas;
    private readonly TextBox _name;
    private readonly ComboBox _mode;
    private byte[]? _clipboard;
    private bool _updating;

    public CharsetPane(IEditorHost host)
        : base(host, EditorIds.Charset, "Charset", CharsetDocument.FileExtension)
    {
        _canvas = new CharsetCanvasControl { Document = _document };
        _name = new TextBox { Text = _document.Name, Width = 100, Margin = new Thickness(4) };
        _mode = new ComboBox { ItemsSource = Enum.GetValues<CharsetMode>(), SelectedItem = CharsetMode.Hires, Margin = new Thickness(4), MinWidth = 100 };

        void Change(Action<CharsetDocument, int> action, string label)
        {
            action(_document, _canvas.Glyph);
            _canvas.InvalidateVisual();
            Status.Text = $"{label} character {_document.First + _canvas.Glyph}.";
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
            GameButton("Copy", (_, _) => { _clipboard = _document.GetGlyph(_canvas.Glyph); Status.Text = "Copied."; }),
            GameButton("Paste", (_, _) => { if (_clipboard is { } glyph) Change((c, g) => c.SetGlyph(g, glyph), "Pasted into"); }),
            GameButton("Sample set", (_, _) => Load(CharsetDocument.Sample(Host.AssetPlatformId))),
            GameButton("Save", (_, _) => Save()),
            GameButton("Load", (_, _) => LoadNamed()),
            GameButton("Export C", (_, _) => Export()),
            Status,
        })
        {
            toolbar.Children.Add(element);
        }

        _mode.SelectionChanged += (_, _) =>
        {
            if (_updating || _mode.SelectedItem is not CharsetMode mode) return;
            if (mode == CharsetMode.Multicolor && !CharsetPlatforms.SupportsMulticolor(_document.Platform))
            {
                Status.Text = "Multicolour characters exist only on the Commodore platforms.";
                _updating = true;
                _mode.SelectedItem = CharsetMode.Hires;
                _updating = false;
                return;
            }

            _document.Mode = mode;
            _canvas.InvalidateMeasure();
            _canvas.InvalidateVisual();
        };
        _canvas.SelectionChanged += (_, _) => Status.Text = $"Character {_document.First + _canvas.Glyph}";

        var layout = new DockPanel();
        DockPanel.SetDock(toolbar, Dock.Top);
        layout.Children.Add(toolbar);
        layout.Children.Add(new ScrollViewer
        {
            HorizontalScrollBarVisibility = ScrollBarVisibility.Auto,
            VerticalScrollBarVisibility = ScrollBarVisibility.Auto,
            Content = new Border { Margin = new Thickness(8), HorizontalAlignment = HorizontalAlignment.Left, VerticalAlignment = VerticalAlignment.Top, Child = _canvas },
        });

        Tab.Content = layout;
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
    public override void LayoutApplied(EditorLayout layout)
    {
        if (!CharsetPlatforms.Supports(Host.AssetPlatformId) || _document.Platform == Host.AssetPlatformId)
        {
            return;
        }

        Load(CharsetDocument.Sample(Host.AssetPlatformId));
    }

    protected override string DocumentName() => _document.Name = GameAssetName(_name.Text, "font1");

    protected override string DocumentText() => _document.ToJson();

    protected override void Write(string path) => _document.Save(path);

    protected override void Read(string text, string path)
    {
        var document = CharsetDocument.FromJson(text);
        if (!CharsetPlatforms.Supports(document.Platform))
        {
            throw new InvalidDataException($"The charset is for '{document.Platform}', which has no charset editor.");
        }

        Load(document);
    }

    protected override string FileDescription(string path)
    {
        var name = base.FileDescription(path);
        if (Host.ProjectFolder is { } project && DosTrackerProject.Supports(Host.PlatformId) &&
            DosTrackerProject.IsFontAsset(project, path) && DosTrackerProject.IsSoundProject(Path.Combine(project, Host.SourceFolder)))
        {
            return name + ". This is the tracker's graphics font. Save Project and Build use it.";
        }

        return name;
    }

    private void Export()
    {
        if (NamedPath(".charset.h") is not { } path)
        {
            return;
        }

        try
        {
            _document.Platform = CharsetPlatforms.Supports(Host.AssetPlatformId) ? Host.AssetPlatformId : _document.Platform;
            File.WriteAllText(path, _document.ToC());
            File.WriteAllBytes(Path.ChangeExtension(path, ".chr").Replace(".charset.chr", ".chr"), _document.ToBinary());
            Status.Text = "Exported " + Path.GetFileName(path) + " and the raw .chr file.";
            Host.RefreshProjectTree();
        }
        catch (Exception error) when (error is ArgumentException or InvalidOperationException)
        {
            Status.Text = error.Message;
        }
    }
}
