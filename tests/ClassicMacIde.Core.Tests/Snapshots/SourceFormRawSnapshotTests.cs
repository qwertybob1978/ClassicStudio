using ClassicMacIde.Core.Platforms;
using ClassicMacIde.Core.Platforms.Source.Gfxwin;
using ClassicMacIde.Core.Platforms.Source.Petwin;

namespace ClassicMacIde.Core.Tests.Snapshots;

public sealed class SourceFormRawSnapshotTests
{
    [Theory]
    [InlineData("c64", "c64-pal")]
    [InlineData("c64", "c128-native-80")]
    [InlineData("atari8", "atari-800xl")]
    [InlineData("zx-spectrum", "zx-48k")]
    [InlineData("vic20", "vic20-32k")]
    public void PetwinProjectMatchesRawRecord(string platform, string profile) =>
        Check(platform, profile, PetwinFormSupport.FormTemplateId, PetwinWidgetCatalog.Window, 80, 48);

    [Theory]
    [InlineData("c64-pal")]
    [InlineData("c128-native-80")]
    public void GfxWinProjectMatchesRawRecord(string profile) =>
        Check("c64", profile, GfxWinForm.TemplateId, GfxWinWidgetCatalog.Window, 80, 48);

    private static void Check(string platformId, string profileId, string template, string windowType, int width, int height) =>
        GeneratorRawRecord.Verify(template + "-" + profileId, root => Capture(root, platformId, profileId, template, windowType, width, height));

    private static IEnumerable<string> Capture(
        string root, string platformId, string profileId, string template, string windowType, int width, int height)
    {
        const string name = "Raw Form";
        var platform = DesignerPlatforms.For(platformId);
        var profile = platform.TargetProfiles.Single(item => item.Id == profileId);
        GameWorkspace.CreateProject(platform, template, profile, Path.Combine(root, name + ".cmideproj"));
        var project = platform.CreateProject(template, name, profile).Project;
        Assert.NotEmpty(project.Controls);
        var fresh = GeneratorRawRecord.Files(root, "fresh");

        var events = Path.Combine(root, GameWorkspace.SourceFolder, "user_events.c");
        File.AppendAllText(events, "\r\n/* existing event code */\n");

        var widgetRegistry = template == PetwinFormSupport.FormTemplateId
            ? platform.CreateWidgetRegistry()
            : GfxWinForm.CreateRegistry();
        var extra = widgetRegistry.CreateControl("RawOtherWindow", windowType, 0, 0, "Other")
            .WithGeometry(0, 0, width, height);
        var controls = project.Controls
            .Select(control => control.Events.ContainsKey("OnClick")
                ? control.WithEvent("OnClick", "OnRawClick")
                : control)
            .Append(extra);
        var edited = new StudioProject(project.Name, profileId, project.FormTitle, controls, project.FormTypeName, platformId: platformId);
        platform.WriteGeneratedSources(edited, root);
        var regenerated = GeneratorRawRecord.Files(root, "regenerated");
        var userCode = File.ReadAllText(events);
        Assert.Contains("/* existing event code */", userCode, StringComparison.Ordinal);
        Assert.Contains("void OnRawClick(void)", userCode, StringComparison.Ordinal);

        platform.WriteGeneratedSources(edited, root);
        Assert.Equal(regenerated, GeneratorRawRecord.Files(root, "regenerated"));
        return [.. fresh, .. regenerated];
    }
}
