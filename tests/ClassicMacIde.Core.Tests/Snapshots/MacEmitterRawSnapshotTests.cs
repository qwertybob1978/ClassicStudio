using System.Security.Cryptography;
using System.Text;
using ClassicMacIde.Core.Designer;
using ClassicMacIde.Core.Mac;
using ClassicMacIde.Core.Platforms.Source;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Tests.Snapshots;

public sealed class MacEmitterRawSnapshotTests
{
    [Fact]
    public void MacintoshMenuFilesMatchRawRecord() => CheckRecord("mac-emitters", MenuCases);

    [Fact]
    public void MacintoshAlertFilesMatchRawRecord() => CheckRecord("mac-alerts", AlertCases);

    [Fact]
    public void MacintoshPreferencesFilesMatchRawRecord() => CheckRecord("mac-preferences", PreferencesCases);

    [Fact]
    public void MacintoshTimerFilesMatchRawRecord() => CheckRecord("mac-timers", TimerCases);

    [Fact]
    public void MacintoshProgressBarFilesMatchRawRecord() =>
        CheckRecord("mac-progress-bars", _ => [("progress-bars", [])], ProgressBars);

    private static DesignerControl[] ProgressBars(DesignerWidgetRegistry widgets) =>
    [
        widgets.CreateControl("Empty", "progress-bar", 12, 12),
        widgets.CreateControl("Half", "progress-bar", 12, 36).WithProperty("value", "50"),
        widgets.CreateControl("Full", "progress-bar", 12, 60).WithProperty("value", "100"),
    ];

    [Fact]
    public void MacintoshDitlFilesMatchRawRecord() =>
        CheckRecord("mac-ditl", _ => [("native-controls", [])], NativeControls);

    private static DesignerControl[] NativeControls(DesignerWidgetRegistry widgets) =>
    [
        widgets.CreateControl("Label", "static-text", 12, 12, "Quote \" and \\"),
        widgets.CreateControl("Input", "editable-text", 12, 34, "Text"),
        widgets.CreateControl("Toggle", "checkbox", 12, 56).WithProperty("checked", "true"),
        widgets.CreateControl("First", "radio-button", 12, 76).WithProperty("selected", "true"),
        widgets.CreateControl("Second", "radio-button", 12, 96),
        widgets.CreateControl("Menu", "popup-menu", 12, 120)
            .WithProperty("items", "One\r\nQuoted \"two\"\nThree \\").WithProperty("selectedIndex", "1"),
        widgets.CreateControl("List", "list-box", 144, 12)
            .WithProperty("items", "First\r\nSecond \"item\"\nThird \\").WithProperty("selectedIndex", "2"),
        widgets.CreateControl("Scroll", "scrollbar", 280, 12)
            .WithProperty("minimum", "-5").WithProperty("maximum", "20").WithProperty("value", "-2"),
    ];

    [Theory]
    [InlineData("mac-se-68k")]
    [InlineData("mac-ii-68k")]
    public void MacintoshGraphicsFilesMatchRawRecord(string profileId) =>
        CheckRecord("mac-graphics-" + profileId, _ => [("graphics", [])], Graphics, profileId);

    private static DesignerControl[] Graphics(DesignerWidgetRegistry widgets) =>
    [
        widgets.CreateControl("Line", "graphic-line", 12, 12).WithProperty("endY", "75"),
        widgets.CreateControl("Outline", "graphic-rectangle-outline", 12, 60),
        widgets.CreateControl("Oval", "graphic-circle-filled", 100, 12).WithProperty("color", "#336699"),
        widgets.CreateControl("Arc", "graphic-arc-dithered", 100, 60)
            .WithProperty("color", "#884422").WithProperty("backgroundColor", "#CCDDEE")
            .WithProperty("startAngle", "30").WithProperty("sweepAngle", "270"),
    ];

    private static void CheckRecord(
        string recordName,
        Func<DesignerNonVisualComponentRegistry, IEnumerable<(string Name, DesignerNonVisualComponent[] Components)>> cases,
        Func<DesignerWidgetRegistry, DesignerControl[]>? controls = null,
        string profileId = "mac-se-68k")
    {
        var folder = Environment.GetEnvironmentVariable("CMS_GEN_RAW");
        if (string.IsNullOrWhiteSpace(folder))
            return;

        var work = Directory.CreateTempSubdirectory("cms-mac-raw-");
        try
        {
            var components = ClassicMacNonVisualComponentCatalog.CreateRegistry();
            var lines = cases(components)
                .SelectMany(testCase => GenerateRecords(work.FullName, components, testCase.Name, testCase.Components, controls, profileId))
                .Order(StringComparer.Ordinal)
                .ToArray();

            var record = Path.Combine(folder, recordName + ".raw.txt");
            if (!File.Exists(record))
            {
                Directory.CreateDirectory(folder);
                File.WriteAllText(record, string.Join('\n', lines) + "\n", Encoding.UTF8);
                return;
            }

            var expected = File.ReadAllLines(record);
            Assert.Equal(expected, lines);
        }
        finally
        {
            work.Delete(recursive: true);
        }
    }

