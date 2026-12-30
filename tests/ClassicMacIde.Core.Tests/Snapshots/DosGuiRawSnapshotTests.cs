using System.Text;
using ClassicMacIde.Core.Platforms.Dos;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Tests.Snapshots;

public sealed class DosGuiRawSnapshotTests
{
    [Theory]
    [InlineData("dos-8088-hercules")]
    [InlineData("dos-8088-cga-320-palette0")]
    [InlineData("dos-80386-vga")]
    public void DosWidgetsAndShowcaseMatchRawRecord(string profileId) =>
        GeneratorRawRecord.Verify("dos-gui-" + profileId, root => Capture(root, profileId));

    private static IEnumerable<string> Capture(string root, string profileId)
    {
        var pages = WidgetShowcaseGenerator.CreateShowcaseProject(root, profileId);
        Assert.NotEmpty(pages);
        var profile = FreeRTOSx86TargetProfiles.All.Single(item => item.Id == profileId);
        var widgets = FreeRTOSx86WidgetCatalog.CreateRegistry();
        var controls = new[]
        {
            widgets.CreateControl("Action", "button", 10, 10, "Do \"this\" \\ now").WithEvent("OnClick", "DoAction"),
            widgets.CreateControl("Selection", "lvgl-dropdown", 10, 50)
                .WithProperty("items", "Item \"one\"\r\nItem \\two"),
        };
        var generated = FreeRTOSx86GuiCodeGenerator.Generate(profile, controls, widgets);
        var alternate = FreeRTOSx86GuiCodeGenerator.GenerateFormFunction(controls, "draw_raw", false, "lv_color_white()");
        return
        [
            .. GeneratorRawRecord.Files(root, "showcase"),
            GeneratorRawRecord.Bytes("custom/gui_task.c", Encoding.UTF8.GetBytes(generated.TaskSource)),
            GeneratorRawRecord.Bytes("custom/gui_task.h", Encoding.UTF8.GetBytes(generated.TaskHeader)),
            GeneratorRawRecord.Bytes("custom/user_events.c", Encoding.UTF8.GetBytes(generated.UserEventsSource)),
            GeneratorRawRecord.Bytes("custom/user_events.h", Encoding.UTF8.GetBytes(generated.UserEventsHeader)),
            GeneratorRawRecord.Bytes("custom/lv_widget_config.h", Encoding.UTF8.GetBytes(generated.LvglWidgetConfiguration)),
            GeneratorRawRecord.Bytes("custom/draw_raw.c", Encoding.UTF8.GetBytes(alternate)),
        ];
    }
}
