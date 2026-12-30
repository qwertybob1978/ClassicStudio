using System.Globalization;
using System.Text;
using System.Text.RegularExpressions;

using ClassicMacIde.Core.Common;
using ClassicMacIde.Core.Designer;
using ClassicMacIde.Core.Generation;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Platforms.Dos;

public sealed record FreeRTOSx86GeneratedGui(
    string TaskSource,
    string TaskHeader,
    string UserEventsSource,
    string UserEventsHeader,
    IReadOnlyList<string> WidgetHeaderPaths,
    IReadOnlyList<string> WidgetSourcePaths,
    string LvglWidgetConfiguration);

public static class FreeRTOSx86GuiCodeGenerator
{
    private static readonly string TaskTemplate = ReadTemplate("dos_gui_task.c");
    private static readonly string FormTemplate = ReadTemplate("dos_lvgl_form.c");

    private static string ReadTemplate(string name) => EmbeddedSource.ReadText(typeof(FreeRTOSx86GuiCodeGenerator).Assembly,
        "ClassicMacIde.Dos.Templates." + name).ReplaceLineEndings(Environment.NewLine);

    public static FreeRTOSx86GeneratedGui Generate(
        TargetProfile profile,
        IReadOnlyList<DesignerControl> controls,
        DesignerWidgetRegistry widgetRegistry)
    {
        ArgumentNullException.ThrowIfNull(profile);
        ArgumentNullException.ThrowIfNull(controls);
        ArgumentNullException.ThrowIfNull(widgetRegistry);
        if (profile.GraphicsBackendId is not ("hercules" or "cga" or "vga" or "compaq"))
        {
            throw new NotSupportedException(
                $"DOS graphics backend '{profile.GraphicsBackendId}' is not supported.");
        }

        ValidateControls(controls, widgetRegistry, profile.ScreenWidth, profile.ScreenHeight);

        var widgetTypeIds = controls
            .Select(control => control.WidgetTypeId)
            .ToArray();
        var widgetHeaders = FreeRTOSx86WidgetCatalog.GetRequiredHeaderPaths(widgetTypeIds);
        var widgetSources = FreeRTOSx86WidgetCatalog.GetRequiredSourcePaths(widgetTypeIds);
        var headers = new CodeWriter(Environment.NewLine);
        foreach (var header in widgetHeaders)
        {
            headers.AppendInvariantLine($"#include \"{header}\"");
        }

        var handlers = controls
            .Select(control => control.Events.GetValueOrDefault("OnClick"))
            .Where(handler => !string.IsNullOrWhiteSpace(handler))
            .Cast<string>()
            .Distinct(StringComparer.Ordinal)
            .Order(StringComparer.Ordinal)
            .ToArray();

        var declarations = new CodeWriter(Environment.NewLine);
        foreach (var handler in handlers)
        {
            declarations.AppendInvariantLine($"extern void {handler}(void);");
        }
        if (handlers.Length > 0)
        {
            declarations.AppendLine();
        }

        var task = StrictTemplate.Render("dos_gui_task.c", TaskTemplate, new Dictionary<string, string>(StringComparer.Ordinal)
        {
            ["WIDGET_HEADERS"] = headers.ToString(),
            ["FORM"] = GenerateFormFunction(controls, "prvDrawForm", true, "lv_color_black()"),
            ["HANDLERS"] = declarations.ToString(),
        });
        return new FreeRTOSx86GeneratedGui(
            task,
            GenerateTaskHeader(),
            GenerateUserEventsSource(handlers),
            GenerateUserEventsHeader(handlers),
            widgetHeaders,
            widgetSources,
            FreeRTOSx86WidgetCatalog.GenerateConfigurationHeader(
                widgetTypeIds,
                profile.ColorDepthBits == 1 ? 1 : 8));
    }

    /// <summary>The names of the OnClick handlers of the controls, sorted and without duplicates.</summary>
    public static IReadOnlyList<string> GetClickHandlers(IReadOnlyList<DesignerControl> controls) =>
        controls
            .Select(control => control.Events.GetValueOrDefault("OnClick"))
            .Where(handler => !string.IsNullOrWhiteSpace(handler))
            .Cast<string>()
            .Distinct(StringComparer.Ordinal)
            .Order(StringComparer.Ordinal)
            .ToArray();

