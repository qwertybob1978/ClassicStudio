using System.IO;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Platforms;
using ClassicMacIde.Core.Platforms.Source;
using static ClassicMacIde.App.PaneControls;

namespace ClassicMacIde.App;

/// <summary>
/// The Manual tab: the pages a dual screen program shows on its second screen, edited as text with a preview laid out
/// exactly as the 40 or 80 column screen shows them.
/// </summary>
internal sealed class ManualPane : DocumentPane
{
    public override bool Shows(EditorLayout layout) => layout.Manual;

    private ManualDocument _document = ManualDocument.Parse("Manual\n\nWrite the instructions here.");
    private readonly ListBox _pages;
    private readonly TextBox _name, _footer, _text, _preview;
    private readonly ComboBox _columns;
    private readonly TextBlock _problems, _previewTitle;
    private int _previewPage;
    private readonly CheckBox _bitmap;
    private readonly Image _image;
    private bool _updating;

    public ManualPane(IEditorHost host)
        : base(host, EditorIds.Manual, "Manual", ManualDocument.FileExtension)
    {
        var mono = new FontFamily("Consolas");
        _name = new TextBox { Text = "manual", Width = 110, Margin = new Thickness(4) };
        _columns = new ComboBox { ItemsSource = new[] { 40, 80 }, SelectedItem = 40, Width = 60, Margin = new Thickness(4) };
        _columns.SelectionChanged += (_, _) => ManualPreview();

        _bitmap = new CheckBox { Content = "Bitmap pages (C128DCR)", Margin = new Thickness(4), VerticalAlignment = VerticalAlignment.Center };
        _bitmap.Click += (_, _) => ManualPreview();
        _image = new Image
        {
            Width = 640,
            Height = 400,
            Stretch = Stretch.Fill,
            Margin = new Thickness(4),
            HorizontalAlignment = HorizontalAlignment.Left,
            Visibility = Visibility.Collapsed,
        };
        RenderOptions.SetBitmapScalingMode(_image, BitmapScalingMode.NearestNeighbor);

        var toolbar = new WrapPanel { Margin = new Thickness(4) };
        foreach (UIElement element in new UIElement[]
        {
            _name,
            GameButton("Load", (_, _) => LoadFile()),
            GameButton("Save", (_, _) => Save()),
            GameButton("Add page", (_, _) => ManualEdit(at => { _document.Pages.Insert(at + 1, "New page\n\n"); return at + 1; })),
            GameButton("Delete page", (_, _) => ManualEdit(at => { if (_document.Pages.Count > 1) _document.Pages.RemoveAt(at); return at; })),
            GameButton("Move up", (_, _) => ManualEdit(at => ManualMove(at, at - 1))),
            GameButton("Move down", (_, _) => ManualEdit(at => ManualMove(at, at + 1))),
            PaneLabel("Columns"), _columns,
            _bitmap,
            Status,
        })
        {
            toolbar.Children.Add(element);
        }

        _pages = new ListBox { Width = 180, Margin = new Thickness(4) };
        _pages.SelectionChanged += (_, _) => ManualShowPage();
        _footer = new TextBox { Margin = new Thickness(4) };
        _footer.TextChanged += (_, _) =>
        {
            if (_updating) return;
            _document.Footer = _footer.Text;
            ManualPreview();
            Host.RefreshDirty();
        };
        _text = new TextBox
        {
            AcceptsReturn = true,
            FontFamily = mono,
            Width = 420,
            Margin = new Thickness(4),
            TextWrapping = TextWrapping.Wrap,
            VerticalScrollBarVisibility = ScrollBarVisibility.Auto,
        };
        _text.TextChanged += (_, _) =>
        {
            var at = _pages.SelectedIndex;
            if (_updating || at < 0 || at >= _document.Pages.Count) return;
            _document.Pages[at] = _text.Text.Replace("\r\n", "\n");
            _updating = true;
            _pages.Items[at] = ManualPageTitle(at);
            _pages.SelectedIndex = at;
            _updating = false;
            ManualPreview();
            Host.RefreshDirty();
        };
        _preview = new TextBox
        {
            IsReadOnly = true,
            FontFamily = mono,
            FontSize = 12,
            Background = Brushes.Black,
            Foreground = Brushes.LightGray,
            Tag = "art",
            Margin = new Thickness(4),
            Padding = new Thickness(6),
            HorizontalAlignment = HorizontalAlignment.Left,
            VerticalAlignment = VerticalAlignment.Top,
        };
        _previewTitle = new TextBlock { Margin = new Thickness(4) };
        _problems = new TextBlock { TextWrapping = TextWrapping.Wrap, Margin = new Thickness(4) };

        var previewButtons = new WrapPanel();
        previewButtons.Children.Add(GameButton("Previous screen", (_, _) => { _previewPage--; ManualPreview(); }));
        previewButtons.Children.Add(GameButton("Next screen", (_, _) => { _previewPage++; ManualPreview(); }));
        var preview = new StackPanel { Margin = new Thickness(4) };
        preview.Children.Add(_previewTitle);
        preview.Children.Add(previewButtons);
        preview.Children.Add(_preview);
        preview.Children.Add(_image);
        preview.Children.Add(_problems);

        var editor = new DockPanel();
        var footer = new DockPanel();
        footer.Children.Add(PaneLabel("Footer"));
        footer.Children.Add(_footer);
        DockPanel.SetDock(footer, Dock.Bottom);
        editor.Children.Add(footer);
        editor.Children.Add(_text);

        var layout = new DockPanel();
        DockPanel.SetDock(toolbar, Dock.Top);
        layout.Children.Add(toolbar);
        DockPanel.SetDock(_pages, Dock.Left);
        layout.Children.Add(_pages);
        DockPanel.SetDock(editor, Dock.Left);
        layout.Children.Add(editor);
        layout.Children.Add(new ScrollViewer
        {
            HorizontalScrollBarVisibility = ScrollBarVisibility.Auto,
            VerticalScrollBarVisibility = ScrollBarVisibility.Auto,
            Content = preview,
        });

        Tab.Content = layout;
        Tab.Visibility = Visibility.Collapsed;
        ManualRefresh(0);
    }

