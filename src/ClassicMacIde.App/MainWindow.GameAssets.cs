using System.IO;
using System.Windows;
using System.Windows.Controls;
using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Common;
using ClassicMacIde.Core.Platforms;

using static ClassicMacIde.App.PaneControls;

namespace ClassicMacIde.App;

/// <summary>Setting up the game asset editors, their asset paths and opening asset files.</summary>
public sealed partial class MainWindow : IArtHost
{
    /// <summary>The editors that are classes of their own, in tab order.</summary>
    private readonly List<IEditorPane> _panes = [];

    /// <summary>Kept for the workspace, which loads the datasets, and for the other art editors.</summary>
    private readonly SpritesPane? _spritesPane;

    /// <summary>Kept for the workspace, which loads the palette and shows the artwork's colours again.</summary>
    private readonly PalettePane? _palettePane;

    /// <summary>Kept for the workspace, which loads the tile maps, and for the editor check.</summary>
    private readonly TilesPane? _tilesPane;

    /// <summary>The colours the artwork is shown in.</summary>
    private RetroPalette WorkspaceArtPalette => _tilesPane?.ArtPalette ?? _art.ArtPalette(null);

    private bool IsMacMonoArt => _platform.Id == "mac" &&
        TargetProfileSelector.SelectedItem is Core.Profiles.TargetProfile { IsColor: false };

    /// <summary>Kept for the workspace, which loads the levels, and for the editors that change their artwork.</summary>
    private LevelPane? _levelPane;

    /// <summary>Kept for the workspace, which loads the game data after the other assets.</summary>
    private readonly DataPane? _dataPane;

    internal bool GameDataLoaded => _dataPane!.GameDataLoaded;

    /// <summary>Kept for the contextual ribbon and emulator sound card selection.</summary>
    private readonly SoundPane? _soundPane;

    /// <summary>Kept for the project, which opens its strategy map.</summary>
    private readonly HexPane? _hexPane;

    /// <summary>Kept for the Level editor.</summary>
    private readonly EntitiesPane? _entitiesPane;

    /// <summary>Kept for the Config preview.</summary>
    private CharsetPane? _charsetPane;

    private void AddPane(IEditorPane pane)
    {
        WorkspaceTabs.Items.Add(pane.Tab);
        _panes.Add(pane);
    }

    ArtDocument IArtHost.Art => _art;
    RetroPalette IArtHost.ArtPalette => WorkspaceArtPalette;
    void IArtHost.RecordArt() => RecordArt();
    void IArtHost.UndoArt() => UndoArt();
    void IArtHost.RedoArt() => RedoArt();
    string? IArtHost.SaveArt() => SaveWorkspaceAssets();
    void IArtHost.RefreshArtEditors() => RefreshArtEditors();
    void IArtHost.RebindTiles() => _tilesPane?.BindDataset();
    string? IArtHost.OpenMapPath => OpenMapPath;
    void IArtHost.OpenGeneratedMap(string path) => OpenGeneratedMap(path);
    void IArtHost.RefreshLevelArt() => _levelPane?.RefreshArt();
    IReadOnlyList<DatasetSprite> IArtHost.MatrixTiles => _tilesPane!.MatrixTiles;
    void IArtHost.SaveProject() => SaveProject_Click(this, new RoutedEventArgs());
    bool IArtHost.IsWorkspaceFile(string path) => IsWorkspaceFile(path);
    void IArtHost.OpenAsset(string path) => OpenGameAsset(path);

    string? IArtHost.EntitiesPath(string level) => _workspaceAssets.Keys.FirstOrDefault(path =>
        string.Equals(Path.GetFileName(path), level + EntityDocument.FileExtension, StringComparison.OrdinalIgnoreCase));