    /// <summary>
    /// The LVGL code that builds the form: static data of some widgets, one event function per OnClick handler and the
    /// draw function itself. Shared by every LVGL platform (DOS, Amiga).
    /// </summary>
    public static string GenerateFormFunction(
        IReadOnlyList<DesignerControl> controls, string functionName, bool logEvents, string backgroundColor) =>
        GenerateFormFunction(controls, functionName, logEvents, backgroundColor, onPaper: false);

    internal static string GenerateFormFunction(
        IReadOnlyList<DesignerControl> controls, string functionName, bool logEvents, string backgroundColor, bool onPaper)
    {
        var source = new StringBuilder();
        var colors = new FormColors(onPaper);
        var clickControls = controls
            .Select((control, index) => (control, index))
            .Where(item => !string.IsNullOrWhiteSpace(
                item.control.Events.GetValueOrDefault("OnClick")))
            .ToArray();
        foreach (var item in controls.Select((control, index) => (control, index))
                     .Where(item => item.control.WidgetTypeId == "graphic-line"))
        {
            source.AppendLine($"static lv_point_t xLinePoints{item.index}[2];");
        }
        foreach (var item in controls.Select((control, index) => (control, index))
                     .Where(item => item.control.WidgetTypeId == "lvgl-button-matrix"))
        {
            source.AppendLine($"static const char * xButtonMap{item.index}[] =");
            source.AppendLine("{");
            foreach (var option in ReadOptions(item.control, "items", "One\nTwo\nThree"))
            {
                source.AppendLine($"    \"{colors.Escape(option)}\",");
            }
            source.AppendLine("    \"\"");
            source.AppendLine("};");
        }
        foreach (var item in controls.Select((control, index) => (control, index))
                     .Where(item => item.control.WidgetTypeId == "lvgl-message-box"))
        {
            source.AppendLine($"static const char * xMessageButtons{item.index}[] = {{ \"OK\", \"\" }};");
        }
        foreach (var item in controls.Select((control, index) => (control, index))
                     .Where(item => item.control.WidgetTypeId == "lvgl-canvas"))
        {
            var bufferSize = checked(
                ToPixel(item.control.Width) * ToPixel(item.control.Height));
            source.AppendLine($"static lv_color_t xCanvasBuffer{item.index}[{bufferSize}];");
        }
        if (controls.Any(control => control.WidgetTypeId == "graphic-line"))
        {
            source.AppendLine();
        }

        foreach (var (control, index) in clickControls)
        {
            var handler = control.Events["OnClick"];
            source.AppendLine($"static void prvEvent{index}(lv_event_t * event)");
            source.AppendLine("{");
            source.AppendLine("    (void)event;");
            if (logEvents)
            {
                source.Append("    dos_agent_log(1U, \"LVGL event: ")
                    .Append(colors.Escape(control.Id))
                    .AppendLine("\");");
            }
            source.AppendLine($"    {colors.EventHandler(handler)}();");
            source.AppendLine("}");
            source.AppendLine();
        }

        var widgets = new StringBuilder();
        foreach (var (control, index) in controls.Select((control, index) => (control, index)))
        {
            AppendDrawCall(
                widgets,
                control,
                index,
                clickControls.Any(item => item.index == index),
                colors);
        }
        source.Append(StrictTemplate.Render("dos_lvgl_form.c", FormTemplate, new Dictionary<string, string>(StringComparer.Ordinal)
        {
            ["FUNCTION_NAME"] = functionName,
            ["BACKGROUND_COLOR"] = backgroundColor,
            ["WIDGETS"] = widgets.ToString(),
        }));

        return source.ToString();
    }

