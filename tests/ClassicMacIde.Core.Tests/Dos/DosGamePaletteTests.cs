using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Common;
using ClassicMacIde.Core.Platforms;
using ClassicMacIde.Core.Platforms.Dos;
using ClassicMacIde.Core.Platforms.Source;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Tests.Dos;

public sealed class DosGamePaletteTests
{
    private const string Vga = "dos-80386-vga";
    private const string Hires = "dos-80386-vga-hires";
    private const string Backend = "retro_gfx_dos.c";
    private const string Header = "dos_palette.h";
    private const string Asset = "palette.cmspal";
    private const string Include = "#include \"dos_palette.h\"";
    private static readonly DosRetroPlatform Platform = new();

    private static TargetProfile Profile(string id) => Platform.TargetProfiles.Single(profile => profile.Id == id);

    [Theory]
    [InlineData("watershed-strategy+gfx", Vga)]
    [InlineData("flip-fields+gfx", Vga)]
    [InlineData("sunset-circuit+gfx", Hires)]
    public void SeedPreservesAllOriginalDacValues(string template, string profile)
    {
        byte[] original =
        [
            0, 0, 0, 255, 255, 255, 136, 57, 50, 103, 182, 189, 139, 63, 150, 85, 160, 73,
            64, 49, 141, 191, 206, 114, 139, 84, 41, 87, 66, 0, 184, 105, 98, 80, 80, 80,
            120, 120, 120, 148, 224, 137, 120, 105, 196, 159, 159, 159,
        ];
        var files = Platform.CreateProject(template, "Demo", Profile(profile)).SourceFiles;
        var palette = PaletteDocument.FromJson(files[Asset]);
        Assert.Equal("vga", palette.ModeId);
        Assert.Equal(16, palette.Colors.Count);
        Assert.Equal(original.Select(channel => (byte)(channel >> 2)), PaletteCapabilities.ToVgaDacBytes(palette.Colors));
        Assert.Contains(Include, files[Backend], StringComparison.Ordinal);
        Assert.Contains("gfx_rgb[i][0] >> 2", files[Backend], StringComparison.Ordinal);
        var expectedRows = palette.Colors.Select(color =>
            FormattableString.Invariant($"    {{ {color.Red}, {color.Green}, {color.Blue} }}"));
        Assert.Equal(expectedRows, files[Header].Split('\n').Where(line => line.StartsWith("    {", StringComparison.Ordinal))
            .Select(line => line.TrimEnd(',')));
    }

    [Theory]
    [InlineData("flip-fields+gfx", Vga)]
    [InlineData("sunset-circuit+gfx", Hires)]
    public void SavedPaletteRegeneratesForSaveAndBuild(string template, string profile)
    {
        var work = Directory.CreateTempSubdirectory("cms-dos-palette-");
        try
        {
            var projectFile = GameWorkspace.CreateProject(Platform, template, Profile(profile), Path.Combine(work.FullName, "Demo.cmideproj"));
            var palettePath = Path.Combine(work.FullName, "assets", "palettes", Asset);
            var headerPath = Path.Combine(work.FullName, "src", Header);
            var project = StudioProjectSerializer.Load(projectFile, Platform.CreateWidgetRegistry());
            Assert.Equal(palettePath, DosRetroPlatform.FindGamePalette(work.FullName, "src", profile));
            var originalHeader = File.ReadAllText(headerPath);
            var palette = PaletteDocument.FromJson(File.ReadAllText(palettePath));

            palette.Colors[2] = new ClassicMacRgbColor(255, 0, 255);
            GameWorkspace.WriteAsset(palettePath, palette.ToJson());
            Assert.Equal(new[] { Header }, DosRetroPlatform.RefreshGamePalette(work.FullName, "src", profile));
            var savedHeader = File.ReadAllText(headerPath);
            Assert.Equal(originalHeader.Replace("    { 138, 57, 49 }", "    { 255, 0, 255 }", StringComparison.Ordinal), savedHeader);
            Assert.NotEqual(originalHeader, savedHeader);
            Assert.Empty(DosRetroPlatform.RefreshGamePalette(work.FullName, "src", profile));

            palette.Colors[2] = new ClassicMacRgbColor(0, 255, 255);
            GameWorkspace.WriteAsset(palettePath, palette.ToJson());
            Assert.Contains(Header, Platform.WriteGeneratedSources(project, work.FullName));
            Assert.Contains("{ 0, 255, 255 }", File.ReadAllText(headerPath), StringComparison.Ordinal);

            File.Delete(palettePath);
            Assert.Contains(Header, Platform.WriteGeneratedSources(project, work.FullName));
            Assert.Contains("{ 136, 57, 50 }", File.ReadAllText(headerPath), StringComparison.Ordinal);
        }
        finally
        {
            work.Delete(recursive: true);
        }
    }

