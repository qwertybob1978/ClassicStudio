using ClassicMacIde.Core.Platforms;
using System.IO;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Threading;
using ClassicMacIde.Core.Assets;

namespace ClassicMacIde.App;

/// <summary>
/// The Animation tab: character states, frame sequences with hit/hurt boxes, transitions and move list,
/// stored as <c>.cmanim</c> beside the sprite dataset it references. Exports C tables per platform.
/// </summary>
internal sealed class AnimationPane : IEditorPane
{
    private readonly IEditorHost _host;

    public string Id => EditorIds.Animation;

    public IReadOnlyList<string> Extensions { get; } = [AnimationSet.FileExtension];

    public TabItem Tab { get; }

    public bool Shows(EditorLayout layout) => layout.Animation;

    /// <summary>The export tick rate follows the platform; a hidden editor does not keep playing.</summary>
    public void LayoutApplied(EditorLayout layout)
    {
        _hz.SelectedItem = AnimationEditorAvailability.DefaultHz(_host.AssetPlatformId);
        if (!AnimationEditorAvailability.IsAvailable(_host.AssetPlatformId) || !layout.Animation)
        {
            _timer.Stop();
        }
    }

    private AnimationSet _set = AnimationSamples.Fighter();
    private SpriteDataset _sprites = AnimationSamples.FighterSprites();
    private string? _spritePath;
    private readonly AnimationCanvasControl _canvas;
    private readonly ListBox _states;
    private readonly ListBox _frames;
    private readonly DataGrid _transitions;
    private readonly TextBox _issues;
    private readonly TextBlock _status;
    private readonly ComboBox _hz;
    private readonly ComboBox _kind;
    private readonly CheckBox _loop;
    private readonly CheckBox _attackBox;
    private readonly CheckBox _onion;
    private readonly Dictionary<string, TextBox> _fields = [];
    private readonly DispatcherTimer _timer;
    private int _playFrame;
    private int _playTicks;
    private bool _refreshing;

    private AnimCharacter AnimCharacter => _set.Characters[0];

    private AnimState? AnimState => _states?.SelectedItem as AnimState;

    private AnimFrame? AnimFrameSel => _frames?.SelectedItem as AnimFrame;