    // The open document has its edits; another one is read as the workspace has it.
    EntityDocument? IArtHost.EntitiesAt(string path) =>
        _activeAsset.TryGetValue(EditorIds.Entities, out var active) && active == path ? _entitiesPane!.Document
        : _workspaceAssets.TryGetValue(path, out var cached) ? EntityDocument.FromJson(cached.Read())
        : null;
    bool IArtHost.MonochromeArt => IsMacMonoArt;
    void IArtHost.ImportPalette(IEnumerable<ClassicMacRgbColor> colors, bool overrideLegacy) => SetImportedPalette(colors, overrideLegacy);
    void IArtHost.MirrorPaletteEntry(int index, ClassicMacRgbColor before) => MirrorPaletteEntry(index, before);
    void IArtHost.RefreshSpritePalette() => _spritesPane!.ShowPalette();

    private string? AssetsDirectory =>
        _projectFilePath is null ? null : Path.Combine(Path.GetDirectoryName(_projectFilePath)!, "assets");

    string? IEditorHost.ProjectFolder => ProjectFolder;
    string? IEditorHost.AssetsDirectory => AssetsDirectory;
    bool IEditorHost.ReadingWorkspace => _readingWorkspace;
    string IEditorHost.SourceFolder => ProjectSourceFolder;
    string IEditorHost.PlatformId => _platform.Id;
    string IEditorHost.AssetPlatformId => AssetPlatformId;
    string? IEditorHost.AssetPath(string fileName, TextBlock status) => GameAssetPath(fileName, status);
    string IEditorHost.ReadAsset(string path, string paneId) => ReadWorkspaceAsset(path, paneId);
    void IEditorHost.TrackAsset(string path, string paneId, Func<string> read) => TrackWorkspaceAsset(path, paneId, read);
    void IEditorHost.MarkAssetSaved(string path, string paneId, Func<string> read) => MarkAssetSaved(path, paneId, read);
    void IEditorHost.TrackNewAsset(string stem, string extension, string paneId, Func<string> read) =>
        TrackNewAsset(stem, extension, paneId, read);
    bool IEditorHost.ShowWindow(string paneId) => ShowIdeWindow(paneId);
    IReadOnlyList<ClassicMacRgbColor> IEditorHost.PaletteColors => _palettePane?.Colors ?? [];
    string? IEditorHost.Prompt(string title, string label, string value) => PromptForText(title, label, value);
    TileSet IEditorHost.Tiles => _art.Tiles;
    Window IEditorHost.Window => this;
    string? IEditorHost.HardwareId => AssetHardwareId;
    void IEditorHost.RegisterTool(string id, FrameworkElement pane) => RegisterAssetPane(id, pane);
    void IEditorHost.SaveAsset(string name, string extension, ref string? openPath, string document, TextBlock status) =>
        SaveEditorAsset(name, extension, ref openPath, document, status);
    void IEditorHost.RegisterTool(string id, string title, UIElement pane) => WorkspaceTabs.RegisterTool(id, title, pane);
    bool IEditorHost.IsSelected(string paneId) => WorkspaceTabs.SelectedId == paneId;
    bool IEditorHost.IsToolShown(string id) => WorkspaceTabs.IsShown(id);
    void IEditorHost.SetContextToolVisible(string id, bool visible) =>
        WorkspaceTabs.SetToolVisible(id, visible || WorkspaceTabs.IsPinned(id));
    void IEditorHost.SetDocumentEmphasis(string paneId, bool on) => WorkspaceTabs.SetDocumentEmphasis(paneId, on);
    void IEditorHost.ActivateTool(string id) => WorkspaceTabs.ActivateTool(id, byUser: false);
    void IEditorHost.RegisterRibbon(TabItem tab) => RibbonTabs.Items.Add(tab);
    void IEditorHost.SelectRibbon(TabItem? tab)
    {
        if (tab is not null) RibbonTabs.SelectedItem = tab;
        else if (RibbonTabs.SelectedItem is TabItem { Visibility: Visibility.Collapsed }) RibbonTabs.SelectedIndex = 0;
    }
    void IEditorHost.RefreshMusicPaneMenu() => RefreshMusicPaneMenu();
    string? IEditorHost.RepositoryRoot => FindRepositoryRoot();
    string IEditorHost.SoundOutputDevice
    {
        get => _settings.SoundOutputDevice;
        set
        {
            _settings = _settings with { SoundOutputDevice = value };
            PersistSettings();
        }
    }