    /// <summary>Checks ids, widget properties, text and that every control fits the display; throws when something is wrong.</summary>
    public static void ValidateControls(
        IReadOnlyList<DesignerControl> controls, DesignerWidgetRegistry widgetRegistry, int screenWidth, int screenHeight)
    {
        var controlIds = new HashSet<string>(StringComparer.Ordinal);
        foreach (var control in controls)
        {
            ArgumentNullException.ThrowIfNull(control);
            widgetRegistry.ValidateControl(control);
            if (!ClassicMacCIdentifier.IsValid(control.Id))
            {
                throw new ArgumentException(
                    $"Control ID '{control.Id}' must be a C identifier.",
                    nameof(controls));
            }
            if (!controlIds.Add(control.Id))
            {
                throw new ArgumentException(
                    $"Control ID '{control.Id}' is duplicated.",
                    nameof(controls));
            }
            if (!control.FitsWithin(screenWidth, screenHeight))
            {
                throw new ArgumentException(
                    $"Control '{control.Id}' lies outside the target display.",
                    nameof(controls));
            }
            ValidateText(control.Text, nameof(controls));
            ValidateSupportedWidget(control);
        }

    }

    private static void AppendDrawCall(
        StringBuilder source,
        DesignerControl control,
        int index,
        bool hasClickHandler,
        FormColors colors)
    {
        var x = ToPixel(control.X);
        var y = ToPixel(control.Y);
        var width = ToPixel(control.Width);
        var height = ToPixel(control.Height);
        var escapedText = colors.Escape(control.Text);
        var foregroundHex = colors.Hex(ReadColorHex(control, "color", 0xFFFFFFU));
        switch (control.WidgetTypeId)
        {
            case "static-text":
                source.AppendLine("    obj = lv_label_create(lv_scr_act());");
                source.AppendLine($"    lv_label_set_text(obj, \"{escapedText}\");");
                source.AppendLine($"    lv_obj_set_style_text_color(obj, lv_color_hex(0x{foregroundHex:X6}), LV_PART_MAIN);");
                source.AppendLine($"    lv_obj_set_pos(obj, {x}, {y});");
                source.AppendLine($"    lv_obj_set_size(obj, {width}, {height});");
                break;
            case "button":
                source.AppendLine("    obj = lv_btn_create(lv_scr_act());");
                source.AppendLine("    lv_obj_set_style_radius(obj, 0, LV_PART_MAIN);");
                source.AppendLine("    lv_obj_set_style_border_width(obj, 1, LV_PART_MAIN);");
                source.AppendLine($"    lv_obj_set_style_border_color(obj, lv_color_hex(0x{foregroundHex:X6}), LV_PART_MAIN);");
                source.AppendLine("    lv_obj_set_style_bg_opa(obj, LV_OPA_TRANSP, LV_PART_MAIN);");
                source.AppendLine($"    lv_obj_set_pos(obj, {x}, {y});");
                source.AppendLine($"    lv_obj_set_size(obj, {width}, {height});");
                source.AppendLine("    label = lv_label_create(obj);");
                source.AppendLine($"    lv_label_set_text(label, \"{escapedText}\");");
                source.AppendLine($"    lv_obj_set_style_text_color(label, lv_color_hex(0x{foregroundHex:X6}), LV_PART_MAIN);");
                source.AppendLine("    lv_obj_center(label);");
                break;
            case "checkbox":
                var isChecked = bool.TryParse(
                    control.Properties.GetValueOrDefault("checked"),
                    out var checkValue) && checkValue;
                source.AppendLine("    obj = lv_checkbox_create(lv_scr_act());");
                source.AppendLine($"    lv_checkbox_set_text(obj, \"{escapedText}\");");
                source.AppendLine($"    lv_obj_set_pos(obj, {x}, {y});");
                source.AppendLine($"    lv_obj_set_size(obj, {width}, {height});");
                source.AppendLine($"    lv_obj_set_style_text_color(obj, lv_color_hex(0x{foregroundHex:X6}), LV_PART_MAIN);");
                source.AppendLine("    lv_obj_set_style_border_width(obj, 1, LV_PART_INDICATOR);");
                source.AppendLine($"    lv_obj_set_style_border_color(obj, lv_color_hex(0x{foregroundHex:X6}), LV_PART_INDICATOR);");
                source.AppendLine("    lv_obj_set_style_bg_opa(obj, LV_OPA_TRANSP, LV_PART_INDICATOR);");
                source.AppendLine($"    lv_obj_set_style_bg_color(obj, lv_color_hex(0x{foregroundHex:X6}), LV_PART_INDICATOR | LV_STATE_CHECKED);");
                source.AppendLine("    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, LV_PART_INDICATOR | LV_STATE_CHECKED);");
                source.AppendLine("    lv_obj_set_style_line_color(obj, lv_color_white(), LV_PART_INDICATOR);");
                if (isChecked)
                {
                    source.AppendLine("    lv_obj_add_state(obj, LV_STATE_CHECKED);");
                }
                break;
            case "graphic-line":
                var startX = x + (width - 1) * ReadPercentage(control, "startX") / 100;
                var startY = y + (height - 1) * ReadPercentage(control, "startY") / 100;
                var endX = x + (width - 1) * ReadPercentage(control, "endX") / 100;
                var endY = y + (height - 1) * ReadPercentage(control, "endY") / 100;
                source.AppendLine($"    xLinePoints{index}[0].x = {startX - x};");
                source.AppendLine($"    xLinePoints{index}[0].y = {startY - y};");
                source.AppendLine($"    xLinePoints{index}[1].x = {endX - x};");
                source.AppendLine($"    xLinePoints{index}[1].y = {endY - y};");
                source.AppendLine("    obj = lv_line_create(lv_scr_act());");
                source.AppendLine($"    lv_line_set_points(obj, xLinePoints{index}, 2U);");
                source.AppendLine($"    lv_obj_set_pos(obj, {x}, {y});");
                source.AppendLine($"    lv_obj_set_size(obj, {width}, {height});");
                source.AppendLine("    lv_obj_set_style_line_width(obj, 2, LV_PART_MAIN);");
                source.AppendLine("    lv_obj_set_style_line_opa(obj, LV_OPA_COVER, LV_PART_MAIN);");
                source.AppendLine($"    lv_obj_set_style_line_color(obj, lv_color_hex(0x{foregroundHex:X6}), LV_PART_MAIN);");
                break;
            case "graphic-rectangle-outline":
            case "graphic-rectangle-filled":
            case "graphic-rectangle-dithered":
                source.AppendLine("    obj = lv_obj_create(lv_scr_act());");
                source.AppendLine($"    lv_obj_set_pos(obj, {x}, {y});");
                source.AppendLine($"    lv_obj_set_size(obj, {width}, {height});");
                source.AppendLine("    lv_obj_set_style_radius(obj, 0, LV_PART_MAIN);");
                source.AppendLine(
                    $"    lv_obj_set_style_border_width(obj, " +
                    $"{(control.WidgetTypeId.EndsWith("filled", StringComparison.Ordinal) ? 0 : 1)}, LV_PART_MAIN);");
                source.AppendLine($"    lv_obj_set_style_border_color(obj, lv_color_hex(0x{foregroundHex:X6}), LV_PART_MAIN);");
                source.AppendLine(
                    $"    lv_obj_set_style_bg_opa(obj, " +
                    $"{(control.WidgetTypeId.EndsWith("filled", StringComparison.Ordinal) ? "LV_OPA_COVER" : control.WidgetTypeId.EndsWith("dithered", StringComparison.Ordinal) ? "LV_OPA_50" : "LV_OPA_TRANSP")}, LV_PART_MAIN);");
                source.AppendLine($"    lv_obj_set_style_bg_color(obj, lv_color_hex(0x{foregroundHex:X6}), LV_PART_MAIN);");
                break;
            case "graphic-circle-outline":
            case "graphic-circle-filled":
            case "graphic-circle-dithered":
                source.AppendLine("    obj = lv_obj_create(lv_scr_act());");
                source.AppendLine($"    lv_obj_set_pos(obj, {x}, {y});");
                source.AppendLine($"    lv_obj_set_size(obj, {width}, {height});");
                source.AppendLine("    lv_obj_set_style_radius(obj, LV_RADIUS_CIRCLE, LV_PART_MAIN);");
                source.AppendLine(
                    $"    lv_obj_set_style_border_width(obj, " +
                    $"{(control.WidgetTypeId.EndsWith("filled", StringComparison.Ordinal) ? 0 : 1)}, LV_PART_MAIN);");
                source.AppendLine($"    lv_obj_set_style_border_color(obj, lv_color_hex(0x{foregroundHex:X6}), LV_PART_MAIN);");
                source.AppendLine(
                    $"    lv_obj_set_style_bg_opa(obj, " +
                    $"{(control.WidgetTypeId.EndsWith("filled", StringComparison.Ordinal) ? "LV_OPA_COVER" : control.WidgetTypeId.EndsWith("dithered", StringComparison.Ordinal) ? "LV_OPA_50" : "LV_OPA_TRANSP")}, LV_PART_MAIN);");
                source.AppendLine($"    lv_obj_set_style_bg_color(obj, lv_color_hex(0x{foregroundHex:X6}), LV_PART_MAIN);");
                break;
            case "graphic-arc-outline":
            case "graphic-arc-filled":
            case "graphic-arc-dithered":
                var startAngle = ReadPercentage(control, "startAngle");
                var sweepAngle = ReadPercentage(control, "sweepAngle");
                source.AppendLine("    obj = lv_arc_create(lv_scr_act());");
                source.AppendLine($"    lv_arc_set_angles(obj, {startAngle}, {startAngle + sweepAngle});");
                source.AppendLine($"    lv_obj_set_pos(obj, {x}, {y});");
                source.AppendLine($"    lv_obj_set_size(obj, {width}, {height});");
                source.AppendLine($"    lv_obj_set_style_arc_color(obj, lv_color_hex(0x{foregroundHex:X6}), LV_PART_INDICATOR);");
                source.AppendLine("    lv_obj_set_style_arc_width(obj, 2, LV_PART_INDICATOR);");
                break;
            default:
                AppendLvglWidgetDrawCall(source, control, x, y, width, height, index, colors);
                break;
        }

        if (hasClickHandler)
        {
            source.AppendLine(
                $"    lv_obj_add_event_cb(obj, prvEvent{index}, LV_EVENT_CLICKED, NULL);");
        }
    }

