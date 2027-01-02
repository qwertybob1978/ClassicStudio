using ClassicMacIde.Core.Assets;

namespace ClassicMacIde.Core.Tests;

public class LevelWorkspaceTests
{
    [Fact]
    public void ALevelJoinsWithItsFirstChangeAndStepsThroughItsOwnHistory()
    {
        var levels = new LevelWorkspace();
        var level = new OpenLevelFile(null, LevelDocument.Sample(), null);
        Assert.False(levels.Commit(level, level.Document.ToJson(), out _));
        Assert.Empty(levels.Files);

        var before = level.Document.ToJson();
        level.Document.Cells[0] = 1;
        Assert.True(levels.Commit(level, before, out var joined));
        Assert.True(joined);
        Assert.Same(level, Assert.Single(levels.Files));

        Assert.True(LevelWorkspace.Step(level, redo: false));
        Assert.Equal(0, level.Document.Cells[0]);
        Assert.False(LevelWorkspace.Step(level, redo: false));
        Assert.True(LevelWorkspace.Step(level, redo: true));
        Assert.Equal(1, level.Document.Cells[0]);
    }

    [Fact]
    public void ArtReferencesFollowTheLevelsOfADatasetThroughTheirHistory()
    {
        var levels = new LevelWorkspace();
        var named = Level("one", "Hero.cmsprites");
        var unnamed = Level("two", "");
        var other = Level("three", "other.cmsprites");
        foreach (var level in new[] { named, unnamed, other }) levels.Add(level);
        named.Document.Foreground = Enumerable.Repeat(byte.MaxValue, named.Document.Cells.Length).ToArray();
        named.Undo.Push(named.Document.ToJson());
        var art = levels.CaptureArt("a/hero.cmsprites");

        Assert.Equal([named, unnamed], levels.UsingArt("a/hero.cmsprites"));
        Assert.Equal(2 * named.Document.Cells.Length, levels.CountTileUsage("a/hero.cmsprites", 0));
        levels.RemapArt("a/hero.cmsprites", [1, 0]);

        Assert.Equal(1, named.Document.Tiles[0].Art);
        Assert.Equal(1, LevelDocument.FromJson(named.Undo.Peek()).Tiles[0].Art);
        Assert.Equal(0, other.Document.Tiles[0].Art);

        named.Document.Cells[3] = 1;
        LevelWorkspace.RestoreArt(art);
        Assert.Equal(0, named.Document.Tiles[0].Art);
        Assert.Equal(1, named.Document.Cells[3]);
    }

    [Fact]
    public void MovedRemovedAndSavedLevelsAreTracked()
    {
        var levels = new LevelWorkspace();
        var first = new OpenLevelFile("one.cmlevel", LevelDocument.Sample(), null);
        var second = Level("two", "");
        levels.Add(first);
        levels.Add(second);

        Assert.False(levels.Move(first, -1));
        Assert.True(levels.Move(second, -1));
        Assert.Equal(1, first.Document.Order);
        levels.SortByOrder();
        Assert.Equal([second, first], levels.Files);

        Assert.Equal(2, levels.Changes(level => level.Path ?? level.Document.Name).Count());
        levels.Remove(first);
        Assert.Equal("one.cmlevel", Assert.Single(levels.PendingDeletes));

        levels.MarkSaved(level => level.Path ?? level.Document.Name);
        Assert.Empty(levels.PendingDeletes);
        Assert.Empty(levels.Changes(level => level.Path));
        Assert.Equal("two", second.Path);
    }

    private static OpenLevelFile Level(string name, string tileSet)
    {
        var document = LevelDocument.Sample();
        document.Name = name;
        document.TileSet = tileSet;
        document.Tiles = [new("floor", 0, 0), new("wall", 1, 1)];
        return new(null, document, null);
    }
}
