using System.IO;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using System.Windows.Threading;
using ClassicMacIde.Core.Testing;

namespace ClassicMacIde.App;

/// <summary>
/// The Review pane: where a project has no form designer, the Designer's place shows a read-only preview of what the
/// coded program looks like (<see cref="CodeReview"/>), refreshed on request or when the sources are saved.
/// </summary>
public partial class MainWindow
{
    private UIElement? _designerSurface;
    private DockPanel? _reviewPanel;
    private readonly TextBox _reviewKeys = new() { Width = 140, Margin = new Thickness(4, 0, 8, 0), VerticalContentAlignment = VerticalAlignment.Center };
    private readonly CheckBox _reviewAuto = new() { Content = "Update on save", IsChecked = true, VerticalAlignment = VerticalAlignment.Center, Margin = new Thickness(8, 0, 8, 0) };
    private readonly TextBlock _reviewNotes = new() { TextWrapping = TextWrapping.Wrap, Margin = new Thickness(8, 4, 8, 4) };
    private readonly ContentControl _reviewContent = new();
    private readonly DispatcherTimer _reviewTimer = new() { Interval = TimeSpan.FromMilliseconds(800) };
    private FileSystemWatcher? _reviewWatcher;
    private string? _reviewFolder;
    private bool _reviewOn, _reviewRunning, _reviewStale;
    // A project's code is run on this computer only after its owner asked for it with Refresh.
    private bool _reviewMayRun;

    /// <summary>Puts the review panel beside the designer surface; called before the dock takes the tab's content.</summary>
    private void InitializeReview()
    {
        _designerSurface = (UIElement)DesignerTab.Content;
        DesignerTab.Content = null;
        var refresh = new Button { Content = "Refresh", Padding = new Thickness(10, 2, 10, 2), Margin = new Thickness(8, 0, 8, 0) };
        refresh.Click += (_, _) => { _reviewMayRun = true; RefreshReview(); };
        _reviewContent.Tag = "art";     // the program's own colours, not the theme's
        var bar = new StackPanel { Orientation = Orientation.Horizontal, Margin = new Thickness(0, 4, 0, 4) };
        bar.Children.Add(new TextBlock { Text = "Review", FontWeight = FontWeights.Bold, VerticalAlignment = VerticalAlignment.Center, Margin = new Thickness(8, 0, 4, 0) });
        bar.Children.Add(refresh);
        bar.Children.Add(new TextBlock { Text = "Keys to play", VerticalAlignment = VerticalAlignment.Center });
        _reviewKeys.ToolTip = "Keys given to the program before the picture is taken; a full stop waits one frame.";
        _reviewKeys.KeyDown += (_, e) => { if (e.Key == System.Windows.Input.Key.Enter) { _reviewMayRun = true; RefreshReview(); } };
        bar.Children.Add(_reviewKeys);
        bar.Children.Add(_reviewAuto);
        _reviewPanel = new DockPanel { Visibility = Visibility.Collapsed };
        DockPanel.SetDock(bar, Dock.Top);
        DockPanel.SetDock(_reviewNotes, Dock.Bottom);
        _reviewPanel.Children.Add(bar);
        _reviewPanel.Children.Add(_reviewNotes);
        _reviewPanel.Children.Add(new ScrollViewer
        {
            Content = _reviewContent,
            HorizontalScrollBarVisibility = ScrollBarVisibility.Auto,
            VerticalScrollBarVisibility = ScrollBarVisibility.Auto,
        });
        var both = new Grid();
        both.Children.Add(_designerSurface);
        both.Children.Add(_reviewPanel);
        both.IsVisibleChanged += (_, _) => { if (both.IsVisible && _reviewOn && _reviewStale) RefreshReview(); };
        DesignerTab.Content = both;
        _reviewTimer.Tick += (_, _) =>
        {
            _reviewTimer.Stop();
            if (_reviewPanel.IsVisible) RefreshReview(); else _reviewStale = true;
        };
    }

