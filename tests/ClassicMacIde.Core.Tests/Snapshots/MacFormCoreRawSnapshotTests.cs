using ClassicMacIde.Core.Designer;
using ClassicMacIde.Core.Mac;
using ClassicMacIde.Core.Platforms.Source;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Tests.Snapshots;

public sealed class MacFormCoreRawSnapshotTests
{
    [Fact]
    public void MacintoshCoreFilesMatchRawRecord() => GeneratorRawRecord.Verify("mac-form-core", Capture);

    private static IEnumerable<string> Capture(string root)
    {
        var widgets = ClassicMacWidgetCatalog.CreateRegistry();
        var components = ClassicMacNonVisualComponentCatalog.CreateRegistry();
        var monochrome = MacTargetProfiles.All.Single(p => p.Id == "mac-se-68k");
        var color = MacTargetProfiles.All.Single(p => p.Id == "mac-ii-68k");
        var blank = MacFormCodeGenerator.Generate(monochrome, "BlankForm", "Blank", []);
        var blankDirectory = Path.Combine(root, "blank");
        MacProjectSourceWriter.WriteGeneratedFiles(blank, blankDirectory);

        DesignerControl[] controls =
        [
            widgets.CreateControl("Label", "static-text", 12, 12, "Value in \"quotes\""),
            widgets.CreateControl("Run", "button", 12, 36, "Run"),
            widgets.CreateControl("Other", "radio-button", 12, 64).WithProperty("selected", "true"),
            widgets.CreateControl("Input", "editable-text", 12, 90),
            widgets.CreateControl("List", "list-box", 144, 12),
            widgets.CreateControl("Progress", "progress-bar", 12, 120).WithProperty("value", "25"),
        ];
        DesignerNonVisualComponent[] nonvisual =
        [
            components.CreateComponent("Menus", "standard-menus"),
            components.CreateComponent("Prefs", "preferences").WithProperty("settings", "level:int:-2"),
            components.CreateComponent("Pulse", "timer").WithEvent("OnTimer", "UpdateStatus"),
        ];
        var properties = new MacFormProperties
        {
            Width = 400,
            Height = 250,
            Resizable = true,
            Movable = true,
            HasCloseBox = true,
            HasZoomBox = true,
        };
        var metadata = new MacApplicationInfo { CreatorCode = "RFrm", Version = "2.3", IncludeFinderIcon = true };
        GeneratedMacForm Generate(string title, string typeName) =>
            MacFormCodeGenerator.Generate(color, "RawForm", title, typeName, controls, widgets,
                nonvisual, components, properties, metadata);

        var directory = Path.Combine(root, "controls");
        MacProjectSourceWriter.WriteGeneratedFiles(Generate("Main \"form\"", "RawMainForm"), directory);
        var fresh = GeneratorRawRecord.Files(directory, "controls/fresh");

        var mainPath = Path.Combine(directory, "main.c");
        var eventsPath = Path.Combine(directory, "user_events.c");
        File.AppendAllText(mainPath, "\r\n/* user main */\n");
        File.AppendAllText(eventsPath, "\n/* user events */\r\n");
        var main = File.ReadAllBytes(mainPath);
        var events = File.ReadAllBytes(eventsPath);
        var updated = Generate("Revised \\ form", "RawMainForm");
        Assert.NotEmpty(MacProjectSourceWriter.WriteGeneratedFiles(updated, directory));
        Assert.Empty(MacProjectSourceWriter.WriteGeneratedFiles(updated, directory));
        Assert.Equal(main, File.ReadAllBytes(mainPath));
        Assert.Equal(events, File.ReadAllBytes(eventsPath));

        var secondary = Path.Combine(root, "alternate");
        MacProjectSourceWriter.WriteGeneratedFiles(Generate("Alternate", "RawAlternateForm"), secondary);
        return
        [
            .. GeneratorRawRecord.Files(blankDirectory, "blank/fresh"),
            .. fresh,
            .. GeneratorRawRecord.Files(directory, "controls/repeat"),
            .. GeneratorRawRecord.Files(secondary, "alternate/fresh"),
        ];
    }
}
