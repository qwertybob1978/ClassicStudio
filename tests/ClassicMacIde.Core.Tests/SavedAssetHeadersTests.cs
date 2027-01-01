using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Platforms;
using ClassicMacIde.Core.Platforms.Source;
using ClassicMacIde.Core.Sound;

namespace ClassicMacIde.Core.Tests;

public sealed class SavedAssetHeadersTests
{
    [Fact]
    public void AnEditorsSaveReachesTheHeaderItsDocumentIsCompiledFrom()
    {
        InProject("dos-x86", "flip-fields+gfx", "dos-80386-vga", folder =>
        {
            var rules = Asset(folder, "flip.cmrules");
            var header = Path.Combine(folder, "src", "flip_rules.h");
            var before = File.ReadAllText(header);
            var pack = RulesPack.FromJson(File.ReadAllText(rules));
            pack.Name = "edited";
            File.WriteAllText(rules, pack.ToJson());

            SavedAssetHeaders.Refresh(folder, "src", "dos-x86", [rules]);

            Assert.NotEqual(before, File.ReadAllText(header));
        });
    }

    [Theory]
    [InlineData("c64", SidTrackerProject.TemplateId, "c64-pal", "src/song.inc")]
    [InlineData("amiga", ModTrackerProject.TemplateId, "amiga-500", "src/song_data.h")]
    [InlineData("dos-x86", DosTrackerProject.TemplateId, "dos-80386-vga", "src/song_data.c")]
    [InlineData("atari-st", AtariStPanels.TemplateId, "atari-st-mono", "build")]
    [InlineData("mac", MacDesktopApps.TuneDeckId, "mac-plus-68k", "src/songs.r")]
    public void SavingASongReachesTheMusicProgram(string platform, string template, string profile, string output)
    {
        InProject(platform, template, profile, folder =>
        {
            var song = Directory.GetFiles(Path.Combine(folder, "assets", "sound"), "song" + SoundProject.Extension)
                .Concat(Directory.GetFiles(Path.Combine(folder, "assets", "sound"), "*" + SoundProject.Extension)
                    .Order(StringComparer.OrdinalIgnoreCase)).First();
            var target = Path.Combine(folder, output);
            // The ST songs are files on the disk; the other programs compile theirs in.
            string Content() => output != "build" ? File.ReadAllText(target) : string.Concat(
                Directory.GetFiles(target, "*.CTS").Order(StringComparer.Ordinal).Select(f => Convert.ToHexString(File.ReadAllBytes(f))));
            SavedAssetHeaders.Refresh(folder, "src", platform, [song]);
            var before = Content();

            var project = SoundProject.Load(song);
            project.Name = "Edited";
            project.Speed = 11;
            project.Save(song);
            SavedAssetHeaders.Refresh(folder, "src", platform, [song]);

            Assert.NotEqual(before, Content());
        });
    }

    [Theory]
    [InlineData("bbc", "floodplain-signals", "bbc-b")]
    [InlineData("riscpc", "bellroot-caravan", "riscpc-610")]
    [InlineData("c64u", "kiln-circuit+gfx", "c64u-u64")]
    public void SavingExportsAWorkshopGameForTheSameMachineAsABuild(string platform, string template, string profile)
    {
        InProject(platform, template, profile, folder =>
        {
            var source = Path.Combine(folder, "src");
            var before = Directory.GetFiles(source).ToDictionary(file => file, File.ReadAllText);

            SavedAssetHeaders.Refresh(folder, "src", platform,
                Directory.GetFiles(Path.Combine(folder, "assets"), "*", SearchOption.AllDirectories));

            Assert.All(before.Where(file => Path.GetFileName(file.Key).StartsWith("expedition_", StringComparison.Ordinal)),
                file => Assert.Equal(file.Value, File.ReadAllText(file.Key)));
        });
    }

    [Fact]
    public void SavingTheSorcererCharsetReachesItsGlyphHeader()
    {
        InProject("sorcerer", "portable-puzzle", "sorcerer-48k", folder =>
        {
            var glyphs = Asset(folder, "sorcerer_glyphs" + CharsetDocument.FileExtension);
            var header = Path.Combine(folder, "src", "sorcerer_glyphs.h");
            var before = File.ReadAllText(header);
            var charset = CharsetDocument.Load(glyphs);
            charset.Invert(0);
            charset.Save(glyphs);

            SavedAssetHeaders.Refresh(folder, "src", "sorcerer", [glyphs]);

            Assert.NotEqual(before, File.ReadAllText(header));
        });
    }

