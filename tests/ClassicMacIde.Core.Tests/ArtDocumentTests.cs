using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Common;

namespace ClassicMacIde.Core.Tests;

public class ArtDocumentTests
{
    private static readonly ClassicMacRgbColor Red = new(255, 0, 0);

    [Fact]
    public void ADatasetReadOnceKeepsItsEditsAndItsNormalisedBaseline()
    {
        var art = new ArtDocument();
        art.LoadDataset("a/hero.cmsprites", () => Dataset("hero"));
        Assert.NotNull(art.Dataset.Sprites[0].Tile);
        Assert.Empty(art.Changes(null));

        art.Dataset.Sprites[0].Frames[0].Set(0, 0, 1);
        art.LoadDataset("a/villain.cmsprites", () => Dataset("villain"));
        Assert.Equal("a/hero.cmsprites", Assert.Single(art.Changes(null)).Path);

        art.LoadDataset("A/HERO.cmsprites", () => throw new InvalidOperationException("read twice"));
        Assert.Equal(1, art.Dataset.Sprites[0].Frames[0].Get(0, 0));
        art.LoadDataset("a/hero.cmsprites", () => throw new InvalidOperationException("read twice"));
        Assert.Same(art.Dataset, art.DatasetNamed("Hero.cmsprites"));

        foreach (var (path, contents) in art.Changes(null).ToArray()) art.MarkSaved(path, contents);
        Assert.Empty(art.Changes(null));
    }

    [Fact]
    public void TheUntitledDatasetIsWrittenOnceItHoldsArtAndAdoptsItsFirstFile()
    {
        var art = new ArtDocument();
        art.CaptureLoadedBaseline(paletteApplied: false);
        Assert.Empty(art.Changes("art.cmsprites"));

        art.UpsertSprite("one", new IndexedBitmap(8, 8, 2), "dos-x86", RetroPalette.Commodore64.Colors);
        var (path, contents) = Assert.Single(art.Changes("art.cmsprites"));
        Assert.Empty(art.Changes(null));

        art.MarkSaved(path, contents);
        Assert.Equal("art.cmsprites", art.LoadedSpritesPath);
        Assert.Same(art.Dataset, art.Datasets["art.cmsprites"]);
        Assert.Empty(art.Changes("art.cmsprites"));
    }

    [Fact]
    public void ASpriteIsReplacedByOneOfTheSameNameAndAnotherShape()
    {
        var art = new ArtDocument();
        var first = art.UpsertSprite("s", new IndexedBitmap(8, 8, 2), "c64", RetroPalette.Commodore64.Colors);
        Assert.Same(first, art.UpsertSprite("s", new IndexedBitmap(8, 8, 2), "c64", RetroPalette.Commodore64.Colors));
        var colours = art.Dataset.Palette.Count;

        art.Dataset.Palette.RemoveRange(2, colours - 2);
        var wider = art.UpsertSprite("s", new IndexedBitmap(16, 16, 4), "c64", RetroPalette.Commodore64.Colors);

        Assert.Same(wider, Assert.Single(art.Dataset.Sprites));
        Assert.Equal(4, art.Dataset.Palette.Count);
    }

    [Fact]
    public void AShortImportedPaletteIsRefusedAndTheOverrideFlagStays()
    {
        var art = new ArtDocument();
        art.LoadDataset("hero.cmsprites", () => Dataset("hero"));
        Assert.Throws<InvalidDataException>(() => art.CheckPaletteSize([Red]));

        art.ReplacePalette([Red, Red], overrideLegacy: true);
        art.ReplacePalette([Red, Red], overrideLegacy: false);

        Assert.True(art.Dataset.PaletteOverridesLegacy);
        Assert.Equal("hero.cmsprites", Assert.Single(art.Changes(null)).Path);
    }

    [Fact]
    public void AShownDefaultPaletteBecomesTheDatasetPaletteOnlyWhenItIsKept()
    {
        var art = new ArtDocument();
        var shown = new List<ClassicMacRgbColor> { new(0, 0, 0), new(9, 9, 9) };

        var (unkept, before) = art.SetPaletteColor(shown, 1, Red, keep: false);
        Assert.Same(shown, unkept);
        Assert.Equal(new ClassicMacRgbColor(9, 9, 9), before);
        Assert.Empty(art.Dataset.Palette);

        var (kept, _) = art.SetPaletteColor(shown, 0, Red, keep: true);
        Assert.Same(art.Dataset.Palette, kept);
        Assert.Equal([Red, Red], art.Dataset.Palette);
        Assert.Equal(Red, art.ArtPalette(null).Colors[0]);
    }

    [Fact]
    public void ProjectPaletteEditsSurviveSwitchingSpriteDatasets()
    {
        const string path = "palette.cmspal";
        var art = new ArtDocument();
        art.LoadDataset("hero.cmsprites", () => Dataset("hero"));
        art.ReplacePalette([new(0, 0, 0), new(255, 255, 255)], overrideLegacy: false);
        var original = new PaletteDocument("dos-x86", "vga", art.Dataset.Palette);
        art.TrackProjectPalette(path, original.ToJson(), original);

        art.RecordHistory(null);
        art.SetPaletteColor(art.Dataset.Palette, 1, Red, keep: true);
        art.MirrorProjectPaletteEntry(path, 1);
        Assert.True(art.Undo(null));
        Assert.Equal(original.ToJson(), art.ProjectPaletteText(path));
        Assert.True(art.Redo(null));

        art.LoadDataset("villain.cmsprites", () => Dataset("villain"));
        art.ReplacePalette([new(0, 0, 0), new(0, 0, 255)], overrideLegacy: false);
        Assert.NotEqual(Red, art.Dataset.Palette[1]);
        var saved = PaletteDocument.FromJson(art.ProjectPaletteText(path));
        Assert.Equal(Red, saved.Colors[1]);
    }

