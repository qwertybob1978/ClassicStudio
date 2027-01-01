using System.IO;
using System.Windows;
using System.Windows.Input;
using System.Windows.Threading;
using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Common;
using ClassicMacIde.Core.Platforms;
using ClassicMacIde.Core.Platforms.Dos;
using ClassicMacIde.Core.Platforms.Source;
using ICSharpCode.AvalonEdit.Editing;

using static ClassicMacIde.App.PaneControls;

namespace ClassicMacIde.App;

public partial class MainWindow
{
    // Hooks of the editor safety net (EditorSafetyNet).
    internal DockWorkspace DockForSmoke => WorkspaceTabs;
    internal string StatusForSmoke => StatusText.Text;
    internal bool SaveProjectForSmoke() => SaveCurrentProject();
    internal void RefreshDirtyForSmoke() => RefreshWorkspaceDirty();
    internal void WriteRecoveryForSmoke() => WriteAssetRecovery();

    /// <summary>What the workspace would save for an asset it tracks, or null.</summary>
    internal string? AssetTextForSmoke(string path) =>
        _workspaceAssets.TryGetValue(path, out var asset) ? asset.Read()
        : _workspaceSprites.TryGetValue(path, out var sprites) ? sprites.ToJson()
        : _levelFiles.FirstOrDefault(level => string.Equals(level.Path, path, StringComparison.OrdinalIgnoreCase))?.Document.ToJson();

    private sealed record ArtState(string Dataset, string Map, string? MapPath, string? LegacyTiles, object? Levels);
    private sealed record WorkspaceAsset(string Editor, string Saved, Func<string> Read);
    private readonly Dictionary<string, SpriteDataset> _workspaceSprites = new(StringComparer.OrdinalIgnoreCase);
    private readonly Dictionary<string, string> _savedArt = new(StringComparer.OrdinalIgnoreCase);
    private readonly Dictionary<string, WorkspaceAsset> _workspaceAssets = new(StringComparer.OrdinalIgnoreCase);
    private readonly Dictionary<string, string> _activeAsset = new(StringComparer.Ordinal);
    private readonly Stack<ArtState> _artUndo = new();
    private readonly Stack<ArtState> _artRedo = new();
    private DispatcherTimer? _assetRecovery;
    private bool _readingWorkspace;
    private string? _emptyArtBaseline;
    private (string Editor, string Path, string Contents)? _previousAsset;

    // The Tiles editor works on two documents at once: its tile set and, when a .cmmap is open, that map.
    private const string TileMapAsset = EditorIds.Tiles + ".map";

    /// <summary>The map of a .tiles.json set aside while the Tiles editor shows a .cmmap.</summary>
    private string _heldTilesMap = "";

    private string? OpenMapPath => _activeAsset.GetValueOrDefault(TileMapAsset);

    partial void CaptureLevelArtState(ref object? snapshot);
    partial void RestoreLevelArtState(object? snapshot);
    partial void LoadWorkspaceLevels(IEnumerable<string> paths, List<string> errors);
    partial void CollectLevelWrites(Dictionary<string, string> writes);
    partial void MarkWorkspaceLevelsSaved();

    private ArtState CaptureArt()
    {
        object? snapshot = null;
        CaptureLevelArtState(ref snapshot);
        return new(_spriteDataset.ToJson(), _tileMap.ToJson(), OpenMapPath, _legacyTileSet?.ToJson(), snapshot);
    }

    private void RecordArt()
    {
        if (_readingWorkspace) return;
        var state = CaptureArt();
        _artUndo.Push(state);
        _artRedo.Clear();
    }

    private void ClearArtHistory()
    {
        _artUndo.Clear();
        _artRedo.Clear();
    }

    private void UndoArt() => RestoreArt(_artUndo, _artRedo);
    private void RedoArt() => RestoreArt(_artRedo, _artUndo);