    [Theory]
    [InlineData("gameboy", "depot-shift+gfx", "gb", "depot.cmdata", "src/depot_data.h")]
    [InlineData("megadrive", MegaDriveSgdk.TemplateId, "megadrive-ntsc", "tune.cmsound", "src/tune.h")]
    public void SavingReachesAGameBoyGameAndAnSgdkProgram(string platform, string template, string profile, string name, string output)
    {
        InProject(platform, template, profile, folder =>
        {
            var asset = Asset(folder, name);
            var target = Path.Combine(folder, output);
            var generated = File.ReadAllText(target);
            File.WriteAllText(target, "stale");

            SavedAssetHeaders.Refresh(folder, "src", platform, [asset]);

            Assert.Equal(generated.ReplaceLineEndings(), File.ReadAllText(target).ReplaceLineEndings());
        });
    }

    [Theory]
    [InlineData("dos-x86", "depot-shift+gfx", "dos-8088-hercules", "depot_herc.cmsprites", "mono_art.h")]
    [InlineData("c64", "crater-duel+gfx", "c64-pal", "crater.cmsprites", "crater_art.h")]
    [InlineData("c64", "ford-and-ridge+gfx", "c64-pal", "ford_willow.cmhex", "ford_maps.h")]
    [InlineData("dos-x86", "lantern-reach+gfx", "dos-80386-vga", "controls.cmcfg", "cfg_controls.c")]
    public void SavingReachesTheGamesWithExportersOfTheirOwn(string platform, string template, string profile, string name, string output)
    {
        InProject(platform, template, profile, folder =>
        {
            var asset = Asset(folder, name);
            var target = Path.Combine(folder, "src", output);
            var generated = File.ReadAllText(target);
            File.WriteAllText(target, "stale");

            SavedAssetHeaders.Refresh(folder, "src", platform, [asset]);

            Assert.Equal(generated.ReplaceLineEndings(), File.ReadAllText(target).ReplaceLineEndings());
        });
    }

    [Fact]
    public void AnExportedVgaPaletteReachesTheHeaderWithoutProjectAssetWrites()
    {
        const string platform = "dos-x86";
        const string profile = "dos-80386-vga";
        InProject(platform, "cellar-chase+gfx", profile, folder =>
        {
            var palettePath = Asset(folder, "palette.cmspal");
            var header = Path.Combine(folder, "src", "dos_palette.h");
            var before = File.ReadAllText(header);
            var colors = PaletteCapabilities.FromVgaDacBytes(Enumerable.Repeat((byte)63, 48).ToArray());
            GameWorkspace.WriteAsset(palettePath, new PaletteDocument(platform, "vga", colors).ToJson());

            var exports = new PendingAssetHeaderExports();
            exports.Refresh(folder, "src", platform, [palettePath], profile);
            exports.Refresh(folder, "src", platform, [], profile);

            var after = File.ReadAllText(header);
            Assert.NotEqual(before, after);
            Assert.Equal(16, after.Split('\n').Count(line => line.Contains("{ 255, 255, 255 }", StringComparison.Ordinal)));
        });
    }

    [Fact]
    public void SavingWorkshopSoundLeavesHandEditedControlsSourceIntact()
    {
        InProject("dos-x86", "bellroot-caravan+gfx", "dos-80386-vga", folder =>
        {
            var controlsSource = Path.Combine(folder, "src", "cfg_controls.c");
            var soundHeader = Path.Combine(folder, "src", GameSoundExporter.FileName);
            var projectPalette = Path.Combine(folder, "src", "dos_palette.h");
            var editedSource = File.ReadAllText(controlsSource) + "\r\n/* User's controls change. */\r\n";
            File.WriteAllText(controlsSource, editedSource);
            File.WriteAllText(projectPalette, "Custom palette header");
            File.WriteAllText(soundHeader, "Stale sound header");

            SavedAssetHeaders.Refresh(folder, "src", "dos-x86", [Asset(folder, "bellroot.cmsound")], "dos-80386-vga");

            Assert.Equal(editedSource, File.ReadAllText(controlsSource));
            Assert.Equal("Custom palette header", File.ReadAllText(projectPalette));
            Assert.NotEqual("Stale sound header", File.ReadAllText(soundHeader));
        });
    }

    private static string Asset(string folder, string name) => GameWorkspace.FindData(folder, "src", name)!;

    private static void InProject(string platform, string template, string profile, Action<string> test)
    {
        var folder = Directory.CreateTempSubdirectory("cms-saved-").FullName;
        try
        {
            ExampleGames.Create(platform, template, folder, profile);
            test(folder);
        }
        finally
        {
            Directory.Delete(folder, true);
        }
    }
}
