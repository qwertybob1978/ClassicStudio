using ClassicMacIde.Core.Platforms;
using ClassicMacIde.Core.Platforms.Source;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Tests.Link;

/// <summary>The two-machine templates, their editors and the cslink host test.</summary>
public sealed class LinkProjectTests
{
    [Theory]
    [InlineData("dos-x86", "dos-8088-hercules", "mars-conquest+gfx")]
    [InlineData("c64", "c64-pal", "pong-duel+gfx")]
    [InlineData("apple2", "apple-iie", "flip-fields")]
    [InlineData("amiga", "amiga-1200", "kiln-circuit+gfx")]
    [InlineData("atari-st", "atari-st-color", "mars-conquest+gfx")]
    public void ALinkEditionIsTheGameWithTheLibraryAndTheSameEditors(string platformId, string profileId, string game)
    {
        var platform = DesignerPlatforms.For(platformId);
        var profile = platform.TargetProfiles.First(item => item.Id == profileId);
        var linked = LinkTestTools.CreateProject(platformId, LinkEditions.Prefix + game, profileId);
        var single = LinkTestTools.CreateProject(platformId, game, profileId);

        foreach (var file in LinkEditions.Library.Append(LinkEditions.GameFile).Append("main.c"))
            Assert.True(File.Exists(Path.Combine(linked, "src", file)), file);
        Assert.Contains("CSLINK_GAME_ID", File.ReadAllText(Path.Combine(linked, "src", "main.c")));

        Assert.Equal(EditorLayouts.KindOf(single, "src", platformId), EditorLayouts.KindOf(linked, "src", platformId));
        var expected = GameProfile.Detect(single, "src");
        Assert.Equal(expected?.Id, GameProfile.Detect(linked, "src")?.Id);
        Assert.Equal(EditorLayouts.Defaults(platformId, ProjectKind.Game, expected, profile.Id).Ids,
            EditorLayouts.Defaults(platformId, ProjectKind.Game, GameProfile.Detect(linked, "src"), profile.Id).Ids);
    }

    [Theory]
    [InlineData("dos-x86", "dos-8088-hercules", true)]
    [InlineData("amiga", "amiga-500", true)]
    [InlineData("c64", "c64-pal", false)]
    public void TheWizardOffersTwoMachineEditions(string platformId, string profileId, bool mars)
    {
        var platform = RetroPlatformCatalog.CreateDefault().Get(platformId);
        var version = platform.Versions.First(item => item.Hardware.Any(hardware => hardware.Id == profileId));
        var hardware = version.Hardware.First(item => item.Id == profileId);
        var designer = DesignerPlatforms.For(platformId);
        var ids = platform.GetSoftwareTypes(hardware)
            .SelectMany(type => designer.GetTemplates(version, hardware, type)).Select(template => template.Id).ToArray();
        Assert.Contains(ids, id => id.StartsWith(LinkEditions.Prefix + "pong-duel", StringComparison.Ordinal));
        Assert.Equal(mars, ids.Any(id => id.StartsWith(LinkEditions.Prefix + "mars-conquest", StringComparison.Ordinal)));
    }