    private static IEnumerable<(string Name, DesignerNonVisualComponent[] Components)> MenuCases(
        DesignerNonVisualComponentRegistry registry)
    {
        var standard = registry.CreateComponent("Menus", "standard-menus");
        var named = standard.WithProperty("aboutName", "Tools")
            .WithProperty("aboutMessage", "Run \"Demo\" from C:\\Tools");
        var bound = registry.CreateComponent("Run", "menu-item")
            .WithProperty("menuTitle", "Tools")
            .WithProperty("caption", "Run")
            .WithProperty("shortcut", "R")
            .WithEvent("OnClick", "RunTool");
        var unbound = registry.CreateComponent("Unbound", "menu-item").WithProperty("menuTitle", "Tools");
        var disabled = registry.CreateComponent("Disabled", "menu-item")
            .WithProperty("menuTitle", "Tools")
            .WithProperty("enabled", "false")
            .WithEvent("OnClick", "DisabledTool");

        yield return ("empty", []);
        yield return ("default-menus", [standard]);
        yield return ("named-menus", [named, bound, unbound, disabled]);
        yield return ("apple-only", [named.WithProperty("fileMenu", "false").WithProperty("editMenu", "false")]);
        yield return ("custom-only", [bound, unbound, disabled]);
    }

    private static IEnumerable<(string Name, DesignerNonVisualComponent[] Components)> AlertCases(
        DesignerNonVisualComponentRegistry registry)
    {
        yield return ("empty", []);
        yield return ("alerts",
        [
            registry.CreateComponent("Confirm", "alert").WithProperty("kind", "Caution")
                .WithProperty("buttons", "OkCancel").WithProperty("message", "Replace \"C:\\Data\"?"),
            registry.CreateComponent("Done", "alert").WithProperty("kind", "Note")
                .WithProperty("message", "Done."),
            registry.CreateComponent("Failed", "alert").WithProperty("kind", "Stop")
                .WithProperty("message", "Try again."),
        ]);
    }

    private static IEnumerable<(string Name, DesignerNonVisualComponent[] Components)> PreferencesCases(
        DesignerNonVisualComponentRegistry registry)
    {
        yield return ("empty", []);
        yield return ("preferences",
        [
            registry.CreateComponent("Options", "preferences")
                .WithProperty("settings", "volume:int:-5;name:string:Guest;sound:bool:true"),
            registry.CreateComponent("Other", "preferences")
                .WithProperty("fileName", "Other Settings")
                .WithProperty("settings", "delta:int:+7;secret:bool;label:string"),
        ]);
    }

    private static IEnumerable<(string Name, DesignerNonVisualComponent[] Components)> TimerCases(
        DesignerNonVisualComponentRegistry registry)
    {
        yield return ("empty", []);
        yield return ("timers",
        [
            registry.CreateComponent("Blink", "timer")
                .WithProperty("intervalMs", "500").WithEvent("OnTimer", "BlinkTimer"),
            registry.CreateComponent("Slow", "timer")
                .WithProperty("intervalMs", "1234").WithProperty("enabled", "false"),
        ]);
    }

    private static string[] GenerateRecords(
        string root,
        DesignerNonVisualComponentRegistry components,
        string name,
        DesignerNonVisualComponent[] formComponents,
        Func<DesignerWidgetRegistry, DesignerControl[]>? createControls,
        string profileId)
    {
        var widgets = ClassicMacWidgetCatalog.CreateRegistry();
        var profile = MacTargetProfiles.All.Single(p => p.Id == profileId);
        var controls = createControls?.Invoke(widgets) ??
            (name == "empty" ? [] : [widgets.CreateControl("button1", "button", 12, 12)]);
        GeneratedMacForm Generate() => MacFormCodeGenerator.Generate(
            profile, "RawForm", "Raw form", "MainForm",
            controls, widgets, formComponents, components);

        var directory = Path.Combine(root, name);
        var written = MacProjectSourceWriter.WriteGeneratedFiles(Generate(), directory);
        Assert.Equal(["designer_form.c", "designer_form.h", "designer_form.r", "CMakeLists.txt"], written);

        var fresh = RecordFiles(directory, name + "/fresh");
        File.AppendAllText(Path.Combine(directory, "main.c"), "\n/* preserve main */\n");
        File.AppendAllText(Path.Combine(directory, "user_events.c"), "\n/* preserve events */\n");
        var beforeRepeat = RecordFiles(directory, name + "/repeat");

        Assert.Empty(MacProjectSourceWriter.WriteGeneratedFiles(Generate(), directory));
        var repeat = RecordFiles(directory, name + "/repeat");
        Assert.Equal(beforeRepeat, repeat);
        return [.. fresh, .. repeat];
    }

    private static string[] RecordFiles(string directory, string prefix) =>
        Directory.EnumerateFiles(directory)
            .Order(StringComparer.Ordinal)
            .Select(path =>
            {
                var bytes = File.ReadAllBytes(path);
                return FormattableString.Invariant(
                    $"{prefix}/{Path.GetFileName(path)} {bytes.Length} {Convert.ToHexString(SHA256.HashData(bytes))}");
            })
            .ToArray();
}