    void IEditorHost.RefreshDirty() => RefreshWorkspaceDirty();
    void IEditorHost.DetachAsset(string paneId) => DetachWorkspaceAsset(paneId);
    void IEditorHost.RefreshProjectTree() => RefreshProjectTree();
    SpriteDataset? IEditorHost.SpriteArt(string path) => SpriteArt(path);

    private SpriteDataset? SpriteArt(string path) =>
        _art.Datasets.GetValueOrDefault(Path.GetFullPath(path)) ??
        (File.Exists(path) ? SpriteDataset.FromJson(File.ReadAllText(path)) : null);
    void IEditorHost.Show(string paneId) => WorkspaceTabs.SelectedItem = _panes.First(pane => pane.Id == paneId).Tab;

    private FlowPane? _flow;
    private ReviewView? _review;

    private void WireFlowEditor()
    {
        _flow = new FlowPane(this, FlowEditor, FlowStatusText);
        WorkspaceTabs.SelectionChanged += (_, _) =>
        {
            if (ReferenceEquals(WorkspaceTabs.SelectedItem, FlowTab))
            {
                _flow.Load();
            }
        };
    }

    private void GenerateFlow_Click(object sender, RoutedEventArgs e) => _flow?.Generate();

    private void InitializeGameEditors()
    {
        AddPane(new RulesPane(this));
        AddPane(new ScenePane(this));
        AddPane(new TrackPane(this));
        AddPane(_levelPane = new LevelPane(this));
        AddPane(new TechPane(this));
        AddPane(new UnitPane(this));
        AddPane(_charsetPane = new CharsetPane(this));
        AddPane(new MeshPane(this));
        AddPane(new GeneratorPane(this));
        AddPane(new ConfigPane(this, () => _charsetPane!.Document));
        AddPane(new TerrainPane(this));
        AddPane(new SplitScreenPane(this));
        AddPane(new ManualPane(this));
    }