    private void RestoreArt(Stack<ArtState> from, Stack<ArtState> to)
    {
        if (from.Count == 0) return;
        to.Push(CaptureArt());
        var state = from.Pop();
        _spriteDataset = SpriteDataset.FromJson(state.Dataset);
        if (_loadedSpritesPath is { } path) _workspaceSprites[path] = _spriteDataset;
        // A step taken while another map was open must not put that map into this one's file.
        if (string.Equals(state.MapPath, OpenMapPath, StringComparison.OrdinalIgnoreCase)) _tileMap = TileMap.FromJson(state.Map);
        _legacyTileSet = state.LegacyTiles is { } legacy ? TileSet.FromJson(legacy) : null;
        _editingSprite = null;
        RestoreLevelArtState(state.Levels);
        RefreshArtEditors();
    }

    private void SetImportedPalette(IEnumerable<ClassicMacRgbColor> colors, bool overrideLegacy = true)
    {
        var incoming = colors.ToArray();
        if (incoming.Length < _spriteDataset.Sprites.Select(sprite => sprite.ColorCount).DefaultIfEmpty(2).Max())
            throw new InvalidDataException("The palette has too few entries for the current artwork.");
        RecordArt();
        _spriteDataset.Palette.Clear();
        _spriteDataset.Palette.AddRange(incoming);
        _spriteDataset.PaletteOverridesLegacy |= overrideLegacy;
        RefreshArtEditors();
    }

    private void RefreshArtEditors()
    {
        BindDatasetSprites();
        if (_paletteModeBox is not null) ApplyPaletteMode();
        BindDatasetTiles();
        RefreshWorkspaceDirty();
    }

    private void RefreshWorkspaceArtAfterLayout()
    {
        if (!_readingWorkspace && _loadedSpritesPath is not null) RefreshArtEditors();
    }

    private string? CurrentDosGamePalette => _platform.Id == DosRetroPlatform.PlatformId &&
        ProjectFolder is { } project && AssetHardwareId is { } hardware
        ? DosRetroPlatform.FindGamePalette(project, ProjectSourceFolder, hardware) : null;

    private IEnumerable<string> WorkspaceAssetPaths()
    {
        if (ProjectFolder is not { } project) return [];
        return new[] { Path.Combine(project, ProjectSourceFolder), Path.Combine(project, GameWorkspace.AssetsFolder) }
            .Where(Directory.Exists)
            .SelectMany(folder => Directory.EnumerateFiles(folder, "*", SearchOption.AllDirectories))
            .Where(GameWorkspace.IsDataFile)
            .Order(StringComparer.OrdinalIgnoreCase)
            .GroupBy(Path.GetFileName, StringComparer.OrdinalIgnoreCase)
            .Select(group => group.FirstOrDefault(path => path.StartsWith(AssetsDirectory + Path.DirectorySeparatorChar,
                StringComparison.OrdinalIgnoreCase)) ?? group.First())
            .ToArray();
    }

