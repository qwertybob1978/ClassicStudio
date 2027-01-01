using System.IO;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using ClassicMacIde.Core.Common;
using ClassicMacIde.Core.Platforms;
using ClassicMacIde.Core.Platforms.Source;
using ClassicMacIde.Core.Assets;

using static ClassicMacIde.App.PaneControls;

namespace ClassicMacIde.App;

/// <summary>
/// The Palette tab: edits colour entries quantised to the hardware depth of the platform's graphics mode.
/// Shown only for platforms whose palette can be customised (EGA/VGA, Amiga, Macintosh).
/// </summary>
internal sealed class PalettePane : IEditorPane
{
    private readonly IArtHost _host;
    private readonly ComboBox _paletteModeBox;
    private readonly WrapPanel _paletteSwatches;
    private readonly Slider _paletteRed;
    private readonly Slider _paletteGreen;
    private readonly Slider _paletteBlue;
    private readonly TextBlock _paletteStatus;
    private List<ClassicMacRgbColor> _paletteColors = [];
    private int _paletteSelected;
    private bool _paletteUpdating;

    public string Id => EditorIds.Palette;

    public IReadOnlyList<string> Extensions { get; } = [PaletteDocument.FileExtension];

    public TabItem Tab { get; }

    public bool Shows(EditorLayout layout) => layout.Palette;

    /// <summary>The colours shown, which are the dataset's own list once it has a palette.</summary>
    internal IReadOnlyList<ClassicMacRgbColor> Colors => _paletteColors;

    public PalettePane(IArtHost host)
    {
        _host = host;
        _paletteModeBox = new ComboBox { MinWidth = 200, Margin = new Thickness(4), DisplayMemberPath = nameof(PaletteCapabilities.DisplayName) };
        _paletteSwatches = new WrapPanel { Margin = new Thickness(8) };
        _paletteStatus = new TextBlock { Margin = new Thickness(8, 0, 8, 0), VerticalAlignment = VerticalAlignment.Center };
        _paletteStatus.SetResourceReference(TextBlock.ForegroundProperty, "Theme.MutedText");

        Slider MakeSlider()
        {
            var slider = new Slider { Width = 220, Minimum = 0, TickFrequency = 1, IsSnapToTickEnabled = true, Margin = new Thickness(4) };
            slider.PreviewMouseDown += (_, _) => _host.RecordArt();
            slider.PreviewKeyDown += (_, _) => _host.RecordArt();
            slider.ValueChanged += (_, _) => PaletteSliderChanged();
            return slider;
        }

        _paletteRed = MakeSlider();
        _paletteGreen = MakeSlider();
        _paletteBlue = MakeSlider();

        Button Make(string text, RoutedEventHandler handler)
        {
            var button = new Button { Content = text, Margin = new Thickness(2), Padding = new Thickness(8, 2, 8, 2) };
            button.Click += handler;
            return button;
        }

        var toolbar = new WrapPanel { Margin = new Thickness(4) };
        foreach (UIElement element in new UIElement[]
        {
            _paletteModeBox,
            Make("Save art", (_, _) => AssetEditorAction(_paletteStatus, () => _host.SaveArt())),
            Make("Export .cmspal", SavePalette_Click),
            Make("Undo art", (_, _) => _host.UndoArt()),
            Make("Redo art", (_, _) => _host.RedoArt()),
            Make("Import .cmspal", LoadPalette_Click),
            Make("Export native", ExportPaletteNative_Click),
            Make("Import native", ImportPaletteNative_Click),
            _paletteStatus,
        })
        {
            toolbar.Children.Add(element);
        }

        var channels = new StackPanel { Margin = new Thickness(8), Orientation = Orientation.Horizontal };
        foreach (var (label, slider) in new[] { ("R", _paletteRed), ("G", _paletteGreen), ("B", _paletteBlue) })
        {
            channels.Children.Add(new TextBlock { Text = label, VerticalAlignment = VerticalAlignment.Center, Margin = new Thickness(8, 0, 0, 0) });
            channels.Children.Add(slider);
        }

        var layout = new DockPanel();
        DockPanel.SetDock(toolbar, Dock.Top);
        DockPanel.SetDock(channels, Dock.Top);
        layout.Children.Add(toolbar);
        layout.Children.Add(channels);
        layout.Children.Add(new ScrollViewer { VerticalScrollBarVisibility = ScrollBarVisibility.Auto, Content = _paletteSwatches });

        _paletteModeBox.SelectionChanged += (_, _) => ApplyMode();
        Tab = new TabItem { Header = "Palette", Content = layout, Visibility = Visibility.Collapsed };
    }

    private PaletteCapabilities? CurrentPaletteMode => _paletteModeBox.SelectedItem as PaletteCapabilities;