    public AnimationPane(IEditorHost host)
    {
        _host = host;
        _canvas = new AnimationCanvasControl();
        _states = new ListBox { Width = 170, DisplayMemberPath = nameof(AnimState.Name), Margin = new Thickness(4), MinHeight = 120 };
        _frames = new ListBox { Margin = new Thickness(4), Height = 70, ItemTemplate = FrameTemplate() };
        ScrollViewer.SetHorizontalScrollBarVisibility(_frames, ScrollBarVisibility.Auto);
        _frames.ItemsPanel = new ItemsPanelTemplate(new FrameworkElementFactory(typeof(StackPanel)) { Name = "p" });
        ((FrameworkElementFactory)_frames.ItemsPanel.VisualTree).SetValue(StackPanel.OrientationProperty, Orientation.Horizontal);
        _transitions = new DataGrid { AutoGenerateColumns = true, CanUserAddRows = true, Height = 150, Margin = new Thickness(4), MinWidth = 300 };
        _issues = new TextBox { IsReadOnly = true, Height = 90, Margin = new Thickness(4), VerticalScrollBarVisibility = ScrollBarVisibility.Auto, TextWrapping = TextWrapping.Wrap };
        _status = new TextBlock { Margin = new Thickness(8, 0, 8, 0), VerticalAlignment = VerticalAlignment.Center };
        _status.SetResourceReference(TextBlock.ForegroundProperty, "Theme.MutedText");
        _hz = new ComboBox { ItemsSource = new[] { 50, 60 }, SelectedItem = 60, Margin = new Thickness(4), ToolTip = "Export tick rate: 50 PAL, 60 NTSC" };
        _kind = new ComboBox { ItemsSource = Enum.GetValues<HitBoxKind>(), SelectedIndex = 0, Margin = new Thickness(4) };
        _loop = new CheckBox { Content = "Loop", Margin = new Thickness(6), VerticalAlignment = VerticalAlignment.Center };
        _attackBox = new CheckBox { Content = "Attack data", Margin = new Thickness(6), VerticalAlignment = VerticalAlignment.Center };
        _onion = new CheckBox { Content = "Onion skin", IsChecked = true, Margin = new Thickness(6), VerticalAlignment = VerticalAlignment.Center };

        Button Make(string text, RoutedEventHandler handler)
        {
            var button = new Button { Content = text, Margin = new Thickness(2), Padding = new Thickness(8, 2, 8, 2) };
            button.Click += handler;
            return button;
        }

        var toolbar = new WrapPanel { Margin = new Thickness(4) };
        foreach (UIElement element in new UIElement[]
        {
            new TextBlock { Text = "Hz", VerticalAlignment = VerticalAlignment.Center }, _hz,
            Make("New sample fighter", (_, _) => LoadAnimationSample()),
            Make("Load", LoadAnimation_Click), Make("Save", SaveAnimation_Click), Make("Export C", ExportAnimation_Click),
            Make("Import .air", ImportAir_Click), Make("Export .air", ExportAir_Click),
            Make("Play / stop", (_, _) => ToggleAnimationPlayback()), Make("Validate", (_, _) => RefreshAnimationIssues()),
            _onion, _status,
        })
        {
            toolbar.Children.Add(element);
        }

        var left = new DockPanel { Width = 190 };
        var stateButtons = new WrapPanel();
        stateButtons.Children.Add(Make("+ state", (_, _) => AddAnimationState()));
        stateButtons.Children.Add(Make("- state", (_, _) => RemoveAnimationState()));
        DockPanel.SetDock(stateButtons, Dock.Top);
        left.Children.Add(stateButtons);
        DockPanel.SetDock(_loop, Dock.Top);
        left.Children.Add(_loop);
        left.Children.Add(_states);

        var frameButtons = new WrapPanel();
        foreach (var button in new[]
        {
            Make("+ frame", (_, _) => { if (AnimState is { } s) { s.Frames.Add(AnimFrameSel?.Clone() ?? new AnimFrame()); SelectFrame(s.Frames.Count - 1); } }),
            Make("- frame", (_, _) => { if (AnimState is { Frames.Count: > 1 } s && AnimFrameSel is { } f) { s.Frames.Remove(f); SelectFrame(0); } }),
            Make("+ box", (_, _) => { if (AnimFrameSel is { } f) { var box = new HitBox { Kind = (HitBoxKind)_kind.SelectedItem, X = 8, Y = 8, Width = 12, Height = 12 }; f.Boxes.Add(box); _canvas.Selected = box; RefreshAnimationCanvas(); } }),
            Make("- box", (_, _) => { if (AnimFrameSel is { } f && _canvas.Selected is { } b) { f.Boxes.Remove(b); _canvas.Selected = null; RefreshAnimationCanvas(); } }),
        })
        {
            frameButtons.Children.Add(button);
        }

        frameButtons.Children.Add(_kind);
        var fields = new WrapPanel();
        foreach (var (key, label) in new[] { ("sprite", "Sprite frame"), ("ticks", "Ticks"), ("ox", "Offset X"), ("oy", "Offset Y"), ("dmg", "Damage"), ("kx", "Knock X"), ("ky", "Knock Y"), ("stun", "Hit stun") })
        {
            var box = new TextBox { Width = 46, Margin = new Thickness(2, 0, 8, 0) };
            box.LostFocus += (_, _) => ApplyAnimationFields();
            box.KeyDown += (_, e) => { if (e.Key == System.Windows.Input.Key.Enter) { ApplyAnimationFields(); } };
            _fields[key] = box;
            fields.Children.Add(new TextBlock { Text = label, VerticalAlignment = VerticalAlignment.Center });
            fields.Children.Add(box);
        }

        fields.Children.Add(_attackBox);
        _attackBox.Click += (_, _) => ApplyAnimationFields();
        _loop.Click += (_, _) => { if (AnimState is { } s && !_refreshing) { s.Loop = _loop.IsChecked == true; } };

        var center = new DockPanel { Margin = new Thickness(4) };
        foreach (var element in new UIElement[] { frameButtons, fields, _frames })
        {
            DockPanel.SetDock(element, Dock.Top);
            center.Children.Add(element);
        }

        var bottom = new DockPanel();
        DockPanel.SetDock(_transitions, Dock.Left);
        bottom.Children.Add(_transitions);
        bottom.Children.Add(_issues);
        DockPanel.SetDock(bottom, Dock.Bottom);
        center.Children.Add(bottom);
        center.Children.Add(new ScrollViewer { HorizontalScrollBarVisibility = ScrollBarVisibility.Auto, VerticalScrollBarVisibility = ScrollBarVisibility.Auto, Content = _canvas });

        var layout = new DockPanel();
        DockPanel.SetDock(toolbar, Dock.Top);
        DockPanel.SetDock(left, Dock.Left);
        layout.Children.Add(toolbar);
        layout.Children.Add(left);
        layout.Children.Add(center);

        _states.SelectionChanged += (_, _) => ShowAnimationState();
        _frames.SelectionChanged += (_, _) => ShowAnimationFrame();
        _canvas.BoxesChanged += (_, _) => RefreshAnimationFields();
        _transitions.CellEditEnding += (_, _) => _transitions.Dispatcher.BeginInvoke(RefreshAnimationIssues, DispatcherPriority.Background);
        _timer = new DispatcherTimer { Interval = TimeSpan.FromMilliseconds(1000.0 / 60) };
        _timer.Tick += (_, _) => TickAnimationPlayback();

        // The art may have been edited in the Sprites editor since the animation was opened.
        layout.IsVisibleChanged += (_, e) =>
        {
            if (e.NewValue is true && _spritePath is not null && _host.SpriteArt(_spritePath) is { } art)
            {
                _sprites = art;
                RefreshAnimationCanvas();
            }
        };
        Tab = new TabItem { Header = "Animation", Content = layout };
        LoadAnimationSample();
        _hz.SelectedItem = AnimationEditorAvailability.DefaultHz(_host.AssetPlatformId);
    }