    private static void ValidateSupportedWidget(DesignerControl control)
    {
        try
        {
            _ = FreeRTOSx86WidgetCatalog.GetRequired(control.WidgetTypeId);
        }
        catch (KeyNotFoundException)
        {
            throw new NotSupportedException(
                $"Widget '{control.WidgetTypeId}' is not supported by the DOS backend.");
        }

        if (control.Events.Keys.Any(eventId => eventId != "OnClick"))
        {
            throw new NotSupportedException(
                $"Widget '{control.Id}' uses an unsupported event.");
        }
    }

    private static void AppendLvglWidgetDrawCall(
        StringBuilder source,
        DesignerControl control,
        int x,
        int y,
        int width,
        int height,
        int index,
        FormColors colors)
    {
        var text = colors.Escape(control.Text);
        var items = colors.Escape(string.Join(
            "\n",
            ReadOptions(control, "items", "Item 1\nItem 2")));
        var value = ReadPropertyInteger(control, "value", 50);
        var checkedValue = bool.TryParse(
            control.Properties.GetValueOrDefault("checked"),
            out var isChecked) && isChecked;
        var color = ClassicMacRgbColor.Parse(
            control.Properties.GetValueOrDefault("color") ?? "#FFFFFF");
        var background = ClassicMacRgbColor.Parse(
            control.Properties.GetValueOrDefault("backgroundColor") ?? "#000000");
        var colorHex = colors.Hex((uint)((color.Red << 16) | (color.Green << 8) | color.Blue));
        var backgroundHex = colors.Hex((uint)((background.Red << 16) | (background.Green << 8) | background.Blue));
        if (!TryAppendBasicLvglWidget(source, control.WidgetTypeId, text, items, value, checkedValue, width, height, index))
        {
            AppendAdvancedLvglWidget(source, control, text, value, index, colors);
        }


        source.AppendLine($"    lv_obj_set_pos(obj, {x}, {y});");
        source.AppendLine($"    lv_obj_set_size(obj, {width}, {height});");
        source.AppendLine(
            $"    lv_obj_set_style_text_color(obj, lv_color_hex(0x{colorHex:X6}), LV_PART_MAIN);");
        source.AppendLine(
            $"    lv_obj_set_style_bg_color(obj, lv_color_hex(0x{backgroundHex:X6}), LV_PART_MAIN);");
    }