    /// <summary>Switches the Designer's place between the designer and the review of the open project.</summary>
    private void ApplyReview(bool review)
    {
        _reviewOn = review;
        if (_reviewPanel is null || _designerSurface is null) return;
        _reviewPanel.Visibility = review ? Visibility.Visible : Visibility.Collapsed;
        _designerSurface.Visibility = review ? Visibility.Collapsed : Visibility.Visible;
        WorkspaceTabs.SetTitle(Core.Platforms.EditorIds.Designer, review ? "Review" : "Designer");

        var folder = review && ProjectFolder is { } project ? Path.Combine(project, ProjectSourceFolder) : null;
        if (string.Equals(folder, _reviewFolder, StringComparison.OrdinalIgnoreCase)) return;
        _reviewFolder = folder;
        _reviewMayRun = false;
        _reviewWatcher?.Dispose();
        _reviewWatcher = null;
        _reviewContent.Content = null;
        _reviewNotes.Text = "";
        _reviewStale = folder is not null;
        if (folder is null || !Directory.Exists(folder)) return;
        _reviewWatcher = new FileSystemWatcher(folder) { NotifyFilter = NotifyFilters.LastWrite | NotifyFilters.FileName };
        _reviewWatcher.Changed += ReviewSourceChanged;
        _reviewWatcher.Created += ReviewSourceChanged;
        _reviewWatcher.Renamed += (_, e) => ReviewSourceChanged(this, e);
        _reviewWatcher.EnableRaisingEvents = true;
        if (_reviewPanel.IsVisible) RefreshReview();
    }

    private void ReviewSourceChanged(object sender, FileSystemEventArgs e) => Dispatcher.BeginInvoke(() =>
    {
        if (_reviewAuto.IsChecked != true || !_reviewOn) return;
        _reviewTimer.Stop();
        _reviewTimer.Start();
    });

    private async void RefreshReview()
    {
        if (_reviewFolder is not { } folder) return;
        if (_reviewRunning)
        {
            _reviewTimer.Stop();
            _reviewTimer.Start();
            return;
        }

        _reviewRunning = true;
        _reviewStale = false;
        _reviewNotes.Text = "Making the preview from the saved sources...";
        var keys = _reviewKeys.Text;
        var run = _reviewMayRun;
        var work = Path.Combine(Path.GetTempPath(), "classicstudio-review", Math.Abs(folder.ToUpperInvariant().GetHashCode()).ToString());
        try
        {
            var result = await Task.Run(() => CodeReview.Render(folder, work, keys, run));
            if (folder == _reviewFolder) ShowReview(result);
        }
        catch (Exception error) when (error is IOException or UnauthorizedAccessException or InvalidOperationException or ArgumentException or System.ComponentModel.Win32Exception)
        {
            _reviewNotes.Text = "The preview could not be made: " + error.Message;
        }
        finally
        {
            _reviewRunning = false;
        }
    }

    private void ShowReview(ReviewResult result)
    {
        var how = result.Method switch
        {
            ReviewMethod.Frame => "A frame of the program. ",
            ReviewMethod.Output => "The program's text output. ",
            _ => "A sketch read from the source; nothing was run. ",
        };
        _reviewNotes.Text = how + string.Join(" ", result.Notes);
        if (result.PicturePath is { } picture)
        {
            var bitmap = new BitmapImage();
            using (var stream = File.OpenRead(picture))
            {
                bitmap.BeginInit();
                bitmap.CacheOption = BitmapCacheOption.OnLoad;
                bitmap.StreamSource = stream;
                bitmap.EndInit();
            }

            var image = new Image { Source = bitmap, Stretch = Stretch.None, Margin = new Thickness(12) };
            RenderOptions.SetBitmapScalingMode(image, BitmapScalingMode.NearestNeighbor);
            _reviewContent.Content = image;
        }
        else if (result.Method == ReviewMethod.Output)
        {
            _reviewContent.Content = new TextBox
            {
                Text = result.Output,
                IsReadOnly = true,
                FontFamily = new FontFamily("Consolas"),
                Margin = new Thickness(12),
                Background = Brushes.Black,
                Foreground = Brushes.Gainsboro,
                TextWrapping = TextWrapping.NoWrap,
            };
        }
        else
        {
            var list = new StackPanel { Margin = new Thickness(12), MinWidth = 320, HorizontalAlignment = HorizontalAlignment.Left };
            foreach (var item in result.Items)
            {
                FrameworkElement element = item.Kind switch
                {
                    "window" => new Border
                    {
                        Background = Brushes.Navy,
                        Padding = new Thickness(8, 2, 40, 2),
                        Margin = new Thickness(0, 10, 0, 2),
                        Child = new TextBlock { Text = item.Text, Foreground = Brushes.White, FontWeight = FontWeights.Bold },
                    },
                    "button" => new Button { Content = item.Text, HorizontalAlignment = HorizontalAlignment.Left, IsHitTestVisible = false, Margin = new Thickness(item.X, 2, 0, 2), Padding = new Thickness(8, 1, 8, 1) },
                    _ => new TextBlock { Text = item.Text, Margin = new Thickness(Math.Min(item.X, 400), 1, 0, 1), FontFamily = new FontFamily("Consolas") },
                };
                list.Children.Add(element);
            }

            _reviewContent.Content = list;
        }
    }
}