    private string ManualPageTitle(int index)
    {
        var heading = _document.Pages[index].Split('\n')[0].Trim();
        return $"{index + 1}. {(heading.Length == 0 ? "(no heading)" : heading)}";
    }

    private int ManualMove(int from, int to)
    {
        if (to < 0 || to >= _document.Pages.Count) return from;
        (_document.Pages[from], _document.Pages[to]) = (_document.Pages[to], _document.Pages[from]);
        return to;
    }

    private void ManualEdit(Func<int, int> change)
    {
        var at = Math.Max(0, _pages.SelectedIndex);
        if (_document.Pages.Count == 0) _document.Pages.Add("New page\n\n");
        ManualRefresh(change(at));
        Host.RefreshDirty();
    }

    private void ManualRefresh(int select)
    {
        if (_pages is null) return;
        _updating = true;
        _pages.Items.Clear();
        for (var i = 0; i < _document.Pages.Count; i++) _pages.Items.Add(ManualPageTitle(i));
        _footer.Text = _document.Footer;
        _updating = false;
        _pages.SelectedIndex = Math.Clamp(select, 0, Math.Max(0, _document.Pages.Count - 1));
        ManualShowPage();
    }

    private void ManualShowPage()
    {
        var at = _pages.SelectedIndex;
        if (_updating || at < 0 || at >= _document.Pages.Count) return;
        _updating = true;
        _text.Text = _document.Pages[at];
        _updating = false;

        // Show the first screen page of the selected manual page.
        var before = new ManualDocument { Footer = _document.Footer };
        before.Pages.AddRange(_document.Pages.Take(at));
        _previewPage = before.Pages.Count == 0 ? 0 : before.Layout((int)_columns.SelectedItem).Count;
        ManualPreview();
    }

