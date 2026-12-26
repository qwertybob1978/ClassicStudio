using ClassicMacIde.Core;
using ClassicMacIde.Core.Platforms;
using ClassicMacIde.Core.Platforms.Dos;

namespace ClassicMacIde.Core.Tests;

public sealed class DosRetroPlatformTests : IDisposable
{
    private readonly string _dir = Path.Combine(Path.GetTempPath(), "cms-dos-" + Guid.NewGuid().ToString("N"));

    public DosRetroPlatformTests() => Directory.CreateDirectory(_dir);

    public void Dispose() => Directory.Delete(_dir, recursive: true);

    [Fact]
    public void CatalogRegistersAllPlatformsAndTheWizardCanWalkTheDosPath()
    {
        var catalog = RetroPlatformCatalog.CreateDefault();
        Assert.Equal(["mac", "dos-x86", "dos-desktop", "amiga", "amiga-desktop", "c64", "c64u", "apple2", "cpm-z80", "atari8", "zx-spectrum", "vic20", "atari-st", "archimedes", "riscpc", "msx", "nes", "megadrive", "gameboy", "sms", "gamegear", "lynx", "pet", "plus4", "oric", "bbc", "cpc", "sorcerer", "trs80", "osborne1"], catalog.All.Select(platform => platform.Id).ToArray());

        var wizard = new NewProjectWizardModel(catalog);
        wizard.SelectPlatform("dos-x86");
        wizard.SelectVersion("dos-8088");
        wizard.SelectHardware("dos-8088-hercules");
        wizard.SelectSoftwareType(RetroSoftwareType.Desktop);
        wizard.SelectTemplate("hello");

        var selection = wizard.GetSelection();
        Assert.Equal("FreeRTOS", selection.Platform.KernelLayer);
        Assert.True(selection.Hardware.CanBuildAndRun);
    }

    [Fact]
    public void ProjectsKnowTheirPlatformThroughTheProfileAndOldFilesStayMac()
    {
        var dos = new DosRetroPlatform();
        var output = dos.CreateProject("hello", "HelloDos", dos.TargetProfiles[0]);
        Assert.Equal("dos-x86", output.Project.PlatformId);

        var json = ClassicMacProjectSerializer.Serialize(output.Project);
        var reloaded = ClassicMacProjectSerializer.Deserialize(json, dos.CreateWidgetRegistry());
        Assert.Equal("dos-x86", reloaded.PlatformId);
        Assert.Equal(2, reloaded.Controls.Count);

        // A file without platformId (the x86Studio format) takes its platform from the profile.
        var legacy = json.Replace("\"platformId\": \"dos-x86\",", string.Empty, StringComparison.Ordinal);
        Assert.DoesNotContain("platformId", legacy, StringComparison.Ordinal);
        Assert.Equal("dos-x86", ClassicMacProjectSerializer.Deserialize(legacy, dos.CreateWidgetRegistry()).PlatformId);

        // A mismatch is refused.
        var wrong = json.Replace("\"platformId\": \"dos-x86\"", "\"platformId\": \"mac\"", StringComparison.Ordinal);
        Assert.Throws<InvalidDataException>(() =>
            ClassicMacProjectSerializer.Deserialize(wrong, dos.CreateWidgetRegistry()));
    }

    [Fact]
    public void FullScreenDosFormsFillTheDisplayAndRejectWindowDecorations()
    {
        var profile = new DosRetroPlatform().TargetProfiles[0];
        Assert.True(profile.IsFullScreen);
        var form = new MacFormProperties();
        Assert.Equal(profile.ScreenWidth, form.GetClientWidth(profile));
        Assert.Throws<ArgumentException>(() => form.ValidateFor(profile)); // default form has a title bar
        new MacFormProperties { ShowTitleBar = false, Movable = false }.ValidateFor(profile);
    }

