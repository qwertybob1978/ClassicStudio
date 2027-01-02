using System.IO;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Data;

namespace ClassicMacIde.App;

/// <summary>
/// The controls the asset editors build their tabs and tool panes from: toolbar buttons, status text, JSON panels,
/// property rows and grids. They hold no state.
/// </summary>
internal static class PaneControls
{
    /// <summary>The errors that mean an asset file could not be read or written, to report instead of crashing.</summary>
    internal static bool AssetFileError(Exception error) => error is IOException or UnauthorizedAccessException or
        InvalidDataException or ArgumentException or FormatException or System.Text.Json.JsonException or InvalidOperationException or OverflowException;

    internal static void AssetEditorAction(TextBlock status, Action action)
    {
        try { action(); }
        catch (Exception error) when (error is IOException or InvalidDataException or UnauthorizedAccessException or ArgumentException or
            System.Text.Json.JsonException or FormatException or OverflowException)
        {
            status.Text = error.Message;
        }
    }

    /// <summary>A label beside a control.</summary>
    internal static TextBlock PaneLabel(string text) => new() { Text = text, VerticalAlignment = VerticalAlignment.Center, Margin = new Thickness(4, 0, 4, 0) };

    internal static Button GameButton(string text, RoutedEventHandler handler)
    {
        var button = new Button { Content = text, Margin = new Thickness(2), Padding = new Thickness(8, 2, 8, 2) };
        button.Click += handler;
        return button;
    }

    internal static TextBlock GameStatus()
    {
        var status = new TextBlock { Margin = new Thickness(8, 0, 8, 0), VerticalAlignment = VerticalAlignment.Center, TextWrapping = TextWrapping.Wrap, MaxWidth = 520 };
        status.SetResourceReference(TextBlock.ForegroundProperty, "Theme.MutedText");
        return status;
    }

    internal static TextBox GameJsonBox() => new()
    {
        AcceptsReturn = true,
        AcceptsTab = true,
        FontFamily = new System.Windows.Media.FontFamily("Consolas"),
        VerticalScrollBarVisibility = ScrollBarVisibility.Auto,
        HorizontalScrollBarVisibility = ScrollBarVisibility.Auto,
        Width = 340,
    };

    internal static DockPanel GameSidePanel(string title, TextBox json, Button apply)
    {
        var side = new DockPanel { Margin = new Thickness(4) };
        var heading = new TextBlock { Text = title, Margin = new Thickness(4) };
        DockPanel.SetDock(heading, Dock.Top);
        side.Children.Add(heading);
        DockPanel.SetDock(apply, Dock.Bottom);
        side.Children.Add(apply);
        side.Children.Add(json);
        return side;
    }

    internal static string GameAssetName(string text, string fallback) =>
        System.Text.RegularExpressions.Regex.IsMatch(text, "^[A-Za-z_][A-Za-z0-9_]*$") ? text : fallback;

    internal static DockPanel AssetEditorLayout(FrameworkElement content, TextBlock status, params UIElement[] commands)
    {
        var root = new DockPanel { Margin = new Thickness(5) };
        var toolbar = new WrapPanel();
        foreach (var command in commands) toolbar.Children.Add(command);
        DockPanel.SetDock(toolbar, Dock.Top);
        DockPanel.SetDock(status, Dock.Bottom);
        root.Children.Add(toolbar);
        root.Children.Add(status);
        root.Children.Add(content);
        return root;
    }

    internal static StackPanel AssetPane() => new() { Margin = new Thickness(7) };

    internal static Binding AssetBinding(string path) => new(path)
    {
        UpdateSourceTrigger = UpdateSourceTrigger.LostFocus,
        ValidatesOnExceptions = true,
        NotifyOnValidationError = true,
    };

    internal static DataGrid AssetGrid(bool readOnly, params (string Title, string Path)[] columns)
    {
        var grid = new DataGrid
        {
            AutoGenerateColumns = false,
            CanUserAddRows = false,
            CanUserDeleteRows = false,
            SelectionUnit = DataGridSelectionUnit.FullRow,
            SelectionMode = DataGridSelectionMode.Single,
            IsReadOnly = readOnly,
            MinHeight = 75,
            Margin = new Thickness(0, 3, 0, 3),
            HorizontalScrollBarVisibility = ScrollBarVisibility.Auto,
        };
        foreach (var (title, path) in columns)
            grid.Columns.Add(new DataGridTextColumn { Header = title, Binding = AssetBinding(path), Width = new(1, DataGridLengthUnitType.Star) });
        return grid;
    }

    internal static void AssetField(Panel pane, string title, string property, Action changed, string? tip = null, IEnumerable<string>? options = null, bool toggle = false)
    {
        var row = new DockPanel { Margin = new Thickness(0, 2, 0, 2), ToolTip = tip };
        var label = new TextBlock { Text = title, Width = 104, VerticalAlignment = VerticalAlignment.Center };
        row.Children.Add(label);
        if (options is not null)
        {
            var choice = new ComboBox { ItemsSource = options };
            choice.SetBinding(SelectorProperty, new Binding(property) { UpdateSourceTrigger = UpdateSourceTrigger.PropertyChanged });
            choice.DropDownClosed += (_, _) => changed();
            row.Children.Add(choice);
        }
        else if (toggle)
        {
            var check = new CheckBox { VerticalAlignment = VerticalAlignment.Center };
            check.SetBinding(System.Windows.Controls.Primitives.ToggleButton.IsCheckedProperty, property);
            check.Click += (_, _) => changed();
            row.Children.Add(check);
        }
        else
        {
            var field = new TextBox { MinWidth = 45 };
            field.SetBinding(TextBox.TextProperty, AssetBinding(property));
            field.LostKeyboardFocus += (_, _) => changed();
            field.KeyDown += (_, e) =>
            {
                if (e.Key != System.Windows.Input.Key.Enter) return;
                field.GetBindingExpression(TextBox.TextProperty)?.UpdateSource();
                changed();
                e.Handled = true;
            };
            row.Children.Add(field);
        }
        pane.Children.Add(row);
    }

    private static DependencyProperty SelectorProperty => System.Windows.Controls.Primitives.Selector.SelectedItemProperty;

    internal static void AssetHeading(Panel pane, string value) =>
        pane.Children.Add(new TextBlock { Text = value, FontWeight = FontWeights.SemiBold, Margin = new Thickness(0, 8, 0, 2) });

    internal static void AssetEditCommitted(DataGrid grid, Action refresh) =>
        grid.CellEditEnding += (_, _) => grid.Dispatcher.BeginInvoke(refresh, System.Windows.Threading.DispatcherPriority.Background);
}