    private static bool TryAppendBasicLvglWidget(
        StringBuilder source, string type, string text, string items, int value, bool checkedValue, int width, int height, int index)
    {
        switch (type)
        {
            case "lvgl-arc":
                source.AppendLine("    obj = lv_arc_create(lv_scr_act());");
                source.AppendLine($"    lv_arc_set_value(obj, {value});");
                return true;
            case "lvgl-bar":
                source.AppendLine("    obj = lv_bar_create(lv_scr_act());");
                source.AppendLine($"    lv_bar_set_value(obj, {value}, LV_ANIM_OFF);");
                return true;
            case "lvgl-button-matrix":
                source.AppendLine("    obj = lv_btnmatrix_create(lv_scr_act());");
                source.AppendLine($"    lv_btnmatrix_set_map(obj, xButtonMap{index});");
                return true;
            case "lvgl-canvas":
                source.AppendLine("    obj = lv_canvas_create(lv_scr_act());");
                source.AppendLine(
                    $"    lv_canvas_set_buffer(obj, xCanvasBuffer{index}, {width}, {height}, LV_IMG_CF_TRUE_COLOR);");
                return true;
            case "lvgl-dropdown":
                source.AppendLine("    obj = lv_dropdown_create(lv_scr_act());");
                source.AppendLine($"    lv_dropdown_set_options(obj, \"{items}\");");
                return true;
            case "lvgl-image":
                source.AppendLine("    obj = lv_img_create(lv_scr_act());");
                return true;
            case "lvgl-roller":
                source.AppendLine("    obj = lv_roller_create(lv_scr_act());");
                source.AppendLine($"    lv_roller_set_options(obj, \"{items}\", LV_ROLLER_MODE_NORMAL);");
                return true;
            case "lvgl-slider":
                source.AppendLine("    obj = lv_slider_create(lv_scr_act());");
                source.AppendLine($"    lv_slider_set_value(obj, {value}, LV_ANIM_OFF);");
                return true;
            case "lvgl-switch":
                source.AppendLine("    obj = lv_switch_create(lv_scr_act());");
                if (checkedValue)
                {
                    source.AppendLine("    lv_obj_add_state(obj, LV_STATE_CHECKED);");
                }
                return true;
            case "lvgl-table":
                source.AppendLine("    obj = lv_table_create(lv_scr_act());");
                source.AppendLine($"    lv_table_set_cell_value(obj, 0, 0, \"{text}\");");
                return true;
            case "lvgl-textarea":
                source.AppendLine("    obj = lv_textarea_create(lv_scr_act());");
                source.AppendLine($"    lv_textarea_set_text(obj, \"{text}\");");
                return true;
            default:
                return false;
        }
    }