    [Fact]
    public void WritesGeneratedSourcesAndKeepsTheUsersEventsFile()
    {
        var dos = new DosRetroPlatform();
        var project = dos.CreateProject("hello", "HelloDos", dos.TargetProfiles[0]).Project;

        var first = dos.WriteGeneratedSources(project, _dir);
        File.WriteAllText(Path.Combine(_dir, "generated", "user_events.c"), "/* mine */");
        var second = dos.WriteGeneratedSources(project, _dir);

        Assert.Contains("gui_task.c", first);
        Assert.Contains("user_events.c", first);
        Assert.Empty(second);
        Assert.Equal("/* mine */", File.ReadAllText(Path.Combine(_dir, "generated", "user_events.c")));
        Assert.Contains("OnGoClick", File.ReadAllText(Path.Combine(_dir, "generated", "user_events.h")));
    }

    [Fact]
    public void MacPlatformWritesThroughTheSameInterface()
    {
        var mac = DesignerPlatforms.For("mac");
        var project = mac.CreateProject("counter", "Counter", mac.TargetProfiles[0]).Project;

        var written = mac.WriteGeneratedSources(project, _dir);

        Assert.Contains("designer_form.c", written);
        Assert.True(File.Exists(Path.Combine(_dir, "src", "designer_form.c")));
        Assert.Empty(mac.WriteGeneratedSources(project, _dir));
    }

    [Fact]
    public void PeekPlatformIdReadsFileOrProfile()
    {
        Assert.Equal("dos-x86", ClassicMacProjectSerializer.PeekPlatformId("{\"platformId\":\"dos-x86\"}"));
        Assert.Equal("dos-x86", ClassicMacProjectSerializer.PeekPlatformId("{\"targetProfileId\":\"dos-8088-hercules\"}"));
        Assert.Equal("mac", ClassicMacProjectSerializer.PeekPlatformId("{\"targetProfileId\":\"mac-se-68k\"}"));
        Assert.Equal("mac", ClassicMacProjectSerializer.PeekPlatformId("{}"));
    }

    [Fact]
    public void TheCompaqPanelOffersGamesWithNativeOneBitArt()
    {
        var platform = DesignerPlatforms.For("dos-x86");
        var version = platform.Versions.Single(item => item.Hardware.Any(hardware => hardware.Id == "dos-80386-compaq"));
        var hardware = version.Hardware.Single(item => item.Id == "dos-80386-compaq");
        var games = platform.GetTemplates(version, hardware, RetroSoftwareType.Game).Select(item => item.Id).ToList();
        Assert.Contains("depot-shift+gfx", games);
        Assert.DoesNotContain("mars-conquest+gfx", games);
        Assert.Empty(platform.GetTemplates(version, hardware, RetroSoftwareType.Desktop));
        var profile = platform.TargetProfiles.Single(item => item.Id == "dos-80386-compaq");
        var project = platform.CreateProject("depot-shift+gfx", "Depot", profile);
        Assert.Contains("RETRO_COMPAQ", project.SourceFiles["retro_gfx_dos.c"]);
    }

    /// <summary>Compiles every Compaq edition; passes without doing anything when Open Watcom is not installed.</summary>
    [Fact]
    public void EveryCompaqGameBuilds()
    {
        if (!File.Exists(Path.Combine(Link.LinkTestTools.Watcom, "binnt64", "wcl.exe"))) return;
        var platform = DesignerPlatforms.For("dos-x86");
        var version = platform.Versions.Single(item => item.Hardware.Any(hardware => hardware.Id == "dos-80386-compaq"));
        var hardware = version.Hardware.Single(item => item.Id == "dos-80386-compaq");
        var failed = new List<string>();
        foreach (var template in platform.GetTemplates(version, hardware, RetroSoftwareType.Game).Where(item => !item.Id.StartsWith(ClassicMacIde.Core.Platforms.Source.LinkEditions.Prefix, StringComparison.Ordinal)))
        {
            var folder = Link.LinkTestTools.CreateProject("dos-x86", template.Id, hardware.Id);
            try { Link.LinkTestTools.BuildDos(folder, "dos-compaq"); }
            catch (Exception error) { failed.Add(template.Id + ": " + string.Join(" | ", error.Message.Split('\n').Where(line => line.Contains("Error", StringComparison.Ordinal)).Take(3))); }
        }
        Assert.True(failed.Count == 0, string.Join("\n", failed));
    }
}