    /// <summary>Shows the Palette tab with the modes of the current platform, or hides it when colours are not customisable.</summary>
    internal void ApplyLayout(bool visible)
    {
        Tab.Visibility = visible ? Visibility.Visible : Visibility.Collapsed;
        var module = RetroPlatformCatalog.FindBuiltIn(_host.AssetPlatformId) as SourceRetroPlatform;
        var modes = module is { PaletteModes.Count: > 0 }
            ? module.PaletteModes.Where(mode => mode.HardwareId is null || mode.HardwareId == _host.HardwareId).Select(mode => mode.Capabilities)
            : LegacyPaletteModes();
        _paletteModeBox.ItemsSource = modes.ToArray();
        _paletteModeBox.SelectedIndex = _paletteModeBox.Items.Count > 0 ? (_host.AssetPlatformId == "dos-x86" ? 1 : 0) : -1;
    }

    private IEnumerable<PaletteCapabilities> LegacyPaletteModes() => _host.AssetPlatformId switch
    {
        // An ST has 3 bits per gun; the STE modes are offered for the STE profiles only, and first.
        "atari-st" => PaletteCapabilities.All.Where(c => c.ModeId == "atari-st" ||
            (c.ModeId == "atari-ste" && ClassicMacIde.Core.Platforms.Source.AtariSt.IsSte(_host.HardwareId))).OrderByDescending(c => c.ModeId),
        "amiga" => PaletteCapabilities.All.Where(c => c.ModeId.StartsWith("amiga", StringComparison.Ordinal)),
        "dos-x86" => PaletteCapabilities.All.Where(c => c.ModeId is "ega" or "vga"),
        "mac" => PaletteCapabilities.All.Where(c => c.ModeId == "mac"),
        _ => [],
    };

    /// <summary>Shows the artwork's colours as the selected mode has them.</summary>
    internal void ApplyMode()
    {
        if (CurrentPaletteMode is not { } mode)
        {
            return;
        }

        _paletteColors = _host.Art.Dataset.Palette.Count >= 2 ? _host.Art.Dataset.Palette : Enumerable.Range(0, mode.EntryCount)
            .Select(i => mode.Snap(RetroPalette.GrayRamp(Math.Min(mode.EntryCount, 256)).Colors[i]))
            .ToList();
        _paletteSelected = 0;
        _paletteUpdating = true;
        foreach (var slider in new[] { _paletteRed, _paletteGreen, _paletteBlue })
        {
            slider.Maximum = mode.MaxLevel;
        }

        _paletteUpdating = false;
        RebuildPaletteSwatches();
        SelectPaletteEntry(0);
        _paletteStatus.Text = $"{mode.EntryCount} entries, {mode.BitsPerChannel} bits per channel" + (mode.PerScanline ? " (can change per scanline)." : ".");
    }

    private void RebuildPaletteSwatches()
    {
        _paletteSwatches.Children.Clear();
        for (var index = 0; index < _paletteColors.Count; index++)
        {
            var color = _paletteColors[index];
            var swatch = new Button
            {
                Width = 28,
                Height = 28,
                Margin = new Thickness(2),
                Background = new SolidColorBrush(Color.FromRgb(color.Red, color.Green, color.Blue)),
                ToolTip = $"Entry {index}",
                Tag = index,
                BorderThickness = new Thickness(index == _paletteSelected ? 3 : 1),
            };
            swatch.Click += (_, _) => SelectPaletteEntry((int)swatch.Tag);
            _paletteSwatches.Children.Add(swatch);
        }
    }

    private void SelectPaletteEntry(int index)
    {
        if (CurrentPaletteMode is not { } mode || index < 0 || index >= _paletteColors.Count)
        {
            return;
        }

        _paletteSelected = index;
        var color = _paletteColors[index];
        _paletteUpdating = true;
        var editable = index < _host.Art.PaletteEntryCount(mode.ModeId, _paletteColors.Count);
        _paletteRed.IsEnabled = _paletteGreen.IsEnabled = _paletteBlue.IsEnabled = editable;
        _paletteRed.Value = mode.Quantize(color.Red);
        _paletteGreen.Value = mode.Quantize(color.Green);
        _paletteBlue.Value = mode.Quantize(color.Blue);
        _paletteUpdating = false;
        RebuildPaletteSwatches();
    }

    private void PaletteSliderChanged()
    {
        if (_paletteUpdating || CurrentPaletteMode is not { } mode ||
            _paletteSelected >= _host.Art.PaletteEntryCount(mode.ModeId, _paletteColors.Count))
        {
            return;
        }

        var color = new ClassicMacRgbColor(mode.Expand((int)_paletteRed.Value), mode.Expand((int)_paletteGreen.Value), mode.Expand((int)_paletteBlue.Value));
        (_paletteColors, _) = _host.Art.SetPaletteColor(_paletteColors, _paletteSelected, color, keep: _host.AssetsDirectory is not null);
        if (ReferenceEquals(_paletteColors, _host.Art.Dataset.Palette)) _host.MirrorPaletteEntry(_paletteSelected);
        RebuildPaletteSwatches();
        _host.RefreshSpritePalette();
        _host.RebindTiles();
        _host.RefreshDirty();
    }