    private static void AppendAdvancedLvglWidget(StringBuilder source, DesignerControl control, string text, int value, int index, FormColors colors)
    {
        switch (control.WidgetTypeId)
        {
            case "lvgl-animimg":
                source.AppendLine("    obj = lv_animimg_create(lv_scr_act());");
                break;
            case "lvgl-calendar":
                source.AppendLine("    obj = lv_calendar_create(lv_scr_act());");
                break;
            case "lvgl-chart":
                source.AppendLine("    obj = lv_chart_create(lv_scr_act());");
                break;
            case "lvgl-color-wheel":
                source.AppendLine("    obj = lv_colorwheel_create(lv_scr_act(), true);");
                break;
            case "lvgl-image-button":
                source.AppendLine("    obj = lv_imgbtn_create(lv_scr_act());");
                break;
            case "lvgl-keyboard":
                source.AppendLine("    obj = lv_keyboard_create(lv_scr_act());");
                break;
            case "lvgl-led":
                source.AppendLine("    obj = lv_led_create(lv_scr_act());");
                source.AppendLine($"    lv_led_set_brightness(obj, {Math.Clamp(value * 255 / 100, 0, 255)});");
                break;
            case "lvgl-list":
                source.AppendLine("    obj = lv_list_create(lv_scr_act());");
                foreach (var option in ReadOptions(control, "items", "Item 1\nItem 2"))
                {
                    source.AppendLine($"    lv_list_add_btn(obj, NULL, \"{colors.Escape(option)}\");");
                }
                break;
            case "lvgl-menu":
                source.AppendLine("    obj = lv_menu_create(lv_scr_act());");
                source.AppendLine("    child = lv_menu_page_create(obj, \"Menu\");");
                source.AppendLine($"    label = lv_label_create(child);");
                source.AppendLine($"    lv_label_set_text(label, \"{text}\");");
                break;
            case "lvgl-meter":
                source.AppendLine("    obj = lv_meter_create(lv_scr_act());");
                break;
            case "lvgl-message-box":
                source.AppendLine(
                    $"    obj = lv_msgbox_create(lv_scr_act(), \"Message\", \"{text}\", xMessageButtons{index}, true);");
                break;
            case "lvgl-span":
                source.AppendLine("    obj = lv_spangroup_create(lv_scr_act());");
                source.AppendLine($"    lv_span_set_text(lv_spangroup_new_span(obj), \"{text}\");");
                break;
            case "lvgl-spinbox":
                source.AppendLine("    obj = lv_spinbox_create(lv_scr_act());");
                source.AppendLine($"    lv_spinbox_set_value(obj, {value});");
                break;
            case "lvgl-spinner":
                source.AppendLine("    obj = lv_spinner_create(lv_scr_act(), 1000U, 60U);");
                break;
            case "lvgl-tabview":
                source.AppendLine("    obj = lv_tabview_create(lv_scr_act(), LV_DIR_TOP, 24);");
                foreach (var option in ReadOptions(control, "items", "Tab 1\nTab 2"))
                {
                    source.AppendLine(
                        $"    child = lv_tabview_add_tab(obj, \"{colors.Escape(option)}\");");
                }
                break;
            case "lvgl-tileview":
                source.AppendLine("    obj = lv_tileview_create(lv_scr_act());");
                source.AppendLine("    child = lv_tileview_add_tile(obj, 0, 0, LV_DIR_ALL);");
                break;
            case "lvgl-window":
                source.AppendLine("    obj = lv_win_create(lv_scr_act(), 24);");
                source.AppendLine($"    label = lv_label_create(obj);");
                source.AppendLine($"    lv_label_set_text(label, \"{text}\");");
                break;
            default:
                throw new NotSupportedException(
                    $"Widget '{control.WidgetTypeId}' has no Hercules LVGL generator.");
        }
    }