    private static DataTemplate FrameTemplate()
    {
        var text = new FrameworkElementFactory(typeof(TextBlock));
        text.SetBinding(TextBlock.TextProperty, new System.Windows.Data.Binding(".") { Converter = new FrameLabelConverter() });
        text.SetValue(FrameworkElement.MarginProperty, new Thickness(6, 2, 6, 2));
        return new DataTemplate { VisualTree = text };
    }

    private sealed class FrameLabelConverter : System.Windows.Data.IValueConverter
    {
        public object Convert(object value, Type targetType, object parameter, System.Globalization.CultureInfo culture) =>
            value is AnimFrame f ? $"#{f.SpriteFrame}\n{f.DurationTicks}t{(f.Attack is null ? "" : " *")}" : "";

        public object ConvertBack(object value, Type targetType, object parameter, System.Globalization.CultureInfo culture) => throw new NotSupportedException();
    }

    private void LoadAnimationSample()
    {
        _set = AnimationSamples.Fighter();
        _sprites = AnimationSamples.FighterSprites();
        _spritePath = null;
        BindAnimationSet();
    }

    private void BindAnimationSet()
    {
        _refreshing = true;
        _states.ItemsSource = null;
        _states.ItemsSource = AnimCharacter.States;
        _refreshing = false;
        _states.SelectedIndex = 0;
        RefreshAnimationIssues();
    }

    private void ShowAnimationState()
    {
        _refreshing = true;
        _frames.ItemsSource = null;
        _frames.ItemsSource = AnimState?.Frames;
        _transitions.ItemsSource = AnimState?.Transitions;
        _loop.IsChecked = AnimState?.Loop;
        _refreshing = false;
        _frames.SelectedIndex = AnimState is { Frames.Count: > 0 } ? 0 : -1;
    }

    private void SelectFrame(int index)
    {
        _frames.Items.Refresh();
        _frames.SelectedIndex = index;
        ShowAnimationFrame();
    }

    private void ShowAnimationFrame()
    {
        _canvas.Selected = null;
        RefreshAnimationCanvas();
    }

    private void RefreshAnimationCanvas()
    {
        var sprite = _sprites.Sprites.FirstOrDefault(s => s.Name == AnimCharacter.Sprite) ?? _sprites.Sprites.FirstOrDefault();
        _canvas.Sprite = sprite;
        _canvas.Palette = _sprites.Palette;
        _canvas.Frame = AnimFrameSel;
        var index = AnimState?.Frames.IndexOf(AnimFrameSel!) ?? -1;
        _canvas.Onion = _onion.IsChecked == true && index > 0 ? AnimState!.Frames[index - 1] : null;
        _canvas.InvalidateMeasure();
        _canvas.InvalidateVisual();
        RefreshAnimationFields();
    }

