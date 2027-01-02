using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Platforms;
using ClassicMacIde.Core.Platforms.Dos;
using ClassicMacIde.Core.Platforms.Source;

namespace ClassicMacIde.Core.Tests.Dos;

public sealed class VgaWorkshopPaletteTests
{
    [Fact]
    public void WorkshopVgaPaletteSwapChangesDacColorsWithoutRemappingArt()
    {
        const string profileId = "dos-80386-vga";
        var platform = new DosRetroPlatform();
        var profile = platform.TargetProfiles.Single(profile => profile.Id == profileId);
        var folder = Directory.CreateTempSubdirectory("cms-workshop-vga-").FullName;
        try
        {
            var projectFile = GameWorkspace.CreateProject(platform, "bellroot-caravan+gfx", profile, Path.Combine(folder, "Bellroot.cmideproj"));
            var project = StudioProjectSerializer.Load(projectFile, platform.CreateWidgetRegistry());
            var source = Path.Combine(folder, "src");
            var palettePath = DosRetroPlatform.FindGamePalette(folder, "src", profileId)!;
            var palette = PaletteDocument.FromJson(File.ReadAllText(palettePath));
            var paletteHeader = Path.Combine(source, "dos_palette.h");
            string Art(string name) => File.ReadAllText(Path.Combine(source, name)).ReplaceLineEndings();
            string[] DacRows() => File.ReadLines(paletteHeader).Where(line => line.StartsWith("    {", StringComparison.Ordinal)).ToArray();
            var sprites = Art("expedition_art.h");
            var tiles = Art("expedition_maps.h");
            var rows = DacRows();

            (palette.Colors[2], palette.Colors[6]) = (palette.Colors[6], palette.Colors[2]);
            GameWorkspace.WriteAsset(palettePath, palette.ToJson());
            SavedAssetHeaders.Refresh(folder, "src", "dos-x86", [palettePath], profileId);

            (rows[2], rows[6]) = (rows[6], rows[2]);
            Assert.Equal(rows, DacRows());
            Assert.Equal(sprites, Art("expedition_art.h"));
            Assert.Equal(tiles, Art("expedition_maps.h"));

            File.WriteAllText(paletteHeader, "Stale palette header");
            Assert.Contains("dos_palette.h", platform.WriteGeneratedSources(project, folder));
            Assert.Equal(rows, DacRows());
            Assert.Equal(sprites, Art("expedition_art.h"));
            Assert.Equal(tiles, Art("expedition_maps.h"));
        }
        finally
        {
            Directory.Delete(folder, true);
        }
    }
}