    private void ManualPreview()
    {
        if (_preview is null) return;
        var bitmap = _bitmap.IsChecked == true;
        _preview.Visibility = bitmap ? Visibility.Collapsed : Visibility.Visible;
        _image.Visibility = bitmap ? Visibility.Visible : Visibility.Collapsed;
        if (bitmap)
        {
            ManualBitmapPreview();
            return;
        }

        var columns = (int)_columns.SelectedItem;
        var pages = _document.Layout(columns);
        _previewPage = Math.Clamp(_previewPage, 0, Math.Max(0, pages.Count - 1));
        _preview.Text = pages.Count == 0 ? "" : string.Join("\n", pages[_previewPage].Lines.Select(line => line.PadRight(columns)));
        _previewTitle.Text = pages.Count == 0 ? "No pages." : $"Screen {_previewPage + 1} of {pages.Count} at {columns} columns";
        _problems.Text = string.Join("\n", _document.Validate(columns));
    }

    /// <summary>The page as the C128DCR's VDC draws it, with the pictures of the project's manual art.</summary>
    private void ManualBitmapPreview()
    {
        SpriteDataset? art = null;
        try
        {
            if (Host.ProjectFolder is { } folder && GameWorkspace.FindData(folder, Host.SourceFolder, ManualBitmap.PictureFileName) is { } path)
            {
                art = SpriteDataset.FromJson(File.ReadAllText(path));
            }
        }
        catch (Exception error) when (AssetFileError(error))
        {
            Status.Text = error.Message;
        }

        var pages = ManualBitmap.Render(_document, art);
        _previewPage = Math.Clamp(_previewPage, 0, Math.Max(0, pages.Count - 1));
        _previewTitle.Text = pages.Count == 0 ? "No pages." : $"Bitmap page {_previewPage + 1} of {pages.Count}, 640 x 200";
        _problems.Text = string.Join("\n", ManualBitmap.Validate(_document, art));
        if (pages.Count == 0)
        {
            _image.Source = null;
            return;
        }

        var pixels = new byte[ManualBitmap.Width * ManualBitmap.Height * 4];
        for (var y = 0; y < ManualBitmap.Height; y++)
            for (var x = 0; x < ManualBitmap.Width; x++)
            {
                var (r, g, b) = ManualBitmap.Palette[pages[_previewPage].Color(x, y)];
                var at = ((y * ManualBitmap.Width) + x) * 4;
                (pixels[at], pixels[at + 1], pixels[at + 2], pixels[at + 3]) = (b, g, r, 255);
            }

        _image.Source = BitmapSource.Create(ManualBitmap.Width, ManualBitmap.Height, 96, 96, PixelFormats.Bgra32, null, pixels, ManualBitmap.Width * 4);
    }

    protected override string DocumentName()
    {
        var name = GameAssetName(_name.Text, "manual");
        _name.Text = name;
        return name;
    }

    protected override string DocumentText() => _document.ToText();

    protected override void Write(string path)
    {
        File.WriteAllText(path, _document.ToText());
        Host.TrackAsset(path, Id, DocumentText);
    }

    private void LoadFile()
    {
        if (NamedPath(ManualDocument.FileExtension) is not { } path) return;
        try { Open(path); }
        catch (Exception error) when (AssetFileError(error)) { Status.Text = error.Message; }
    }

    protected override void Read(string text, string path)
    {
        _document = ManualDocument.Parse(text);
        _name.Text = Path.GetFileNameWithoutExtension(path);
        // The preview starts at the width of the project's second screen.
        if (Host.ProjectFolder is { } folder &&
            Path.Combine(folder, Host.SourceFolder, DualScreenEditions.ConfigName) is var config && File.Exists(config))
        {
            _columns.SelectedItem = DualScreenEditions.ManualColumnsOfConfig(File.ReadAllText(config));
        }
    }

    protected override void Tracked() => ManualRefresh(0);

    protected override void BringForward()
    {
        if (!Host.ReadingWorkspace) Host.ShowWindow(Id);
    }
}
