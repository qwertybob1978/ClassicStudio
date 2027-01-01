using System.IO;
using System.Windows;
using System.Windows.Input;
using System.Windows.Threading;
using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Common;
using ClassicMacIde.Core.Sound;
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
        : _art.Datasets.TryGetValue(path, out var sprites) ? sprites.ToJson()
        : _art.Levels.Files.FirstOrDefault(level => string.Equals(level.Path, path, StringComparison.OrdinalIgnoreCase))?.Document.ToJson();

    private sealed record WorkspaceAsset(string Editor, string Saved, Func<string> Read);
    private readonly ArtDocument _art = new();
    private readonly Dictionary<string, WorkspaceAsset> _workspaceAssets = new(StringComparer.OrdinalIgnoreCase);
    private readonly Dictionary<string, string> _activeAsset = new(StringComparer.Ordinal);
    private DispatcherTimer? _assetRecovery;
    private bool _readingWorkspace;
    private (string Editor, string Path, string Contents)? _previousAsset;

    // The Tiles editor works on two documents at once: its tile set and, when a .cmmap is open, that map.
    private const string TileMapAsset = TilesPane.MapAsset;

    private string? OpenMapPath => _activeAsset.GetValueOrDefault(TileMapAsset);

    private void RecordArt()
    {
        if (!_readingWorkspace) _art.RecordHistory(OpenMapPath);
    }

    private void UndoArt()
    {
        if (_art.Undo(OpenMapPath)) ShowRestoredArt();
    }

    private void RedoArt()
    {
        if (_art.Redo(OpenMapPath)) ShowRestoredArt();
    }

    private void ShowRestoredArt()
    {
        _spritesPane?.ForgetEditing();
        RefreshArtEditors();
    }

    // The entries of the sprite palette edited since the project's palette file was taken along, with their old colours.
    private readonly Dictionary<int, ClassicMacRgbColor> _mirroredEntries = [];

    /// <summary>
    /// Some games build their colours from the project's .cmspal. An edited entry is saved there too, when
    /// that file holds the same number of colours as the artwork; another size is another palette (Ridgefall's terrain).
    /// </summary>
    private void MirrorPaletteEntry(int index, ClassicMacRgbColor before)
    {
        if ((CurrentDosGamePalette ?? EditorAssetFiles(PaletteDocument.FileExtension).Order(StringComparer.OrdinalIgnoreCase).FirstOrDefault()) is not { } path)
            return;
        if (_workspaceAssets.ContainsKey(path))
        {
            _mirroredEntries.TryAdd(index, before);
            return;
        }

        var saved = File.ReadAllText(path);
        PaletteDocument original;
        try { original = PaletteDocument.FromJson(saved); }
        catch (InvalidDataException) { return; }
        if (original.Colors.Count != _art.Dataset.Palette.Count) return;
        _mirroredEntries.Clear();
        _mirroredEntries[index] = before;
        _workspaceAssets[path] = new(EditorIds.Palette, saved, () =>
        {
            var colors = original.Colors.ToArray();
            foreach (var (entry, old) in _mirroredEntries)
                if (entry < _art.Dataset.Palette.Count && _art.Dataset.Palette[entry] != old) colors[entry] = _art.Dataset.Palette[entry];
            return colors.SequenceEqual(original.Colors)
                ? saved
                : new PaletteDocument(original.PlatformId, original.ModeId, colors).ToJson();
        });
    }

    private void SetImportedPalette(IEnumerable<ClassicMacRgbColor> colors, bool overrideLegacy = true)
    {
        var incoming = colors.ToArray();
        _art.CheckPaletteSize(incoming);
        RecordArt();
        _art.ReplacePalette(incoming, overrideLegacy);
        RefreshArtEditors();
    }

    private void RefreshArtEditors()
    {
        _spritesPane?.BindDataset();
        _palettePane?.ApplyMode();
        _tilesPane?.BindDataset();
        RefreshWorkspaceDirty();
    }

    private void RefreshWorkspaceArtAfterLayout()
    {
        if (!_readingWorkspace && _art.LoadedSpritesPath is not null) RefreshArtEditors();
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
            _art.Reset();
            _workspaceAssets.Clear();
            _activeAsset.Clear();
            _previousAsset = null;
            _dataPane!.Forget();
            _spritesPane!.ForgetEditing();
            _tilesPane!.ApplyTileFormat();
            var paths = WorkspaceAssetPaths().ToArray();
            foreach (var path in paths.Where(p => Path.GetExtension(p).Equals(SpriteDataset.FileExtension, StringComparison.OrdinalIgnoreCase)))
                Load(path, () => _spritesPane.LoadDataset(path));
            var source = Path.Combine(ProjectFolder ?? "", ProjectSourceFolder);
            var primary = _art.Datasets.Keys.OrderByDescending(path =>
            {
                var stem = Path.GetFileNameWithoutExtension(path);
                return stem == "cast" || File.Exists(Path.Combine(source, stem + "_gfx.h")) ||
                    File.Exists(Path.Combine(source, stem + "_art.h"));
            }).FirstOrDefault();
            if (primary is not null) _spritesPane.LoadDataset(primary);

            foreach (var path in paths.Where(p => !p.EndsWith(SpriteDataset.FileExtension, StringComparison.OrdinalIgnoreCase) &&
                !p.EndsWith(".cmspal", StringComparison.OrdinalIgnoreCase) && !p.EndsWith(".cmlevel", StringComparison.OrdinalIgnoreCase) &&
                !p.EndsWith(".cmmap", StringComparison.OrdinalIgnoreCase)))
                Load(path, () => OpenGameAsset(path));

            if (_dataPane.GameDataPath is { } primaryData) Load(primaryData, () => _dataPane.Open(primaryData));
            var palette = CurrentDosGamePalette;
            if (palette is null && (_art.Dataset.Palette.Count == 0 ||
                !_art.Dataset.PaletteOverridesLegacy && Path.GetFileName(_art.LoadedSpritesPath) == "cast.cmsprites"))
            {
                palette = paths.FirstOrDefault(p => p.EndsWith(".cmspal", StringComparison.OrdinalIgnoreCase));
            }

            if (palette is not null) Load(palette, () => _palettePane!.Open(palette));
            _art.CaptureLoadedBaseline(paletteApplied: palette is not null);
            LoadWorkspaceLevels(paths, errors);
            RefreshArtEditors();
        }
        finally
        {
            _readingWorkspace = false;
            WorkspaceTabs.SelectedItem = front;
        }

        _tilesPane!.TrackNewTiles();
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
        var untitled = AssetsDirectory is { } assets ? Path.Combine(assets, "sprites", "art.cmsprites") : null;
        foreach (var (path, contents) in _art.Changes(untitled))
        {
            writes[path] = contents;
        }
        foreach (var (path, contents) in _art.Levels.Changes(LevelPath))
        {
            writes[path] = contents;
        }

        return writes;
    }

    private bool HasWorkspaceChanges()
    {
        try { return _art.Levels.PendingDeletes.Count != 0 || WorkspaceWrites().Count != 0; }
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
            WorkspaceTabs.SetDirty(EditorIds.Level, _art.Levels.PendingDeletes.Count != 0 || writes.Keys.Any(path => path.EndsWith(".cmlevel", StringComparison.OrdinalIgnoreCase)));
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

        var assetsChanged = writes.Count != 0 || _art.Levels.PendingDeletes.Count != 0;
        foreach (var (path, contents) in writes) GameWorkspace.WriteAsset(path, contents);
        foreach (var path in _art.Levels.PendingDeletes) File.Delete(path);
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
                ExportWorkspaceHeaders(project, writes.Keys.Concat(_art.Levels.PendingDeletes));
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
            if (path.EndsWith(SpriteDataset.FileExtension, StringComparison.OrdinalIgnoreCase)) _art.MarkSaved(path, contents);
        }
        _art.Levels.MarkSaved(LevelPath);
        RefreshWorkspaceDirty();
        RefreshProjectTree();
        if (warning is not null) StatusText.Text = warning;
        return warning;
    }

    private void ExportWorkspaceHeaders(string project, IEnumerable<string> modified)
    {
        if (modified.Any(path => DosTrackerProject.IsFontAsset(project, path)))
        {
            DosTrackerProject.Refresh(project, ProjectSourceFolder, _platform.Id);
        }

        MarsProjectAssets.RefreshSaved(project, ProjectSourceFolder, modified);
        LevelProjectAssets.Refresh(project, ProjectSourceFolder, _platform.Id);
        ClassicMacIde.Core.Platforms.Source.SplitScreenProject.Refresh(project, ProjectSourceFolder);
        // Atari 8-bit, Spectrum and VIC-20: art, tables, rules, map, sound and track; art outside the machine's limits is reported.
        ClassicMacIde.Core.Platforms.Source.ClassicGameAssets.Refresh(project, ProjectSourceFolder, _platform.Id);
        ClassicMacIde.Core.Platforms.Source.ClassicGameAssets.RefreshSaved(project, ProjectSourceFolder, _platform.Id, modified);
        ClassicMacIde.Core.Platforms.Source.PlainDataHeaders.Refresh(project, ProjectSourceFolder, modified);
    }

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

    private bool IsWorkspaceFile(string path) => ProjectFolder is { } project &&
        Path.GetFullPath(path).StartsWith(Path.GetFullPath(project) + Path.DirectorySeparatorChar, StringComparison.OrdinalIgnoreCase);

    private void LoadWorkspaceLevels(IEnumerable<string> paths, List<string> errors)
    {
        _art.Levels.Clear();
        foreach (var path in paths.Where(p => p.EndsWith(LevelDocument.FileExtension, StringComparison.OrdinalIgnoreCase)))
        {
            try
            {
                var doc = LevelDocument.Load(path);
                var faults = doc.Validate(checkReachability: false);
                if (faults.Count != 0) throw new InvalidDataException(string.Join(" ", faults));
                _art.Levels.Add(new(path, doc, doc.ToJson()));
            }
            catch (Exception error) when (AssetFileError(error)) { errors.Add($"{Path.GetFileName(path)}: {error.Message}"); }
        }
        _art.Levels.SortByOrder();
        _levelPane?.ShowLevels();
    }

    private string? LevelPath(OpenLevelFile item)
    {
        if (item.Path is { } path && IsWorkspaceFile(path)) return path;
        return AssetsDirectory is { } assets ? Path.Combine(assets, "levels", item.Document.Name + LevelDocument.FileExtension) : null;
    }
}