    [Fact]
    public void ProjectedTilesShareTheFramesAndADuplicateOwnsItsPixels()
    {
        var art = new ArtDocument();
        art.LoadDataset("hero.cmsprites", () => Dataset("hero"));
        Assert.True(art.ProjectTiles(out var items));
        Assert.Same(items[0].Frames[0], art.Tiles[0]);
        Assert.False(art.TilesFollowTheFormat);

        art.AddTiles([art.Tiles[0]], RetroPalette.Commodore64.Colors);
        Assert.True(art.ProjectTiles(out items));
        Assert.NotSame(art.Tiles[0], art.Tiles[1]);
        Assert.NotEmpty(art.Dataset.Palette);
    }

    [Fact]
    public void AMapFileSetsTheOwnMapAsideAndGrowsTheSet()
    {
        var art = new ArtDocument();
        art.Reset();
        Assert.False(art.ProjectTiles(out _));
        var tiles = new TileSet(8, 8, 2, 2);
        art.LoadLegacyTiles(tiles, new TileMap(4, 4), edit: true);
        art.Map.Set(0, 0, 1);
        Assert.True(art.ProjectTiles(out _));
        Assert.Same(tiles, art.Tiles);
        var own = art.Map.ToJson();

        var generated = new TileMap(2, 2);
        generated.Set(1, 1, 5);
        art.ShowMap(generated, mapFileShown: false);
        art.ShowMap(generated, mapFileShown: true);

        Assert.Same(tiles, art.LegacyTiles);
        Assert.Equal(6, art.Tiles.Count);
        art.Tiles[1].Set(0, 0, 1);
        Assert.Contains(System.Text.Json.JsonEncodedText.Encode(own).ToString(), art.LegacyTilesText("f", tiles, mapFileShown: true));
        Assert.Contains(System.Text.Json.JsonEncodedText.Encode(own).ToString(), art.NewTilesText("f", mapFileShown: true));
        art.RemapMap([0, 1, 2, 3, 4, 0]);
        Assert.Equal(5, art.Map.Get(1, 1));
    }

    [Fact]
    public void BlankTilesAndMapAreNotWorthAFile()
    {
        var art = new ArtDocument();
        art.Reset();
        Assert.Equal("", art.NewTilesText("f", mapFileShown: false));
        Assert.Equal("", art.NewTilesText(null, mapFileShown: false));

        art.Map.Set(0, 0, 0);
        art.Tiles[0].Set(1, 1, 1);
        Assert.Contains("\"Format\":\"f\"", art.NewTilesText("f", mapFileShown: false));
    }

    [Fact]
    public void RemappingRenumbersOnlyCellsInRange()
    {
        var art = new ArtDocument();
        art.Reset();
        art.Map.Set(0, 0, 1);
        art.Map.Set(1, 0, 7);
        art.RemapMap([1, 0]);

        Assert.Equal(0, art.Map.Get(0, 0));
        Assert.Equal(7, art.Map.Get(1, 0));
        Assert.Equal(1, art.MapCells(7));
    }

    [Fact]
    public void UndoRestoresTheDatasetInItsFileAndOnlyTheMapItWasTakenFrom()
    {
        var art = new ArtDocument();
        art.LoadDataset("hero.cmsprites", () => Dataset("hero"));
        Assert.False(art.Undo(null));
        Assert.False(art.Redo(null));

        art.RecordHistory("maps/A.cmmap");
        art.Dataset.Sprites[0].Frames[0].Set(0, 0, 1);
        art.Map.Set(0, 0, 1);

        Assert.True(art.Undo("maps/b.cmmap"));
        Assert.Equal(0, art.Dataset.Sprites[0].Frames[0].Get(0, 0));
        Assert.Same(art.Dataset, art.Datasets["hero.cmsprites"]);
        Assert.Equal(1, art.Map.Get(0, 0));

        Assert.True(art.Redo("maps/b.cmmap"));
        Assert.Equal(1, art.Dataset.Sprites[0].Frames[0].Get(0, 0));

        art.RecordHistory("maps/a.cmmap");
        art.Map.Set(0, 0, 0);
        Assert.True(art.Undo("maps/A.CMMAP"));
        Assert.Equal(1, art.Map.Get(0, 0));
    }

    [Fact]
    public void ARecordedStepEndsRedoAndAnotherDatasetEndsTheHistory()
    {
        var art = new ArtDocument();
        art.LoadDataset("hero.cmsprites", () => Dataset("hero"));
        art.RecordHistory(null);
        Assert.True(art.Undo(null));
        art.RecordHistory(null);
        Assert.False(art.Redo(null));

        art.LoadDataset("hero.cmsprites", () => Dataset("hero"));
        Assert.True(art.Undo(null));
        art.RecordHistory(null);
        art.LoadDataset("villain.cmsprites", () => Dataset("villain"));
        Assert.False(art.Undo(null));
        Assert.False(art.Redo(null));
    }

    private static string Dataset(string name)
    {
        var dataset = new SpriteDataset { PlatformId = "dos-x86" };
        var sprite = new DatasetSprite(name, 8, 8, "indexed", 2);
        sprite.AddFrame();
        dataset.Sprites.Add(sprite);
        return dataset.ToJson();
    }
}