    private bool TryGetPalettePath(string extension, out string path)
    {
        path = string.Empty;
        if (_host.AssetsDirectory is not { } directory)
        {
            _paletteStatus.Text = "Open or save a project first; assets are stored beside it.";
            return false;
        }

        Directory.CreateDirectory(directory);
        path = GameWorkspace.ResolveAssetPath(directory, "palette" + extension);
        return true;
    }

    private void SavePalette_Click(object sender, RoutedEventArgs e)
    {
        if (CurrentPaletteMode is { } mode && TryGetPalettePath(PaletteDocument.FileExtension, out var path))
        {
            var document = new PaletteDocument(_host.AssetPlatformId, mode.ModeId, ExportColors(mode));
            var text = document.ToJson();
            GameWorkspace.WriteAsset(path, text);
            _host.Art.RecordProjectPaletteExport(path, text, document);
            _host.MarkAssetSaved(path, Id, () => _host.Art.ProjectPaletteText(path));
            _paletteStatus.Text = "Saved " + Path.GetFileName(path);
            _host.RefreshProjectTree();
        }
    }

    private void LoadPalette_Click(object sender, RoutedEventArgs e)
    {
        if (!TryGetPalettePath(PaletteDocument.FileExtension, out var path))
        {
            return;
        }

        Open(path);
    }

    public void Open(string path)
    {
        if (!File.Exists(path))
        {
            _paletteStatus.Text = "No saved palette.";
            return;
        }

        try
        {
            var document = PaletteDocument.FromJson(File.ReadAllText(path));
            var modes = _paletteModeBox.Items.Cast<PaletteCapabilities>().ToList();
            var index = modes.FindIndex(m => m.ModeId == document.ModeId);
            if (index >= 0)
            {
                _paletteModeBox.SelectedIndex = index;
            }

            // Opening the colours the artwork already has changes nothing.
            var colors = _host.Art.PaletteForArtwork(document.Colors, document.ModeId);
            if (!colors.SequenceEqual(_host.Art.Dataset.Palette))
            {
                _host.ImportPalette(colors, overrideLegacy: !_host.ReadingWorkspace);
            }
            SelectPaletteEntry(0);
            _host.Show(Id);
            _paletteStatus.Text = "Loaded " + Path.GetFileName(path);
        }
        catch (InvalidDataException error)
        {
            if (_host.ReadingWorkspace) throw;
            _paletteStatus.Text = "Could not load: " + error.Message;
        }
    }

    private string PaletteNativeExtension =>
        PaletteCapabilities.NativeMode(CurrentPaletteMode?.ModeId)?.Extension ?? LegacyPaletteExtension(CurrentPaletteMode?.ModeId);

    private static string LegacyPaletteExtension(string? modeId) => modeId switch
    {
        "vga" or "ega" => ".dac",
        "mac" => ".clut",
        _ => ".colors",
    };

    private ClassicMacRgbColor[] ExportColors(PaletteCapabilities mode) =>
        _paletteColors.Take(_host.Art.PaletteEntryCount(mode.ModeId, _paletteColors.Count)).ToArray();

    private void ExportPaletteNative_Click(object sender, RoutedEventArgs e)
    {
        if (CurrentPaletteMode is not { } mode || !TryGetPalettePath(PaletteNativeExtension, out var path))
        {
            return;
        }

        var colors = ExportColors(mode);
        var bytes = PaletteCapabilities.NativeMode(mode.ModeId)?.Encode(colors) ?? (mode.ModeId switch
        {
            "vga" or "ega" => PaletteCapabilities.ToVgaDacBytes(colors),
            "mac" => PaletteCapabilities.ToMacClut(colors),
            _ => PaletteCapabilities.ToAmigaColorBytes(colors),
        });
        File.WriteAllBytes(path, bytes);
        _paletteStatus.Text = "Exported " + Path.GetFileName(path);
        _host.RefreshProjectTree();
    }

    private void ImportPaletteNative_Click(object sender, RoutedEventArgs e)
    {
        if (CurrentPaletteMode is not { } mode || !TryGetPalettePath(PaletteNativeExtension, out var path))
        {
            return;
        }

        if (!File.Exists(path))
        {
            _paletteStatus.Text = "No native palette file " + Path.GetFileName(path) + " in assets.";
            return;
        }

        try
        {
            var bytes = File.ReadAllBytes(path);
            var colors = PaletteCapabilities.NativeMode(mode.ModeId)?.Decode(bytes) ?? (mode.ModeId switch
            {
                "vga" or "ega" => PaletteCapabilities.FromVgaDacBytes(bytes),
                "mac" => PaletteCapabilities.FromMacClut(bytes),
                _ => PaletteCapabilities.FromAmigaColorBytes(bytes),
            });
            _host.ImportPalette(_host.Art.PaletteForArtwork(colors.Take(mode.EntryCount).ToArray(), mode.ModeId));
            SelectPaletteEntry(0);
            _paletteStatus.Text = $"Imported {_paletteColors.Count} entries from {Path.GetFileName(path)}";
        }
        catch (InvalidDataException error)
        {
            _paletteStatus.Text = "Could not import: " + error.Message;
        }
    }
}
