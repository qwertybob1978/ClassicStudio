using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Platforms;
using ClassicMacIde.Core.Platforms.Source;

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