    private static IReadOnlyList<string> ReadOptions(
        DesignerControl control,
        string propertyName,
        string fallback)
    {
        var rawValue = control.Properties.GetValueOrDefault(propertyName) ?? fallback;
        return rawValue
            .Replace("\r\n", "\n", StringComparison.Ordinal)
            .Split('\n', StringSplitOptions.RemoveEmptyEntries | StringSplitOptions.TrimEntries);
    }

    private static int ReadPropertyInteger(
        DesignerControl control,
        string propertyName,
        int fallback)
    {
        var value = control.Properties.GetValueOrDefault(propertyName);
        return int.TryParse(value, NumberStyles.Integer, CultureInfo.InvariantCulture, out var result)
            ? result
            : fallback;
    }

    private static uint ReadColorHex(
        DesignerControl control,
        string propertyName,
        uint fallback)
    {
        var value = control.Properties.GetValueOrDefault(propertyName);
        if (!ClassicMacRgbColor.TryParse(value, out var color))
        {
            return fallback;
        }

        return (uint)((color.Red << 16) | (color.Green << 8) | color.Blue);
    }

    private static int ReadPercentage(DesignerControl control, string propertyName)
    {
        var value = control.Properties.GetValueOrDefault(propertyName) ?? "0";
        if (!int.TryParse(value, NumberStyles.Integer, CultureInfo.InvariantCulture, out var result))
        {
            throw new ArgumentException(
                $"Control '{control.Id}' has an invalid '{propertyName}' value.");
        }
        return result;
    }

