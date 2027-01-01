using System.IO;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Data;
using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Platforms;
using ClassicMacIde.Core.Profiles;
using Microsoft.Win32;

namespace ClassicMacIde.App;

public partial class MainWindow
{
    /// <summary>The platform whose asset editors, exporters and sound chips the project uses (the Commodore 64 Ultimate uses the C64 ones).</summary>
    private string AssetPlatformId => PlatformFamily.Base(_platform.Id);

    private string? AssetHardwareId => (TargetProfileSelector.SelectedItem as TargetProfile)?.Id;

    private void RegisterAssetPane(string id, FrameworkElement pane)
    {
        var scrolling = new ScrollViewer { Content = pane, VerticalScrollBarVisibility = ScrollBarVisibility.Auto };
        WorkspaceTabs.RegisterTool(id, PanelPlacement.Info(id).Title, scrolling);
    }

    private string? PickAsset(string title, string extension) => AssetEditorKit.PickAsset(this, title, extension);

    private void SaveEditorAsset(string name, string extension, ref string? openPath, string document, TextBlock status)
    {
        var path = openPath ?? GameAssetPath(name + extension, status);
        if (path is null) return;
        File.WriteAllText(path, document);
        openPath = path;
        ApplyPlatformEditors();
        RefreshProjectTree();
        status.Text = "Saved " + Path.GetFileName(path);
    }

    private void WriteEditorExport(string stem, (string Header, string Source) pair, TextBlock status, int bytes, params string[] runtime) =>
        AssetEditorKit.WriteExport(this, stem, pair, status, bytes, runtime);

    private IEnumerable<string> EditorAssetFiles(string extension) => AssetEditorKit.Files(this, extension);

    private void CheckEditorAssetSet(string extension, string? openPath, string name, int bytes, bool meshTable = false) =>
        AssetEditorKit.CheckAssetSet(this, extension, openPath, name, bytes, meshTable);

    private void OpenGeneratedMap(string path)
    {
        // A map without unsaved changes is read again: the Generator may have rewritten it.
        if (_workspaceAssets.TryGetValue(path, out var asset) && asset.Read() == asset.Saved)
        {
            _workspaceAssets.Remove(path);
            if (string.Equals(OpenMapPath, path, StringComparison.OrdinalIgnoreCase)) _activeAsset.Remove(TileMapAsset);
        }

        var map = TileMap.FromJson(ReadWorkspaceAsset(path, TileMapAsset));
        var last = map.MaxTile();
        while (_tileSet.Count <= last) _tileSet.Add();
        if (OpenMapPath is null) _heldTilesMap = _tileMap.ToJson();
        _tileMap = map;
        BindTileModel();
        TrackWorkspaceAsset(path, TileMapAsset, () => _tileMap.ToJson());
        if (ShowIdeWindow(EditorIds.Tiles)) _tileStatus!.Text = $"Loaded {Path.GetFileName(path)}.";
    }

    private string? _assetEditorProject;
    private void RefreshAssetEditorProject()
    {
        var key = ProjectFolder + "|" + AssetPlatformId;
        if (_assetEditorProject == key) return;
        _assetEditorProject = key;
        if (_meshTab is not null) LoadMesh(MeshDocument.Sample(), null);
        if (_generatorTab is not null) LoadGenerator(GeneratorDocument.Sample(), null);
        RefreshMarsEditorProject();
    }
}
