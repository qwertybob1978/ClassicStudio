using System.Text;
using ClassicMacIde.Core.Common;
using ClassicMacIde.Core.Platforms;
using ClassicMacIde.Core.Platforms.Source;

namespace ClassicMacIde.Core.Tests.Snapshots;

public sealed class IndependentStarterRawSnapshotTests
{
    [Theory]
    [InlineData("Studio")]
    [InlineData("A \"quoted\" starter with a \\ and a long title")]
    public void IndependentStartersMatchRawRecord(string name)
    {
        var caseName = name == "Studio" ? "starters-default" : "starters-escaped";
        GeneratorRawRecord.Verify(caseName, root => Capture(root, name));
    }

    private static IEnumerable<string> Capture(string root, string name)
    {
        var mac = TargetProfileCatalog.Find("mac-plus-68k")!;
        var files = new Dictionary<string, string>(StringComparer.Ordinal)
        {
            ["c64/text.c"] = SourceTemplates.Commodore64("text-screen", name),
            ["c64/sprite.c"] = SourceTemplates.Commodore64("sprite-game", name),
            ["c64/form.c"] = SourceTemplates.Commodore64("petwin-form", name),
            ["apple2/text.c"] = SourceTemplates.AppleII("text-screen", name),
            ["apple2/hires.c"] = SourceTemplates.AppleII("hires-game", name),
            ["amiga/hello.c"] = SourceTemplates.Amiga("hello-window", name),
            ["amiga/game.c"] = SourceTemplates.Amiga("game-loop", name),
            ["cpm/text.c"] = SourceTemplates.Cpm("text-screen", name),
            ["atari8/text.c"] = ClassicComputers.Atari8Main("text-screen", name),
            ["vic20/text.c"] = ClassicComputers.Vic20Main("text-screen", name),
            ["spectrum/text.c"] = ClassicComputers.SpectrumMain("text-screen", name),
            ["spectrum/form.c"] = ClassicComputers.SpectrumMain("petwin-form", name),
            ["acorn/text.c"] = AcornComputers.MainSource("text-screen", name),
            ["acorn/window.c"] = AcornComputers.MainSource("hello-window", name),
            ["acorn/startup26.s"] = AcornComputers.StartupAssembler(AcornComputers.ArchimedesId),
            ["acorn/startup32.s"] = AcornComputers.StartupAssembler(AcornComputers.RiscPcId),
            ["mac/lvgl.cmake"] = MacLvglForm.CreateCMakeLists(mac, name),
            ["mac/lvgl-fullscreen.cmake"] = MacLvglForm.CreateCMakeLists(mac, name, fullScreen: true),
        };
        foreach (var machine in RetroMachines.All)
        {
            files[$"{machine.PlatformId}/main.c"] = RetroMachines.MainSource(machine, name);
        }

        var source = Path.Combine(root, "src");
        Directory.CreateDirectory(source);
        File.WriteAllText(Path.Combine(source, "retro_gfx_mac.c"), "/* fixture */\n");
        MacProjectSourceWriter.WriteStandaloneGameBuild(source, name);
        files["mac/c.cmake"] = File.ReadAllText(Path.Combine(source, "CMakeLists.txt"));
        File.WriteAllText(Path.Combine(source, "main.cpp"), "int main() { return 0; }\n");
        MacProjectSourceWriter.WriteStandaloneGameBuild(source, name);
        files["mac/cpp.cmake"] = File.ReadAllText(Path.Combine(source, "CMakeLists.txt"));
        MacProjectSourceWriter.EnsureUserSourceFiles(source);
        var userEvents = Path.Combine(source, "user_events.c");
        Assert.Equal(LicenseHeader.Apply(userEvents, MacProjectSourceWriter.DefaultUserEventsSource), File.ReadAllText(userEvents));
        return [.. files.Select(file => GeneratorRawRecord.Bytes(file.Key, Encoding.UTF8.GetBytes(file.Value))),
            .. GeneratorRawRecord.Files(source, "mac/written")];
    }
}
