using System.IO;
using System.Windows;
using System.Windows.Controls;
using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Platforms;
using ClassicMacIde.Core.Platforms.Source;
using ClassicMacIde.Core.Testing;

namespace ClassicMacIde.App;

public partial class MainWindow
{
    private bool _gameMode;
    private bool _editorsShowAll;
    private EditorLayout _editorLayout = EditorLayouts.Capabilities("mac");

    private string? ProjectFolder => _projectFilePath is null ? null : Path.GetDirectoryName(_projectFilePath);

    /// <summary>The editors for the open project: the platform's abilities narrowed to the project kind and the user's choices.</summary>
    private EditorLayout ComputeEditorLayout()
    {
        if (_editorsShowAll)
        {
            var capabilities = EditorLayouts.Capabilities(_platform.Id, AssetHardwareId);
            return CurrentProjectKind is ProjectKind.SourceApplication or ProjectKind.Sound
                ? capabilities with { Designer = false, Flow = false }
                : capabilities;
        }

        if (ProjectFolder is not { } folder)
        {
            return EditorLayouts.Resolve(_platform.Id, ProjectKind.Application, null, EditorPrefs.Empty);
        }

        var source = ProjectSourceFolder;
        return EditorLayouts.Resolve(
            _platform.Id, CurrentProjectKind, GameProfile.Detect(folder, source), EditorPrefs.Load(folder), AssetHardwareId, EditorLayouts.ProjectEditors(folder));
    }

    /// <summary>Shows only the editors the project needs and its platform can do, with that platform's formats.</summary>
    private void ApplyPlatformEditors()
    {
        NativePreviewButton.Visibility = _platform.Id == "dos-x86" && CurrentProjectKind == ProjectKind.Application
            ? Visibility.Visible : Visibility.Collapsed;
        LiveNativeToggle.Visibility = NativePreviewButton.Visibility;
        if (LiveNativeToggle.Visibility != Visibility.Visible)
        {
            LiveNativeToggle.IsChecked = false;
        }

        if (_spritesTab is null || _tilesTab is null)
        {
            return;
        }

        var platformId = AssetPlatformId;
        var layout = ComputeEditorLayout();
        _editorLayout = layout;
        _changingDatasetFrame = true;
        var module = RetroPlatformCatalog.FindBuiltIn(platformId) as SourceRetroPlatform;
        _spriteFormatBox!.ItemsSource = (module?.SpriteFormats ?? []).Concat(SpriteFormats.Where(format => format.PlatformId == platformId ||
            (format.PlatformId == "portable" && layout.Sprites))).ToArray();
        _spriteFormatBox.SelectedIndex = _spriteFormatBox.Items.Count > 0 ? 0 : -1;
        _changingDatasetFrame = false;
        _tileFormatBox!.ItemsSource = (module?.TileFormats ?? []).Concat(TileFormats.Where(format => format.PlatformId == platformId ||
            (format.PlatformId == "portable" && layout.Tiles))).ToArray();
        _tileFormatBox.SelectedIndex = _tileFormatBox.Items.Count > 0 ? 0 : -1;
        ApplyPaletteEditor(layout.Palette);
        ApplyDataEditor();
        ApplyAnimationEditorVisibility();
        ApplyEntityEditor();
        ApplySoundEditor();
        ApplyHexEditor(platformId);
        // The per-editor Apply methods set up platform formats; visibility comes from the layout alone.
        _spritesTab.Visibility = Show(layout.Sprites);
        _tilesTab.Visibility = Show(layout.Tiles);
        if (_paletteTab is not null) _paletteTab.Visibility = Show(layout.Palette);
        if (_dataTab is not null) _dataTab.Visibility = Show(layout.Data);
        if (_animTab is not null) _animTab.Visibility = Show(layout.Animation);
        if (_entitiesTab is not null) _entitiesTab.Visibility = Show(layout.Entities);
        if (_soundTab is not null) _soundTab.Visibility = Show(layout.Sound);
        if (_hexTab is not null) _hexTab.Visibility = Show(layout.Hex);
        ApplyGameEditorTabs(layout);
        ApplyGameTests(layout);
        if (!layout.Animation) _animTimer?.Stop();
        if (!layout.Entities && _entityPlay is not null) _entityPlay.IsChecked = false;

        // Widgets and forms are the application surface; a game can opt in for its menus and dialogs.
        DesignerToolGroup.Visibility = Show(layout.Designer);
        DesignerAddGroup.Visibility = Show(layout.Designer);
        var review = ProjectFolder is not null && CodeReview.Applies(layout, CurrentProjectKind);
        DesignerTab.Visibility = Show(layout.Designer || review);
        ApplyReview(review);
        ComponentsRibbonTab.Visibility = Show(layout.Designer);
        DesignRibbonTab.Visibility = Show(layout.Designer);
        if (_widgetsRibbonTab is not null)
        {
            _widgetsRibbonTab.Visibility = layout.Designer && _widgetRegistry.Definitions.Count > 0 ? Visibility.Visible : Visibility.Collapsed;
        }

        if (!layout.Designer && PaletteTabs.SelectedItem is TabItem { Visibility: Visibility.Collapsed })
        {
            PaletteTabs.SelectedItem = PaletteTabs.Items.OfType<TabItem>().First(item => item.Header as string == "Project");
        }

        RefreshWorkspaceArtAfterLayout();
        FlowTab.Visibility = Show(layout.Flow);
        FlowRibbonTab.Visibility = Show(layout.Flow);
        if (RibbonTabs.SelectedItem is TabItem { Visibility: Visibility.Collapsed })
        {
            RibbonTabs.SelectedIndex = 0;
        }

        _gameMode = CurrentProjectKind == ProjectKind.Game;

        ApplyDockLayout();
        if (WorkspaceTabs.SelectedItem is not TabItem { Visibility: Visibility.Visible })
        {
            WorkspaceTabs.SelectedItem = WorkspaceTabs.Items.OfType<TabItem>().First(item => item.Header as string == "Code");
        }

        RefreshEditorsMenu();
    }

