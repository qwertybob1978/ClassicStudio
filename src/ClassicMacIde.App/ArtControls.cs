using System.Windows;
using System.Windows.Controls;
using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Common;
using static ClassicMacIde.App.PaneControls;

namespace ClassicMacIde.App;

/// <summary>What the Tiles and Level editors have in common.</summary>
internal static class ArtControls
{
    /// <summary>Shows <paramref name="body"/> with Apply and Cancel; true for Apply.</summary>
    internal static bool Dialog(Window owner, string title, Panel body)
    {
        var dialog = new Window
        {
            Title = title,
            Owner = owner,
            Content = body,
            SizeToContent = SizeToContent.WidthAndHeight,
            MinWidth = 250,
            WindowStartupLocation = WindowStartupLocation.CenterOwner,
        };
        var buttons = new WrapPanel();
        var apply = GameButton("Apply", (_, _) => dialog.DialogResult = true);
        var cancel = GameButton("Cancel", (_, _) => dialog.DialogResult = false);
        apply.IsDefault = true;
        cancel.IsCancel = true;
        buttons.Children.Add(apply);
        buttons.Children.Add(cancel);
        body.Children.Add(buttons);
        return dialog.ShowDialog() == true;
    }

    /// <summary>The pixels of the 1-bit screen for tiles in these colours, or null where tiles are shown in colour.</summary>
    internal static Func<byte, int, int, bool>? Dither(bool monochrome, RetroPalette palette)
    {
        if (!monochrome) return null;
        var logical = ClosestLogicalColors(palette.Colors);
        return (value, x, y) => MacTileDither.IsWhite(logical[Math.Min(value, logical.Length - 1)], x, y);
    }

    internal static byte[] ClosestLogicalColors(IReadOnlyList<ClassicMacRgbColor> colors) =>
        colors.Select((color, index) => index == 0 ? (byte)0 : (byte)Enumerable.Range(1, 15).MinBy(ink =>
        {
            var reference = RetroPalette.Commodore64.Colors[ink];
            var r = reference.Red - color.Red;
            var g = reference.Green - color.Green;
            var b = reference.Blue - color.Blue;
            return r * r + g * g + b * b;
        })).ToArray();
}
