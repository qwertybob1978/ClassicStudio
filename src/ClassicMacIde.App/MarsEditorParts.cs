using System.IO;
using System.Windows;
using System.Windows.Controls;
using ClassicMacIde.Core.Data;

namespace ClassicMacIde.App;

/// <summary>What the Tech and Unit editors of the strategy game share: their layout and the game's statistics.</summary>
internal static class MarsEditorParts
{
    internal static DockPanel Split(UIElement main, StackPanel inspector)
    {
        var panel = new DockPanel();
        var scroll = new ScrollViewer { Width = 245, Content = inspector, VerticalScrollBarVisibility = ScrollBarVisibility.Auto };
        DockPanel.SetDock(scroll, Dock.Right);
        panel.Children.Add(scroll);
        panel.Children.Add(main);
        return panel;
    }

    internal static DataTable? Stats(IEditorHost host, string kind)
    {
        var path = AssetEditorKit.Files(host, ".cmdata").FirstOrDefault(p => Path.GetFileName(p) == "mars.cmdata");
        return path is null ? null : DataSet.Load(path).FindTable(kind == "unit" ? "units" : "structures");
    }

    internal static HashSet<string> StatIds(IEditorHost host) => new[] { "unit", "structure" }
        .Select(kind => Stats(host, kind)).OfType<DataTable>()
        .SelectMany(table => table.Rows.Select(row => table.Name + "." + row[0])).ToHashSet(StringComparer.Ordinal);
}