    private void RefreshAnimationFields()
    {
        _refreshing = true;
        var frame = AnimFrameSel;
        var attack = frame?.Attack;
        string V(int? value) => value?.ToString() ?? string.Empty;
        _fields["sprite"].Text = V(frame?.SpriteFrame);
        _fields["ticks"].Text = V(frame?.DurationTicks);
        _fields["ox"].Text = V(frame?.OffsetX);
        _fields["oy"].Text = V(frame?.OffsetY);
        _fields["dmg"].Text = V(attack?.Damage);
        _fields["kx"].Text = V(attack?.KnockbackX);
        _fields["ky"].Text = V(attack?.KnockbackY);
        _fields["stun"].Text = V(attack?.HitStunTicks);
        _attackBox.IsChecked = attack is not null;
        _status.Text = _canvas.Selected is { } box ? $"{box.Kind} box {box.X},{box.Y} {box.Width}x{box.Height}" : "Drag boxes; drag the corner of the selected box to resize.";
        _refreshing = false;
    }

    private void ApplyAnimationFields()
    {
        if (_refreshing || AnimFrameSel is not { } frame)
        {
            return;
        }

        int Num(string key, int fallback) => int.TryParse(_fields[key].Text, out var n) ? n : fallback;
        frame.SpriteFrame = Math.Max(0, Num("sprite", frame.SpriteFrame));
        frame.DurationTicks = Math.Max(1, Num("ticks", frame.DurationTicks));
        frame.OffsetX = Num("ox", frame.OffsetX);
        frame.OffsetY = Num("oy", frame.OffsetY);
        if (_attackBox.IsChecked == true)
        {
            frame.Attack ??= new AttackData();
            frame.Attack.Damage = Math.Max(0, Num("dmg", frame.Attack.Damage));
            frame.Attack.KnockbackX = Num("kx", frame.Attack.KnockbackX);
            frame.Attack.KnockbackY = Num("ky", frame.Attack.KnockbackY);
            frame.Attack.HitStunTicks = Math.Max(0, Num("stun", frame.Attack.HitStunTicks));
        }
        else
        {
            frame.Attack = null;
        }

        _frames.Items.Refresh();
        RefreshAnimationCanvas();
        RefreshAnimationIssues();
    }

    private void AddAnimationState()
    {
        var n = AnimCharacter.States.Count + 1;
        while (AnimCharacter.Find("state" + n) is not null)
        {
            n++;
        }

        AnimCharacter.States.Add(new AnimState { Name = "state" + n, Frames = [new AnimFrame()], Transitions = [new AnimTransition { Trigger = "end", Target = AnimCharacter.InitialState }] });
        BindAnimationSet();
        _states.SelectedIndex = AnimCharacter.States.Count - 1;
    }

    private void RemoveAnimationState()
    {
        if (AnimState is { } state && state.Name != AnimCharacter.InitialState)
        {
            AnimCharacter.States.Remove(state);
            AnimCharacter.Moves.RemoveAll(m => m.State == state.Name);
            foreach (var other in AnimCharacter.States)
            {
                other.Transitions.RemoveAll(t => t.Target == state.Name);
            }

            BindAnimationSet();
        }
    }

    private void RefreshAnimationIssues()
    {
        if (_issues is null || _set.Characters.Count == 0)
        {
            return;
        }

        var lines = new List<string>();
        try
        {
            _set.Validate(_sprites);
            lines.AddRange(AnimCharacter.Analyze().Select(i => i.ToString()));
            foreach (var state in AnimCharacter.States)
            {
                var data = FrameData.Of(state);
                if (data.Active > 0)
                {
                    lines.Add($"{state.Name}: startup {data.Startup}, active {data.Active}, recovery {data.Recovery} ticks");
                }
            }
        }
        catch (InvalidDataException error)
        {
            lines.Insert(0, "Error: " + error.Message);
        }

        _issues.Text = string.Join(Environment.NewLine, lines);
    }

    private void ToggleAnimationPlayback()
    {
        if (_timer.IsEnabled)
        {
            _timer.Stop();
            return;
        }

        _playFrame = 0;
        _playTicks = 0;
        _timer.Start();
    }

    private void TickAnimationPlayback()
    {
        if (AnimState is not { Frames.Count: > 0 } state)
        {
            _timer.Stop();
            return;
        }

        if (++_playTicks >= state.Frames[_playFrame].DurationTicks)
        {
            _playTicks = 0;
            _playFrame++;
            if (_playFrame >= state.Frames.Count)
            {
                if (!state.Loop)
                {
                    _timer.Stop();
                    return;
                }

                _playFrame = 0;
            }
        }

        _canvas.Frame = state.Frames[_playFrame];
        _canvas.Onion = null;
        _canvas.InvalidateVisual();
    }

