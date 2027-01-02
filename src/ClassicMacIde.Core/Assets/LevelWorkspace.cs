namespace ClassicMacIde.Core.Assets;

/// <summary>A level the workspace holds: its document, its file, what that file holds and its own undo history.</summary>
public sealed class OpenLevelFile(string? path, LevelDocument document, string? saved)
{
    /// <summary>Null for a level that has no file yet.</summary>
    public string? Path { get; set; } = path;

    public LevelDocument Document { get; set; } = document;

    /// <summary>The text of the saved level, or null when it was never saved.</summary>
    public string? Saved { get; set; } = saved;

    /// <summary>Complete documents from before each edit.</summary>
    public Stack<string> Undo { get; } = new();

    public Stack<string> Redo { get; } = new();

    public override string ToString() => Document.Name;
}

/// <summary>The levels of one workspace in their order, the files to delete, and what ties their tiles to the art.</summary>
public sealed class LevelWorkspace
{
    private readonly List<OpenLevelFile> _files = [];
    private readonly List<string> _deleted = [];

    public IReadOnlyList<OpenLevelFile> Files => _files;

    /// <summary>The files of removed levels, deleted on the next workspace save.</summary>
    public IReadOnlyList<string> PendingDeletes => _deleted;

    public void Clear()
    {
        _files.Clear();
        _deleted.Clear();
    }

    public void Add(OpenLevelFile level) => _files.Add(level);

    public void SortByOrder() => _files.Sort((left, right) => left.Document.Order.CompareTo(right.Document.Order));

    /// <summary>Takes a level out; its file, when it has one, is deleted on the next save.</summary>
    public void Remove(OpenLevelFile level)
    {
        if (level.Path is { } path) _deleted.Add(path);
        _files.Remove(level);
    }

    /// <summary>Moves a level up or down and renumbers all of them. False when it cannot move there.</summary>
    public bool Move(OpenLevelFile level, int direction)
    {
        var from = _files.IndexOf(level);
        var to = from + direction;
        if (from < 0 || to < 0 || to >= _files.Count) return false;
        (_files[from], _files[to]) = (_files[to], _files[from]);
        for (var i = 0; i < _files.Count; i++) _files[i].Document.Order = i;
        return true;
    }

    /// <summary>
    /// Records an edit of a level, given its text from before. False when nothing changed. A level that was only
    /// shown, such as the sample, joins the workspace with its first change.
    /// </summary>
    public bool Commit(OpenLevelFile level, string before, out bool joined)
    {
        joined = false;
        if (before == level.Document.ToJson()) return false;
        level.Undo.Push(before);
        level.Redo.Clear();
        if (!_files.Contains(level))
        {
            _files.Add(level);
            joined = true;
        }

        return true;
    }

    /// <summary>One step of a level's own undo or redo. False when there is none.</summary>
    public static bool Step(OpenLevelFile level, bool redo)
    {
        var from = redo ? level.Redo : level.Undo;
        var to = redo ? level.Undo : level.Redo;
        if (from.Count == 0) return false;
        to.Push(level.Document.ToJson());
        level.Document = LevelDocument.FromJson(from.Pop());
        return true;
    }

    /// <summary>The levels that draw with a sprite dataset: those naming its file and those naming none.</summary>
    public IEnumerable<OpenLevelFile> UsingArt(string? spritesPath) => _files.Where(item =>
        string.IsNullOrEmpty(item.Document.TileSet) ||
        string.Equals(item.Document.TileSet, Path.GetFileName(spritesPath), StringComparison.OrdinalIgnoreCase));

    /// <summary>The cells of those levels that show an art tile.</summary>
    public int CountTileUsage(string? spritesPath, int art)
    {
        var count = 0;
        foreach (var item in UsingArt(spritesPath))
        {
            var level = item.Document;
            count += level.Cells.Count(id => level.Tiles[id].Art == art);
            count += level.Foreground.Count(id => id < level.Tiles.Count && id != 255 && level.Tiles[id].Art == art);
        }

        return count;
    }

    /// <summary>The art index of every tile of the levels that use a dataset.</summary>
    public Dictionary<OpenLevelFile, int[]> CaptureArt(string? spritesPath) =>
        UsingArt(spritesPath).ToDictionary(item => item, item => item.Document.Tiles.Select(tile => tile.Art).ToArray());

    /// <summary>Puts the art indexes back and leaves cells and objects as they are.</summary>
    public static void RestoreArt(Dictionary<OpenLevelFile, int[]> art)
    {
        foreach (var (item, indexes) in art)
        {
            for (var i = 0; i < Math.Min(item.Document.Tiles.Count, indexes.Length); i++)
                item.Document.Tiles[i] = item.Document.Tiles[i] with { Art = indexes[i] };
        }
    }

    /// <summary>Renumbers the art of the levels that use a dataset, in their own history too.</summary>
    public void RemapArt(string? spritesPath, int[] map)
    {
        foreach (var item in UsingArt(spritesPath))
        {
            item.Document.RemapArt(map);
            // History stores complete documents. Apply the same remapping to earlier tile references.
            RemapHistory(item.Undo);
            RemapHistory(item.Redo);
        }

        void RemapHistory(Stack<string> history)
        {
            var entries = history.Reverse().Select(json =>
            {
                var document = LevelDocument.FromJson(json);
                document.RemapArt(map);
                return document.ToJson();
            }).ToArray();
            history.Clear();
            foreach (var entry in entries) history.Push(entry);
        }
    }

    /// <summary>The levels that differ from their files.</summary>
    /// <param name="pathOf">Where a level is saved, or null when it cannot be.</param>
    public IEnumerable<(string Path, string Contents)> Changes(Func<OpenLevelFile, string?> pathOf)
    {
        foreach (var item in _files)
        {
            var json = item.Document.ToJson();
            if (item.Saved != json && pathOf(item) is { } path) yield return (path, json);
        }
    }

    public void MarkSaved(Func<OpenLevelFile, string?> pathOf)
    {
        foreach (var item in _files)
        {
            item.Path = pathOf(item);
            item.Saved = item.Document.ToJson();
        }

        _deleted.Clear();
    }
}
