using ClassicMacIde.Core.Platforms;
using ClassicMacIde.Core.Sound;

namespace ClassicMacIde.Core.Tests;

public sealed class GameSoundDocumentTests
{
    /// <summary>Exporting the sound document of a new project keeps every effect constant the game uses.</summary>
    [Theory]
    [InlineData("sunset-circuit+gfx")]
    [InlineData("orbit-pinball+gfx")]
    [InlineData("cellar-chase+gfx")]
    public void TheSoundDocumentHasTheEffectsOfTheHeader(string templateId)
    {
        var folder = Directory.CreateTempSubdirectory("cms-sound-").FullName;
        try
        {
            ExampleGames.Create("dos-x86", templateId, folder, "dos-80386-vga");
            var header = File.ReadAllText(Path.Combine(folder, "src", GameSoundExporter.FileName));
            var path = Directory.EnumerateFiles(folder, "*.cmsound", SearchOption.AllDirectories).Single();
            var document = SoundProject.FromJson(File.ReadAllText(path));

            Assert.All(GameSoundExporter.Effects(document), effect => Assert.Contains(GameSoundExporter.ConstantName(effect.Name), header));
            Assert.Contains($"#define RETRO_SOUND_SFX_COUNT {GameSoundExporter.Effects(document).Count}", header);
        }
        finally
        {
            Directory.Delete(folder, true);
        }
    }
}