    private void LoadWorkspaceAssets()
    {
        _readingWorkspace = true;
        var errors = new List<string>();
        var front = WorkspaceTabs.SelectedItem;
        try
        {
            _workspaceSprites.Clear();
            _savedArt.Clear();
            _workspaceAssets.Clear();
            _activeAsset.Clear();
            _previousAsset = null;
            _loadedSpritesPath = null;
            _dataPane!.Forget();
            _legacyTileSet = null;
            _editingLegacyTiles = false;
            _editingSprite = null;
            _spriteDataset = new SpriteDataset();
            _tileSet = new TileSet(8, 8, 2, 1);
            _tileMap = new TileMap(8, 6);
            _emptyArtBaseline = null;
            ClearArtHistory();
            ApplyTileFormat();
            var paths = WorkspaceAssetPaths().ToArray();
            foreach (var path in paths.Where(p => Path.GetExtension(p).Equals(SpriteDataset.FileExtension, StringComparison.OrdinalIgnoreCase)))
                Load(path, () => LoadSpriteDataset(path));
            var source = Path.Combine(ProjectFolder ?? "", ProjectSourceFolder);
            var primary = _workspaceSprites.Keys.OrderByDescending(path =>
            {
                var stem = Path.GetFileNameWithoutExtension(path);
                return stem == "cast" || File.Exists(Path.Combine(source, stem + "_gfx.h")) ||
                    File.Exists(Path.Combine(source, stem + "_art.h"));
            }).FirstOrDefault();
            if (primary is not null) LoadSpriteDataset(primary);

            foreach (var path in paths.Where(p => !p.EndsWith(SpriteDataset.FileExtension, StringComparison.OrdinalIgnoreCase) &&
                !p.EndsWith(".cmspal", StringComparison.OrdinalIgnoreCase) && !p.EndsWith(".cmlevel", StringComparison.OrdinalIgnoreCase) &&
                !p.EndsWith(".cmmap", StringComparison.OrdinalIgnoreCase)))
                Load(path, () => OpenGameAsset(path));

            if (_dataPane.GameDataPath is { } primaryData) Load(primaryData, () => _dataPane.Open(primaryData));
            var palette = CurrentDosGamePalette;
            if (palette is null && (_spriteDataset.Palette.Count == 0 ||
                !_spriteDataset.PaletteOverridesLegacy && Path.GetFileName(_loadedSpritesPath) == "cast.cmsprites"))
            {
                palette = paths.FirstOrDefault(p => p.EndsWith(".cmspal", StringComparison.OrdinalIgnoreCase));
            }

            if (palette is not null)
            {
                Load(palette, () => OpenPaletteAsset(palette));
                if (_loadedSpritesPath is { } path) _savedArt[path] = _spriteDataset.ToJson();
            }
            if (_loadedSpritesPath is null) _emptyArtBaseline = _spriteDataset.ToJson();
            LoadWorkspaceLevels(paths, errors);
            RefreshArtEditors();
        }
        finally
        {
            _readingWorkspace = false;
            WorkspaceTabs.SelectedItem = front;
        }

        TrackNewTiles();
        foreach (var pane in _panes) pane.WorkspaceLoaded();
        if (errors.Count != 0) StatusText.Text = string.Join(" | ", errors);
        RefreshWorkspaceDirty();
        _assetRecovery ??= new DispatcherTimer(TimeSpan.FromMinutes(1), DispatcherPriority.Background,
            (_, _) => WriteAssetRecovery(), Dispatcher);
        WatchForEdits();

        void Load(string path, Action action)
        {
            try { action(); }
            catch (Exception error) when (AssetFileError(error))
            {
                errors.Add($"{Path.GetFileName(path)}: {error.Message}");
            }
        }
    }

    private string ReadWorkspaceAsset(string path, string editor)
    {
        _previousAsset = _activeAsset.TryGetValue(editor, out var previous) &&
            !string.Equals(previous, path, StringComparison.OrdinalIgnoreCase) && _workspaceAssets.TryGetValue(previous, out var current)
            ? (editor, previous, current.Read()) : null;
        return _workspaceAssets.TryGetValue(path, out var asset) ? asset.Read() : File.ReadAllText(path);
    }

    private void TrackWorkspaceAsset(string path, string editor, Func<string> read)
    {
        if (_previousAsset is { } snapshot && snapshot.Editor == editor && _workspaceAssets.TryGetValue(snapshot.Path, out var previousAsset))
            _workspaceAssets[snapshot.Path] = previousAsset with { Read = () => snapshot.Contents };
        _previousAsset = null;
        var saved = _workspaceAssets.TryGetValue(path, out var previous) ? previous.Saved : read();
        _workspaceAssets[path] = new(editor, saved, read);
        _activeAsset[editor] = path;
    }

    /// <summary>Keeps the unsaved contents of an editor's open asset before the editor shows another document.</summary>
    private void DetachWorkspaceAsset(string editor)
    {
        if (!_activeAsset.Remove(editor, out var path) || !_workspaceAssets.TryGetValue(path, out var asset)) return;
        var contents = asset.Read();
        _workspaceAssets[path] = asset with { Read = () => contents };
    }