    private static int ToPixel(double value) =>
        checked((int)Math.Round(value, MidpointRounding.AwayFromZero));

    private readonly record struct FormColors(bool OnPaper)
    {
        private static readonly Regex ColorCalls = new(@"lv_color_(?:black\(\)|hex\(0x(?:FFFFFF|000000|00000F)\))",
            RegexOptions.CultureInvariant);

        public uint Hex(uint value) => OnPaper ? value switch
        {
            0xFFFFFF or 0x00000F => 0x000000,
            0x000000 => 0xFFFFFF,
            _ => value,
        } : value;

        // The former mono pass also affected these exact calls in escaped labels, options and handler calls.
        public string Escape(string value)
        {
            var escaped = EscapeCString(value);
            return OnPaper ? ColorCalls.Replace(escaped, static match => match.Value switch
            {
                "lv_color_black()" => "lv_color_white()",
                "lv_color_hex(0x000000)" => "lv_color_hex(0xFFFFFF)",
                _ => "lv_color_hex(0x000000)",
            }) : escaped;
        }

        public string EventHandler(string name) => OnPaper && name == "lv_color_black" ? "lv_color_white" : name;
    }

    private static string EscapeCString(string value) =>
        value.Replace("\\", "\\\\", StringComparison.Ordinal)
            .Replace("\"", "\\\"", StringComparison.Ordinal)
            .Replace("\r", "\\r", StringComparison.Ordinal)
            .Replace("\n", "\\n", StringComparison.Ordinal)
            .Replace("\t", "\\t", StringComparison.Ordinal);

    private static void ValidateText(string value, string parameterName)
    {
        if (value.Length > 80 ||
            value.Any(character => character < 0x20 || character > 0x7e))
        {
            throw new ArgumentException(
                "DOS GUI text must contain at most 80 printable ASCII characters.",
                parameterName);
        }
    }

    private static string GenerateTaskHeader() =>
        SourceTemplate.Read("dos_gui_task.h") + Environment.NewLine;

    private static string GenerateUserEventsSource(IReadOnlyList<string> handlers)
    {
        var source = new StringBuilder();
        source.AppendLine("#include \"user_events.h\"");
        source.AppendLine();
        source.AppendLine("#ifndef FREERTOSX86_USER_APP");
        source.AppendLine("void user_app_init(void)");
        source.AppendLine("{");
        source.AppendLine("}");
        source.AppendLine();
        source.AppendLine("void user_app_poll(void)");
        source.AppendLine("{");
        source.AppendLine("}");
        source.AppendLine();
        source.AppendLine("void user_app_shutdown(void)");
        source.AppendLine("{");
        source.AppendLine("}");
        source.AppendLine("#endif");
        foreach (var handler in handlers)
        {
            source.AppendLine();
            source.AppendLine($"void {handler}(void)");
            source.AppendLine("{");
            source.AppendLine("    /* Add application-specific action here. */");
            source.AppendLine("}");
        }
        return source.ToString();
    }

    private static string GenerateUserEventsHeader(IReadOnlyList<string> handlers)
    {
        var source = new StringBuilder();
        source.AppendLine("#ifndef FREERTOSX86_USER_EVENTS_H");
        source.AppendLine("#define FREERTOSX86_USER_EVENTS_H");
        source.AppendLine("void user_app_init(void);");
        source.AppendLine("void user_app_poll(void);");
        source.AppendLine("void user_app_shutdown(void);");
        foreach (var handler in handlers)
        {
            source.AppendLine($"void {handler}(void);");
        }
        source.AppendLine("#endif");
        return source.ToString();
    }
}
