using System.IO;
using System.Windows;
using System.Windows.Controls;
using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Platforms;

namespace ClassicMacIde.App;

/// <summary>Setting up the game asset editors, their asset paths and opening asset files.</summary>
public partial class MainWindow : IEditorHost
{
    /// <summary>The editors that are classes of their own, in tab order.</summary>
    private readonly List<IEditorPane> _panes = [];

    private void AddPane(IEditorPane pane)
    {
        WorkspaceTabs.Items.Add(pane.Tab);
        _panes.Add(pane);
    }

    string? IEditorHost.ProjectFolder => ProjectFolder;
    string IEditorHost.SourceFolder => ProjectSourceFolder;
    string IEditorHost.PlatformId => _platform.Id;
    string IEditorHost.AssetPlatformId => AssetPlatformId;
    string? IEditorHost.AssetPath(string fileName, TextBlock status) => GameAssetPath(fileName, status);
    string IEditorHost.ReadAsset(string path, string paneId) => ReadWorkspaceAsset(path, paneId);
    void IEditorHost.TrackAsset(string path, string paneId, Func<string> read) => TrackWorkspaceAsset(path, paneId, read);
    void IEditorHost.RefreshProjectTree() => RefreshProjectTree();
    void IEditorHost.Show(string paneId) => WorkspaceTabs.SelectedItem = _panes.First(pane => pane.Id == paneId).Tab;

    private void InitializeGameEditors()
    {
        InitializeRulesEditor();
        InitializeSceneEditor();
        InitializeTrackEditor();
        InitializeLevelEditor();
        InitializeMarsEditors();
        InitializeCharsetEditor();
        InitializeMeshEditor();
        InitializeGeneratorEditor();
        InitializeConfigEditor();
        InitializeTerrainEditor();
        InitializeSplitScreenEditor();
        InitializeManualEditor();
    }

    private void ApplyGameEditorTabs(EditorLayout layout)
    {
        RefreshAssetEditorProject();
        ApplyCharsetEditor();
        foreach (var pane in _panes)
        {
            pane.FollowProject();
            pane.Tab.Visibility = Show(pane.Shows(layout));
        }

        if (_rulesTab is not null) _rulesTab.Visibility = layout.Rules ? Visibility.Visible : Visibility.Collapsed;
        if (_sceneTab is not null) _sceneTab.Visibility = layout.Scene ? Visibility.Visible : Visibility.Collapsed;
        if (_levelTab is not null) _levelTab.Visibility = Show(layout.Level);
        if (_techTab is not null) _techTab.Visibility = Show(layout.Tech);
        if (_unitTab is not null) _unitTab.Visibility = Show(layout.Unit);
        if (_terrainTab is not null) _terrainTab.Visibility = Show(layout.Terrain);
        if (_splitTab is not null) _splitTab.Visibility = Show(layout.Split);
        if (_manualTab is not null) _manualTab.Visibility = Show(layout.Manual);
        if (_trackTab is not null) _trackTab.Visibility = layout.Track ? Visibility.Visible : Visibility.Collapsed;
        if (_charsetTab is not null) _charsetTab.Visibility = layout.Charset ? Visibility.Visible : Visibility.Collapsed;
        if (_meshTab is not null) _meshTab.Visibility = layout.Mesh ? Visibility.Visible : Visibility.Collapsed;
        if (_generatorTab is not null) _generatorTab.Visibility = layout.Generator ? Visibility.Visible : Visibility.Collapsed;
        if (_configTab is not null) _configTab.Visibility = layout.Config ? Visibility.Visible : Visibility.Collapsed;
    }

    /// <summary>Selects the editor tab with this header (used by the smoke test's screenshots).</summary>
    internal void SelectWorkspaceTab(string header)
    {
        if (WorkspaceTabs.Items.OfType<TabItem>().FirstOrDefault(tab => tab.Visibility == Visibility.Visible && Equals(tab.Header, header)) is { } found)
        {
            WorkspaceTabs.SelectedItem = found;
        }
    }

    /// <summary>The path for an asset file in the project's workspace (its kind's folder is created when the workspace has one).</summary>
    private string? GameAssetPath(string fileName, TextBlock status)
    {
        if (AssetsDirectory is not { } directory)
        {
            status.Text = "Open or save a project first; assets are stored beside it.";
            return null;
        }

        Directory.CreateDirectory(directory);
        return GameWorkspace.EnsureAssetPath(directory, fileName);
    }

    /// <summary>Opens a game asset file in its editor tab; false when the extension has no editor here.</summary>
    private bool OpenGameAsset(string path)
    {
        try
        {
            if (path.EndsWith(".tiles.json", StringComparison.OrdinalIgnoreCase))
            {
                LoadTiles(path);
                if (!_readingWorkspace) WorkspaceTabs.SelectedItem = _tilesTab;
                return true;
            }

            var extension = Path.GetExtension(path);
            if (_panes.FirstOrDefault(pane => pane.Extensions.Contains(extension, StringComparer.OrdinalIgnoreCase)) is { } owner)
            {
                owner.Open(path);
                return true;
            }

            switch (Path.GetExtension(path).ToLowerInvariant())
            {
                case ".cmdata": OpenDataAsset(path); return true;
                case ".cmsprites": OpenSpriteDataset(path); return true;
                case ".cmspal": OpenPaletteAsset(path); return true;
                case ".cmanim": OpenAnimationAsset(path); return true;
                case ".cments": OpenEntityAsset(path); return true;
                case ".cmsound": OpenSoundAsset(path); return true;
                case ".cmrules": OpenRulesPack(path); return true;
                case ".cmscene": OpenSceneDocument(path); return true;
                case LevelDocument.FileExtension: OpenLevel(path); return true;
                case TechDocument.FileExtension: OpenTech(path); return true;
                case UnitDocument.FileExtension: OpenUnit(path); return true;
                case ".cmtrack": OpenTrackDocument(path); return true;
                case ".cmchars": OpenCharset(path); return true;
                case TerrainDocument.FileExtension: OpenTerrain(path); return true;
                case SplitScreenDocument.FileExtension: OpenSplitScreen(path); return true;
                case ManualDocument.FileExtension: OpenManual(path); return true;
                case MeshDocument.FileExtension: OpenMesh(path); return true;
                case GeneratorDocument.FileExtension: OpenGenerator(path); return true;
                case ConfigDocument.FileExtension: OpenConfig(path); return true;
                case ".cmmap": OpenGeneratedMap(path); return true;
                default: return false;
            }
        }
        catch (Exception error) when (!_readingWorkspace && AssetFileError(error))
        {
            StatusText.Text = "Could not open " + Path.GetFileName(path) + ": " + error.Message;
            return true;
        }
    }

    internal bool OpenGameAssetForSmoke(string path) => OpenGameAsset(path);
}