    private string AnimationFilePath(string extension) => GameWorkspace.ResolveAssetPath(_host.AssetsDirectory!, AnimCharacter.Name + extension);

    private bool AnimationAssetsReady()
    {
        if (_host.AssetsDirectory is null)
        {
            _status.Text = "Open or save a project first; assets are stored beside it.";
            return false;
        }

        Directory.CreateDirectory(_host.AssetsDirectory);
        return true;
    }

    private void SaveAnimation_Click(object sender, RoutedEventArgs e)
    {
        if (!AnimationAssetsReady())
        {
            return;
        }

        try
        {
            var path = AnimationFilePath(AnimationSet.FileExtension);
            File.WriteAllText(path, _set.ToJson());
            _host.MarkAssetSaved(path, Id, () => _set.ToJson());
            _status.Text = "Saved " + AnimCharacter.Name + AnimationSet.FileExtension;
            _host.RefreshProjectTree();
        }
        catch (InvalidDataException error)
        {
            _status.Text = error.Message;
        }
    }

    private void LoadAnimation_Click(object sender, RoutedEventArgs e)
    {
        if (!AnimationAssetsReady())
        {
            return;
        }

        Open(AnimationFilePath(AnimationSet.FileExtension));
    }

    public void Open(string path)
    {
        try
        {
            var set = AnimationSet.FromJson(_host.ReadAsset(path, Id));
            if (set.Characters.Count == 0)
            {
                throw new InvalidDataException("The file has no character.");
            }

            _set = set;
            _host.TrackAsset(path, Id, () => _set.ToJson());
            var spritePath = GameWorkspace.ResolveAssetPath(_host.AssetsDirectory!, set.SpriteDataset);
            _spritePath = set.SpriteDataset.Length > 0 ? spritePath : null;
            if (_spritePath is not null && _host.SpriteArt(_spritePath) is { } art)
            {
                _sprites = art;
            }

            BindAnimationSet();
            _host.Show(Id);
            _status.Text = "Loaded " + Path.GetFileName(path);
        }
        catch (Exception error) when (error is InvalidDataException or IOException)
        {
            if (_host.ReadingWorkspace) throw;
            _status.Text = "Could not load: " + error.Message;
        }
    }

    private void ExportAnimation_Click(object sender, RoutedEventArgs e)
    {
        if (!AnimationAssetsReady())
        {
            return;
        }

        try
        {
            var path = AnimationFilePath(".anim.h");
            File.WriteAllText(path, AnimationExporters.ToC(_set, AnimCharacter, _host.AssetPlatformId, (int)_hz.SelectedItem));
            _status.Text = "Exported " + Path.GetFileName(path);
            _host.RefreshProjectTree();
        }
        catch (ArgumentException error)
        {
            _status.Text = error.Message;
        }
    }

    private void ExportAir_Click(object sender, RoutedEventArgs e)
    {
        if (AnimationAssetsReady())
        {
            var sprite = _canvas.Sprite;
            File.WriteAllText(AnimationFilePath(".air"), MugenAir.Export(AnimCharacter, null, (sprite?.Width ?? 32) / 2, sprite?.Height ?? 48));
            _status.Text = "Exported " + AnimCharacter.Name + ".air (Clsn1 attack, Clsn2 hurt boxes; axis at bottom centre)";
        }
    }

    private void ImportAir_Click(object sender, RoutedEventArgs e)
    {
        if (!AnimationAssetsReady())
        {
            return;
        }

        var path = AnimationFilePath(".air");
        if (!File.Exists(path))
        {
            _status.Text = "Put " + AnimCharacter.Name + ".air in the assets folder first.";
            return;
        }

        try
        {
            var sprite = _canvas.Sprite;
            var imported = MugenAir.Import(File.ReadAllText(path), AnimCharacter.Name, AnimCharacter.Sprite, (sprite?.Width ?? 32) / 2, sprite?.Height ?? 48);
            _set.Characters[0] = imported;
            BindAnimationSet();
            _status.Text = $"Imported {imported.States.Count} actions; sprite frames are numbered by first use.";
        }
        catch (Exception error) when (error is InvalidDataException or IOException or FormatException)
        {
            _status.Text = "Could not import: " + error.Message;
        }
    }
}