    private void ApplyGameEditorTabs(EditorLayout layout)
    {
        foreach (var pane in _panes)
        {
            pane.LayoutApplied(layout);
            pane.Tab.Visibility = Show(pane.Shows(layout));
        }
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
            if (_panes.FirstOrDefault(pane => pane.Extensions.Any(extension => path.EndsWith(extension, StringComparison.OrdinalIgnoreCase))) is { } owner)
            {
                owner.Open(path);
                return true;
            }

            switch (Path.GetExtension(path).ToLowerInvariant())
            {
                default: return false;
            }
        }
        catch (Exception error) when (!_readingWorkspace && AssetFileError(error))
        {
            StatusText.Text = "Could not open " + Path.GetFileName(path) + ": " + error.Message;
            return true;
        }
    }

    void IEditorHost.ApplyPlatformForSmoke(string platformId) => ApplyPlatform(DesignerPlatforms.For(platformId));

    void IEditorHost.SelectOtherEditorForSmoke(TabItem tab) =>
        WorkspaceTabs.SelectedItem = WorkspaceTabs.Items.First(other => other != tab && other.Visibility == Visibility.Visible);

    internal string? SelfTestSound(string? soundShot = null)
    {
        var original = _platform;
        var originalTab = WorkspaceTabs.SelectedItem;
        _editorsShowAll = true;
        try
        {
            var legacyPlatforms = WithPortableGameModules(
                ["c64", "c64u", "amiga", "apple2", "dos-x86", "cpm-z80", "mac", "atari-st", "msx",
                    "megadrive", "archimedes"]);
            return _soundPane!.SelfTestSound(legacyPlatforms, soundShot);
        }
        finally
        {
            _editorsShowAll = false;
            ApplyPlatform(original);
            WorkspaceTabs.SelectedItem = originalTab;
        }
    }

    internal void SmokePrepareMusicShot(bool tune, int view) => _soundPane!.SmokePrepareMusicShot(tune, view);

    internal bool OpenGameAssetForSmoke(string path) => OpenGameAsset(path);

    /// <summary>Smoke-test check: every platform shows only its own editors and formats.</summary>
    internal string? SelfTestEditors(string dataDirectory)
    {
        var original = _platform;
        var originalTab = WorkspaceTabs.SelectedItem;
        _editorsShowAll = true;
        try
        {
            foreach (var id in WithPortableGameModules(
                ["c64", "c64u", "amiga", "apple2", "atari-st", "archimedes", "dos-x86", "cpm-z80", "mac",
                    "msx", "megadrive"]))
            {
                ApplyPlatform(DesignerPlatforms.For(id));
                var set = EditorLayouts.Capabilities(id);
                if ((_spritesPane!.Tab.Visibility == Visibility.Visible) != set.Sprites || (_tilesPane!.Tab.Visibility == Visibility.Visible) != set.Tiles)
                {
                    return $"{id}: wrong editor tabs visible.";
                }

                if (_spritesPane.Formats.Any(format => format.PlatformId != AssetPlatformId && format.PlatformId != "portable")
                    || _tilesPane!.Formats.Any(format => format.PlatformId != AssetPlatformId && format.PlatformId != "portable"))
                {
                    return $"{id}: formats of another platform are offered.";
                }

                if (set.Sprites && !_spritesPane.Formats.Any() || set.Tiles && !_tilesPane.Formats.Any())
                {
                    return $"{id}: an editor has no formats.";
                }

                if (set.Tiles)
                {
                    WorkspaceTabs.SelectedItem = _tilesPane!.Tab;
                    UpdateLayout();
                    if (!_tilesPane.MapView.IsVisible || _tilesPane.MapView.ActualWidth <= 0)
                    {
                        return $"{id}: the Tiles tab did not lay out its map.";
                    }

                    var before = RenderTileMapPixel(_tilesPane.MapView);
                    _art.Tiles[0].Set(0, 0, (byte)(_art.Tiles[0].Get(0, 0) == 1 ? 0 : 1));
                    _tilesPane.RefreshViews();
                    if (RenderTileMapPixel(_tilesPane.MapView) == before)
                    {
                        return $"{id}: the Tiles tab did not redraw an edited tile.";
                    }

                    var path = Path.Combine(dataDirectory, $"{id}.tiles.json");
                    var map = new TileMap(3, 2);
                    map.Set(2, 1, 1);
                    File.WriteAllText(path, System.Text.Json.JsonSerializer.Serialize(new
                    {
                        Format = _tilesPane.CurrentFormat.Name,
                        Tiles = _art.Tiles.ToJson(),
                        Map = map.ToJson(),
                    }));
                    _tilesPane.Load(path);
                    if (_art.Map.Columns != 3 || _art.Map.Get(2, 1) != 1)
                    {
                        return $"{id}: loading the saved tile map failed.";
                    }
                }
            }

            return null;
        }
        finally
        {
            _editorsShowAll = false;
            ApplyPlatform(original);
            WorkspaceTabs.SelectedItem = originalTab;
        }
    }

    private static int RenderTileMapPixel(TileMapControl view)
    {
        view.UpdateLayout();
        var bitmap = new System.Windows.Media.Imaging.RenderTargetBitmap(
            4, 4, 96, 96, System.Windows.Media.PixelFormats.Pbgra32);
        bitmap.Render(view);
        var pixel = new int[1];
        bitmap.CopyPixels(new Int32Rect(1, 1, 1, 1), pixel, sizeof(int), 0);
        return pixel[0];
    }
}
