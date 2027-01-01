using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Platforms;
using ClassicMacIde.Core.Platforms.Source;

namespace ClassicMacIde.Core.Tests;

public sealed class SavedArtHeaderTests
{
    [Theory]
    [InlineData("watershed-strategy", "watershed", "retro_art.h")]
    [InlineData("flip-fields", "flip", "flip_art.h")]
    [InlineData("sunset-circuit", "race", "retro_art.h")]
    public void SavingASpriteReachesTheArtHeaderOfADosGame(string templateId, string stem, string header)
    {
        var folder = Directory.CreateTempSubdirectory("cms-art-").FullName;
        try
        {
            ExampleGames.Create("dos-x86", templateId + "+gfx", folder, "dos-80386-vga");
            var source = Path.Combine(folder, "src");
            var art = GameWorkspace.FindData(folder, "src", stem + ".cmsprites")!;
            var set = SpriteDataset.FromJson(File.ReadAllText(art));
            var before = File.ReadAllText(Path.Combine(source, header));

            var frame = set.Sprites[0].Frames[0];
            frame.Set(0, 0, (byte)(frame.Get(0, 0) == 1 ? 2 : 1));
            File.WriteAllText(art, set.ToJson());
            var written = ClassicGameAssets.RefreshSaved(folder, "src", "dos-x86", [art]);

            Assert.Equal([header], written);
            Assert.NotEqual(before, File.ReadAllText(Path.Combine(source, header)));
            Assert.Empty(ClassicGameAssets.RefreshSaved(folder, "src", "dos-x86", [art]));
        }
        finally
        {
            Directory.Delete(folder, true);
        }
    }

    [Theory]
    [InlineData("flip-fields", "flip.cmrules", "flip_rules.h")]
    [InlineData("watershed-strategy", "watershed.cmhex", "watershed_map.h")]
    [InlineData("sunset-circuit", "race.cmsound", "game_sound.h")]
    [InlineData("sunset-circuit", "race.cmtrack", "race_track.h")]
    public void SavingAnUneditedDocumentLeavesTheHeaderOfADosGameAsItWas(string templateId, string document, string header)
    {
        var folder = Directory.CreateTempSubdirectory("cms-doc-").FullName;
        try
        {
            ExampleGames.Create("dos-x86", templateId + "+gfx", folder, "dos-80386-vga");
            var path = GameWorkspace.FindData(folder, "src", document)!;
            var generated = Path.Combine(folder, "src", header);
            var before = File.ReadAllText(generated);
            File.WriteAllText(generated, "stale");

            Assert.Equal([header], ClassicGameAssets.RefreshSaved(folder, "src", "dos-x86", [path]));
            Assert.Equal(before.ReplaceLineEndings(), File.ReadAllText(generated).ReplaceLineEndings());
        }
        finally
        {
            Directory.Delete(folder, true);
        }
    }
}
