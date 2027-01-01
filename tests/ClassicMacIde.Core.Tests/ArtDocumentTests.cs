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
        Assert.True(art.LoadDataset("a/hero.cmsprites", () => Dataset("hero")));
        Assert.NotNull(art.Dataset.Sprites[0].Tile);
        Assert.Empty(art.Changes(null));

        art.Dataset.Sprites[0].Frames[0].Set(0, 0, 1);
        Assert.True(art.LoadDataset("a/villain.cmsprites", () => Dataset("villain")));
        Assert.Equal("a/hero.cmsprites", Assert.Single(art.Changes(null)).Path);

        Assert.True(art.LoadDataset("A/HERO.cmsprites", () => throw new InvalidOperationException("read twice")));
        Assert.Equal(1, art.Dataset.Sprites[0].Frames[0].Get(0, 0));
        Assert.False(art.LoadDataset("a/hero.cmsprites", () => throw new InvalidOperationException("read twice")));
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

    private static string Dataset(string name)
    {
        var dataset = new SpriteDataset { PlatformId = "dos-x86" };
        var sprite = new DatasetSprite(name, 8, 8, "indexed", 2);
        sprite.AddFrame();
        dataset.Sprites.Add(sprite);
        return dataset.ToJson();
    }
}