    /// <summary>
    /// Tracks a document that has no file yet, so that editing it marks the tab and the workspace save writes it. An
    /// existing file is never taken over: the document gets a numbered name instead.
    /// </summary>
    private void TrackNewAsset(string stem, string extension, string editor, Func<string> read)
    {
        if (_readingWorkspace || _activeAsset.ContainsKey(editor) || AssetsDirectory is not { } directory) return;
        var path = GameWorkspace.AssetPathFor(directory, stem + extension);
        for (var number = 2; File.Exists(path) || _workspaceAssets.ContainsKey(path); number++)
            path = GameWorkspace.AssetPathFor(directory, stem + number + extension);
        _workspaceAssets[path] = new(editor, read(), read);
        _activeAsset[editor] = path;
    }

    /// <summary>After an editor's own Save button: the file now holds the document, and the editor works on it.</summary>
    private void MarkAssetSaved(string path, string editor, Func<string> read)
    {
        if (_activeAsset.TryGetValue(editor, out var active) && !string.Equals(active, path, StringComparison.OrdinalIgnoreCase))
        {
            // A document that never had a file is this one under its new name.
            if (File.Exists(active)) DetachWorkspaceAsset(editor);
            else _workspaceAssets.Remove(active);
        }

        _workspaceAssets[path] = new(editor, read(), read);
        _activeAsset[editor] = path;
        RefreshWorkspaceDirty();
    }