    [Fact]
    public void CellarChaseLoadsAndSavesVgaColorsWithItsTransparencyKey()
    {
        var work = Directory.CreateTempSubdirectory("cms-dos-maze-palette-");
        try
        {
            GameWorkspace.CreateProject(Platform, "cellar-chase+gfx", Profile(Vga), Path.Combine(work.FullName, "Maze.cmideproj"));
            var palettePath = DosRetroPlatform.FindGamePalette(work.FullName, "src", Vga)!;
            var text = File.ReadAllText(palettePath);
            var palette = PaletteDocument.FromJson(text);
            var sprites = GameWorkspace.FindData(work.FullName, "src", "maze.cmsprites")!;
            var art = new ArtDocument();
            art.LoadDataset(sprites, () => File.ReadAllText(sprites));
            var transparencyKey = art.Dataset.Palette[16];

            var colors = art.PaletteForArtwork(palette.Colors, palette.ModeId);
            art.CheckPaletteSize(colors);
            art.ReplacePalette(colors, overrideLegacy: false);
            Assert.Equal(palette.Colors, art.Dataset.Palette.Take(16));
            Assert.Equal(transparencyKey, art.Dataset.Palette[16]);

            var header = Path.Combine(work.FullName, "src", Header);
            var artHeader = Path.Combine(work.FullName, "src", "maze_art.h");
            var before = File.ReadAllText(artHeader).ReplaceLineEndings();
            art.TrackProjectPalette(palettePath, text, palette);
            art.SetPaletteColor(art.Dataset.Palette, 6, new ClassicMacRgbColor(255, 0, 0), keep: true);
            art.MirrorProjectPaletteEntry(palettePath, 6);
            GameWorkspace.WriteAsset(palettePath, art.ProjectPaletteText(palettePath));
            GameWorkspace.WriteAsset(sprites, art.Dataset.ToJson());
            SavedAssetHeaders.Refresh(work.FullName, "src", "dos-x86", [sprites, palettePath], Vga);

            Assert.Equal(16, PaletteDocument.FromJson(File.ReadAllText(palettePath)).Colors.Count);
            Assert.Contains("{ 255, 0, 0 }", File.ReadAllText(header), StringComparison.Ordinal);
            Assert.Equal(before, File.ReadAllText(artHeader).ReplaceLineEndings());
        }
        finally
        {
            work.Delete(recursive: true);
        }
    }

    [Fact]
    public void ExportingAnImportedPaletteReplacesPendingSliderEdits()
    {
        const string path = "palette.cmspal";
        var original = new PaletteDocument("dos-x86", "vga", RetroPalette.GrayRamp(16).Colors);
        var art = new ArtDocument();
        art.ReplacePalette(original.Colors, overrideLegacy: false);
        art.TrackProjectPalette(path, original.ToJson(), original);

        art.SetPaletteColor(art.Dataset.Palette, 2, new ClassicMacRgbColor(255, 0, 0), keep: true);
        art.MirrorProjectPaletteEntry(path, 2);
        var sliderText = art.ProjectPaletteText(path);
        Assert.NotEqual(original.ToJson(), sliderText);

        art.RecordHistory(null);
        var imported = PaletteCapabilities.FromVgaDacBytes(Enumerable.Repeat((byte)42, 48).ToArray());
        art.ReplacePalette(imported, overrideLegacy: true);
        var exported = new PaletteDocument("dos-x86", "vga", imported);
        var exportedText = exported.ToJson();
        art.RecordProjectPaletteExport(path, exportedText, exported);

        Assert.Equal(exportedText, art.ProjectPaletteText(path));
        Assert.True(art.Undo(null));
        Assert.Equal(sliderText, art.ProjectPaletteText(path));
        Assert.True(art.Redo(null));
        Assert.Equal(exportedText, art.ProjectPaletteText(path));

        var nextColor = new ClassicMacRgbColor(0, 255, 0);
        art.SetPaletteColor(art.Dataset.Palette, 3, nextColor, keep: true);
        art.MirrorProjectPaletteEntry(path, 3);
        var next = PaletteDocument.FromJson(art.ProjectPaletteText(path));
        var expected = PaletteDocument.FromJson(exportedText);
        expected.Colors[3] = nextColor;
        Assert.Equal(expected.Colors, next.Colors);
    }

    [Fact]
    public void ExistingBackendKeepsItsStockTableUntilAPaletteIsAdded()
    {
        const string template = "watershed-strategy+gfx";
        var work = Directory.CreateTempSubdirectory("cms-dos-palette-");
        try
        {
            var source = work.CreateSubdirectory("generated");
            var backend = PortableGameTemplate.ReadSourceFiles(Backend, template)[Backend];
            var backendPath = Path.Combine(source.FullName, Backend);
            File.WriteAllText(backendPath, backend);
            Assert.Empty(DosRetroPlatform.RefreshGamePalette(work.FullName, "generated", Vga));
            Assert.Equal(backend, File.ReadAllText(backendPath));
            Assert.False(File.Exists(Path.Combine(source.FullName, Header)));

            var paletteDir = work.CreateSubdirectory(Path.Combine("assets", "palettes"));
            var palettePath = Path.Combine(paletteDir.FullName, "custom.cmspal");
            var palette = Platform.CreateProject(template, "Demo", Profile(Vga)).SourceFiles[Asset];
            GameWorkspace.WriteAsset(palettePath, palette);
            Assert.Equal(palettePath, DosRetroPlatform.FindGamePalette(work.FullName, "generated", Vga));
            Assert.Equal(new[] { Header, Backend }, DosRetroPlatform.RefreshGamePalette(work.FullName, "generated", Vga));
            Assert.Contains(Include, File.ReadAllText(backendPath), StringComparison.Ordinal);
            Assert.Empty(DosRetroPlatform.RefreshGamePalette(work.FullName, "generated", Vga));
        }
        finally
        {
            work.Delete(recursive: true);
        }
    }

    [Theory]
    [InlineData("watershed-strategy+gfx", "dos-8088-cga-320-palette1")]
    [InlineData("watershed-strategy+gfx", "dos-8088-hercules")]
    [InlineData("mars-conquest+gfx", Vga)]
    [InlineData("hcm+gfx", Vga)]
    public void HardwareAndGameSpecificPalettesKeepTheirExistingPaths(string template, string profile)
    {
        var files = Platform.CreateProject(template, "Demo", Profile(profile)).SourceFiles;
        Assert.DoesNotContain(Asset, files.Keys);
        Assert.DoesNotContain(Header, files.Keys);
        Assert.DoesNotContain(Include, files[Backend], StringComparison.Ordinal);
    }
}