    [Fact]
    public void TwoMachineMarsIsTheSameBattleOnEveryMachine()
    {
        var battles = new[] { ("dos-x86", "dos-80386-vga"), ("dos-x86", "dos-8088-hercules"), ("amiga", "amiga-500"), ("atari-st", "atari-st-color"), ("mac", "mac-plus-68k") }
            .Select(target =>
            {
                var folder = LinkTestTools.CreateProject(target.Item1, LinkEditions.Prefix + "mars-conquest+gfx", target.Item2);
                var source = Path.Combine(folder, "src");
                var created = File.ReadAllText(Path.Combine(source, "mars_edition.h"));
                Assert.Contains("#define MARS_SIZE 48", created);
                Assert.Contains("#define MARS_CAP 32", created);
                // Exporting the project's assets again keeps the two-machine size.
                var platform = DesignerPlatforms.For(target.Item1);
                ClassicMacIde.Core.Platforms.Source.MarsProjectAssets.Refresh(folder, "src");
                Assert.Contains("#define MARS_SIZE 48", File.ReadAllText(Path.Combine(source, "mars_edition.h")));
                // Both machines tick on the same frame, though the editions have frame rates of their own.
                Assert.Contains("#define MARS_LINK_DIVISOR 5", File.ReadAllText(Path.Combine(source, "mars_link.h")));
                Assert.Contains("mars_versus ? MARS_LINK_DIVISOR", File.ReadAllText(Path.Combine(source, "link_game.h")));
                var maps = File.ReadAllText(Path.Combine(source, "mars_maps.h"));
                return maps[maps.IndexOf("#", StringComparison.Ordinal)..];
            }).ToList();
        Assert.All(battles, maps => Assert.Equal(battles[0], maps));
    }

    /// <summary>Compiles and links each edition; passes without doing anything when the compiler is not installed.</summary>
    [Theory]
    [InlineData("amiga", "amiga-500", "pong-duel+gfx")]
    [InlineData("amiga", "amiga-1200", "flip-fields+gfx")]
    [InlineData("amiga", "amiga-1200", "kiln-circuit+gfx")]
    [InlineData("amiga", "amiga-1200", "mars-conquest+gfx")]
    [InlineData("atari-st", "atari-st-color", "pong-duel+gfx")]
    [InlineData("atari-st", "atari-st-color", "flip-fields+gfx")]
    [InlineData("atari-st", "atari-st-color", "kiln-circuit+gfx")]
    [InlineData("atari-st", "atari-st-color", "mars-conquest+gfx")]
    [InlineData("apple2", "apple-iie", "pong-duel")]
    [InlineData("apple2", "apple-iie", "flip-fields")]
    [InlineData("c64", "c64-pal", "pong-duel")]
    [InlineData("c64", "c64-pal", "flip-fields")]
    [InlineData("c64", "c64-pal", "kiln-circuit+gfx")]
    [InlineData("amiga", "amiga-1200", "pong-duel")]
    [InlineData("amiga", "amiga-1200", "flip-fields")]
    [InlineData("atari-st", "atari-st-color", "pong-duel")]
    [InlineData("atari-st", "atari-st-color", "flip-fields")]
    public void AnEditionBuilds(string platformId, string profileId, string game)
    {
        var folder = LinkTestTools.CreateProject(platformId, LinkEditions.Prefix + game, profileId);
        var plan = ClassicMacIde.Core.Platforms.Toolchains.SourceBuildPlan.Create(platformId, profileId, "game", folder, LinkTestTools.Repository);
        Assert.True(plan.CanBuild, string.Join("; ", plan.Missing));
        LinkTestTools.BuildSource(platformId, profileId, folder);
    }

    [Fact]
    public void TheProtocolPassesItsHostTest()
    {
        var compiler = Path.Combine(LinkTestTools.Watcom, "binnt64", "wcl386.exe");
        if (!File.Exists(compiler)) return;
        var folder = Directory.CreateTempSubdirectory("cslink-test-").FullName;
        var link = Path.Combine(LinkTestTools.Repository, "platforms", "link");
        var (code, output) = LinkTestTools.Run(compiler, folder,
            new Dictionary<string, string>
            {
                ["WATCOM"] = LinkTestTools.Watcom,
                ["INCLUDE"] = Path.Combine(LinkTestTools.Watcom, "h") + ";" + Path.Combine(LinkTestTools.Watcom, "h", "nt"),
            },
            ["-q", "-bt=nt", "-l=nt", "-i=" + link, "-fe=cslink_test.exe", Path.Combine(link, "test", "cslink_test.c"), Path.Combine(link, "cslink.c")]);
        Assert.True(code == 0, output);
        var run = LinkTestTools.Run(Path.Combine(folder, "cslink_test.exe"), folder, null, []);
        Assert.True(run.Code == 0, run.Output);
    }
}