    private Dictionary<string, string> WorkspaceWrites()
    {
        var writes = new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase);
        foreach (var (path, asset) in _workspaceAssets)
        {
            var contents = asset.Read();
            if (contents != asset.Saved) writes[path] = contents;
        }
        foreach (var (path, data) in _workspaceSprites)
        {
            var contents = data.ToJson();
            if (_savedArt.GetValueOrDefault(path) != contents) writes[path] = contents;
        }
        if (_loadedSpritesPath is null && AssetsDirectory is { } assets &&
            (_spriteDataset.Sprites.Count != 0 || _spriteDataset.Palette.Count != 0))
        {
            var contents = _spriteDataset.ToJson();
            if (contents != _emptyArtBaseline) writes[Path.Combine(assets, "sprites", "art.cmsprites")] = contents;
        }
        CollectLevelWrites(writes);
        return writes;
    }

    private bool HasWorkspaceChanges()
    {
        try { return _deletedLevels.Count != 0 || WorkspaceWrites().Count != 0; }
        catch (Exception error) when (AssetFileError(error)) { return true; }
    }

    private bool _watchingForEdits;
    private bool _dirtyRefreshPending;

    /// <summary>
    /// Marks a changed tab as soon as the input that changed it is over, so no editor has to ask for it. The input
    /// manager also sees floating panes and dialogs. Typing in the code editor is left out: it edits no asset.
    /// </summary>
    private void WatchForEdits()
    {
        if (_watchingForEdits) return;
        _watchingForEdits = true;
        ProcessInputEventHandler watch = (_, e) =>
        {
            var routed = e.StagingItem.Input.RoutedEvent;
            if (routed == Mouse.MouseUpEvent || routed == Keyboard.KeyUpEvent && Keyboard.FocusedElement is not TextArea)
                ScheduleDirtyRefresh();
        };
        InputManager.Current.PostProcessInput += watch;
        AddHandler(DragDrop.DropEvent, new DragEventHandler((_, _) => ScheduleDirtyRefresh()), handledEventsToo: true);
        Closed += (_, _) => InputManager.Current.PostProcessInput -= watch;
    }

    private void ScheduleDirtyRefresh()
    {
        if (_dirtyRefreshPending || ProjectFolder is null) return;
        _dirtyRefreshPending = true;
        Dispatcher.BeginInvoke(() =>
        {
            _dirtyRefreshPending = false;
            RefreshWorkspaceDirty();
        }, DispatcherPriority.ContextIdle);
    }

    private void RefreshWorkspaceDirty()
    {
        if (_readingWorkspace) return;
        try
        {
            var writes = WorkspaceWrites();
            var art = writes.Keys.Any(path => path.EndsWith(SpriteDataset.FileExtension, StringComparison.OrdinalIgnoreCase));
            WorkspaceTabs.SetDirty(EditorIds.Sprites, art);
            WorkspaceTabs.SetDirty(EditorIds.Palette, art);
            WorkspaceTabs.SetDirty(EditorIds.Tiles, art || writes.Keys.Any(path => path.EndsWith(".tiles.json", StringComparison.OrdinalIgnoreCase) ||
                path.EndsWith(".cmmap", StringComparison.OrdinalIgnoreCase)));
            WorkspaceTabs.SetDirty(EditorIds.Level, _deletedLevels.Count != 0 || writes.Keys.Any(path => path.EndsWith(".cmlevel", StringComparison.OrdinalIgnoreCase)));
            foreach (var group in _workspaceAssets.GroupBy(asset => asset.Value.Editor))
                if (group.Key is not (EditorIds.Tiles or TileMapAsset)) WorkspaceTabs.SetDirty(group.Key, group.Any(asset => writes.ContainsKey(asset.Key)));
        }
        catch (Exception error) when (AssetFileError(error))
        {
            StatusText.Text = error.Message;
        }
    }

    private string? SaveWorkspaceAssets()
    {
        var writes = WorkspaceWrites();
        if (ProjectFolder is not { } project)
        {
            return null;
        }

        var assetsChanged = writes.Count != 0 || _deletedLevels.Count != 0;
        foreach (var (path, contents) in writes) GameWorkspace.WriteAsset(path, contents);
        foreach (var path in _deletedLevels) File.Delete(path);
        string? warning = null;
        try
        {
            if (_platform.Id == DosRetroPlatform.PlatformId && AssetHardwareId is { } hardware)
            {
                DosRetroPlatform.RefreshGamePalette(project, ProjectSourceFolder, hardware);
            }

            if (assetsChanged)
            {
                WorkshopGameAssets.Refresh(project, ProjectSourceFolder, _platform.Id);
                RidgefallProject.Refresh(project, ProjectSourceFolder);
                ExportWorkspaceHeaders(project, writes.Keys.Concat(_deletedLevels));
            }
        }
        catch (Exception error) when (AssetFileError(error))
        {
            warning = "Assets saved. Header export needs attention. " + error.Message;
        }
        if (!assetsChanged)
        {
            return warning;
        }

        foreach (var (path, contents) in writes)
        {
            if (_workspaceAssets.TryGetValue(path, out var asset)) _workspaceAssets[path] = asset with { Saved = contents };
            if (path.EndsWith(SpriteDataset.FileExtension, StringComparison.OrdinalIgnoreCase))
            {
                _savedArt[path] = contents;
                if (_loadedSpritesPath is null)
                {
                    _loadedSpritesPath = path;
                    _workspaceSprites[path] = _spriteDataset;
                }
            }
        }
        MarkWorkspaceLevelsSaved();
        RefreshWorkspaceDirty();
        RefreshProjectTree();
        if (warning is not null) StatusText.Text = warning;
        return warning;
    }

    partial void ExportWorkspaceHeaders(string project, IEnumerable<string> modified);

    private void WriteAssetRecovery()
    {
        RefreshWorkspaceDirty();
        if (ProjectFolder is not { } project) return;
        try
        {
            foreach (var (path, contents) in WorkspaceWrites())
            {
                var relative = Path.GetRelativePath(project, path);
                if (Path.IsPathRooted(relative) || relative.StartsWith("..", StringComparison.Ordinal)) continue;
                var copy = Path.Combine(project, "build", "asset-recovery", relative);
                Directory.CreateDirectory(Path.GetDirectoryName(copy)!);
                MacProjectSourceWriter.WriteIfChanged(copy, contents);
            }
        }
        catch (Exception error) when (AssetFileError(error))
        {
            StatusText.Text = "Asset recovery: " + error.Message;
        }
    }
}