    private static Visibility Show(bool visible) => visible ? Visibility.Visible : Visibility.Collapsed;

    /// <summary>Whether the current project shows a designer with a standard button.</summary>
    internal bool HasWidgetDesigner => _editorLayout.Designer && _widgetRegistry.Definitions.Any(definition => definition.Id == "button");

    /// <summary>
    /// Window > Editors: lists every editor; a check box shows or hides it for this project. Editors the platform
    /// cannot do are disabled, so a project never offers a tool that does not apply to it.
    /// </summary>
    private void RefreshEditorsMenu()
    {
        EditorsMenuItem.Items.Clear();
        var capable = EditorLayouts.Capabilities(_platform.Id, AssetHardwareId);
        var folder = ProjectFolder;
        var kind = CurrentProjectKind;
        foreach (var id in IdeWindows.EditorIdsInMenu)
        {
            var title = IdeWindows.Title(id);
            var item = new MenuItem
            {
                Header = title,
                IsCheckable = true,
                IsChecked = _editorLayout.Has(id),
                IsEnabled = folder is not null && capable.Has(id) &&
                    EditorLayouts.AppliesToKind(id, kind),
            };
            var editorId = id;
            item.Click += (_, _) => ToggleEditor(editorId, item.IsChecked);
            EditorsMenuItem.Items.Add(item);
        }
    }

    private void ToggleEditor(string editorId, bool visible)
    {
        if (ProjectFolder is null)
        {
            return;
        }

        SetEditorsVisible([editorId], visible);
        if (editorId == EditorIds.Tests && visible) ShowGameTests();
    }

    /// <summary>Shows or hides editors for this project (remembered beside it) and brings the arrangement in line, once.</summary>
    private void SetEditorsVisible(IEnumerable<string> editorIds, bool visible)
    {
        if (ProjectFolder is not { } folder)
        {
            return;
        }

        var source = ProjectSourceFolder;
        var kind = CurrentProjectKind;
        var defaults = EditorLayouts.Defaults(_platform.Id, kind, GameProfile.Detect(folder, source), AssetHardwareId);
        var fromFiles = EditorLayouts.ProjectEditors(folder);
        var prefs = EditorPrefs.Load(folder);
        var ids = editorIds.ToArray();
        foreach (var id in ids)
        {
            prefs = prefs.With(id, visible, defaults.Has(id) || fromFiles.Contains(id));
        }

        prefs.Save(folder);
        ApplyPlatformEditors();
        StatusText.Text = ids.Length == 1
            ? $"{(visible ? "Showing" : "Hiding")} the {ids[0]} editor for this project."
            : $"{(visible ? "Showing" : "Hiding")} {ids.Length} editors for this project.";
    }
}
