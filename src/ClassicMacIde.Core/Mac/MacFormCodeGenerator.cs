using System.Globalization;
using System.Text;
using System.Text.RegularExpressions;
using ClassicMacIde.Core.Common;
using ClassicMacIde.Core.Designer;
using ClassicMacIde.Core.Generation;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Mac;

public static partial class MacFormCodeGenerator
{
    private const int DialogResourceId = 128;
    private const int DialogTitleBarHeight = 20;
    private const int CompletionMarkerModuleCount = 7;
    private const int CompletionMarkerModuleSize = 3;
    private const int CompletionMarkerMargin = 8;
    private static readonly string[] CompletionMarker =
    [
        "1111111",
        "1000001",
        "1011101",
        "1010101",
        "1011101",
        "1000001",
        "1111111",
    ];
    // Retains the original checkout line ending inside the form's multiline literals.
    private const string CoreRawLineEnding = """


        """;

    public static GeneratedMacForm Generate(
        TargetProfile profile,
        string appName,
        string formTitle,
        IReadOnlyList<DesignerControl> controls) =>
        Generate(
            profile,
            appName,
            formTitle,
            "MainForm",
            controls,
            ClassicMacWidgetCatalog.CreateRegistry());

    /// <summary>Generates a Macintosh application form using the supplied widget catalog.</summary>
    public static GeneratedMacForm Generate(
        TargetProfile profile,
        string appName,
        string formTitle,
        IReadOnlyList<DesignerControl> controls,
        DesignerWidgetRegistry widgetRegistry)
        => Generate(profile, appName, formTitle, "MainForm", controls, widgetRegistry);

    /// <summary>Generates a form with the requested C type name for its main dialog handle.</summary>
    public static GeneratedMacForm Generate(
        TargetProfile profile,
        string appName,
        string formTitle,
        string formTypeName,
        IReadOnlyList<DesignerControl> controls,
        DesignerWidgetRegistry widgetRegistry,
        IReadOnlyList<DesignerNonVisualComponent>? components = null,
        DesignerNonVisualComponentRegistry? componentRegistry = null,
        MacFormProperties? formProperties = null,
        MacApplicationInfo? applicationInfo = null)
    {
        ArgumentNullException.ThrowIfNull(profile);
        ArgumentException.ThrowIfNullOrWhiteSpace(appName);
        applicationInfo?.Validate();
        ArgumentException.ThrowIfNullOrWhiteSpace(formTitle);
        ArgumentException.ThrowIfNullOrWhiteSpace(formTypeName);
        ArgumentNullException.ThrowIfNull(controls);
        ArgumentNullException.ThrowIfNull(widgetRegistry);
        components ??= Array.Empty<DesignerNonVisualComponent>();
        componentRegistry ??= ClassicMacNonVisualComponentCatalog.CreateRegistry();
        formProperties ??= new MacFormProperties();
        formProperties.ValidateFor(profile);

        if (!AppNamePattern().IsMatch(appName))
        {
            throw new ArgumentException(
                "Application name must start with a letter and contain only letters, digits, or underscores.",
                nameof(appName));
        }

        if (!ClassicMacCIdentifier.IsValid(formTypeName))
        {
            throw new ArgumentException(
                "Form type name must be a C identifier with at most 31 letters, digits, or underscores.",
                nameof(formTypeName));
        }

        if (controls.Count > short.MaxValue)
        {
            throw new ArgumentException(
                "The form exceeds the Classic Macintosh dialog item limit.",
                nameof(controls));
        }

        var uniqueIds = ValidateFormControls(profile, controls, widgetRegistry, formProperties);
        ValidateFormComponents(components, componentRegistry, uniqueIds);

        var selectedRadioGroups = controls
            .Where(control =>
                control.WidgetTypeId == "radio-button" &&
                bool.TryParse(
                    control.Properties.GetValueOrDefault("selected"),
                    out var selected) &&
                selected)
            .GroupBy(
                control => control.Properties.GetValueOrDefault("group") ?? "default",
                StringComparer.Ordinal);
        var duplicateRadioGroup = selectedRadioGroups.FirstOrDefault(group => group.Count() > 1);
        if (duplicateRadioGroup is not null)
        {
            throw new ArgumentException(
                $"Radio group '{duplicateRadioGroup.Key}' can have at most one initially selected item.",
                nameof(controls));
        }

        ValidateRezString(formTitle, nameof(formTitle));
        ValidateAlerts(components);
        ValidateStandardMenus(components);
        foreach (var preferences in components.Where(component => component.ComponentTypeId == "preferences"))
        {
            MacPreferencesComponentCodeGenerator.Validate(preferences);
        }

        return new GeneratedMacForm(
            GenerateCSource(
                profile,
                formTitle,
                formTypeName,
                controls,
                widgetRegistry,
                components,
                componentRegistry,
                formProperties),
            GenerateHeaderSource(
                formTypeName,
                controls,
                widgetRegistry,
                profile,
                components,
                componentRegistry),
            GenerateResourceSource(
                profile,
                appName,
                formTitle,
                formTypeName,
                controls,
                widgetRegistry,
                components,
                componentRegistry,
                formProperties,
                applicationInfo),
            GenerateCMakeLists(appName, applicationInfo),
            CreateMainSource());
    }

    private static HashSet<string> ValidateFormControls(
        TargetProfile profile,
        IReadOnlyList<DesignerControl> controls,
        DesignerWidgetRegistry widgetRegistry,
        MacFormProperties formProperties)
    {
        var clientWidth = formProperties.GetClientWidth(profile);
        var clientHeight = formProperties.GetClientHeight(profile);
        var uniqueIds = new HashSet<string>(StringComparer.Ordinal);
        foreach (var control in controls)
        {
            ArgumentNullException.ThrowIfNull(control);
            widgetRegistry.ValidateControl(control);
            if (!MacTestBridgeProtocol.IsValidControlId(control.Id))
            {
                throw new ArgumentException(
                    $"Control ID '{control.Id}' is not valid for the generated application and test protocol.",
                    nameof(controls));
            }
            if (!uniqueIds.Add(control.Id))
            {
                throw new ArgumentException(
                    $"Control ID '{control.Id}' is duplicated.",
                    nameof(controls));
            }

            if (!control.FitsWithin(clientWidth, clientHeight))
            {
                throw new ArgumentException(
                    $"Control '{control.Id}' is outside the {clientWidth} x {clientHeight} pixel form area.",
                    nameof(controls));
            }

            ValidateRezString(control.Text, nameof(controls));
        }
        return uniqueIds;
    }

    private static void ValidateFormComponents(
        IReadOnlyList<DesignerNonVisualComponent> components,
        DesignerNonVisualComponentRegistry componentRegistry,
        HashSet<string> uniqueIds)
    {
        foreach (var component in components)
        {
            ArgumentNullException.ThrowIfNull(component);
            componentRegistry.ValidateComponent(component);
            if (!uniqueIds.Add(component.Id))
            {
                throw new ArgumentException(
                    $"Control or component ID '{component.Id}' is duplicated.",
                    nameof(components));
            }

            if (component.ComponentTypeId == "menu-item")
            {
                var menuTitle = component.Properties.GetValueOrDefault("menuTitle") ?? string.Empty;
                var caption = component.Properties.GetValueOrDefault("caption") ?? string.Empty;
                ValidateRezString(menuTitle, nameof(components));
                ValidateRezString(caption, nameof(components));
                if (string.IsNullOrWhiteSpace(menuTitle) ||
                    string.IsNullOrWhiteSpace(caption))
                {
                    throw new ArgumentException(
                        $"Menu component '{component.Id}' requires a menu title and caption.",
                        nameof(components));
                }
            }
        }

        var duplicateSerialPort = components
            .Where(component => component.ComponentTypeId == "serial-port")
            .GroupBy(
                component => component.Properties.GetValueOrDefault("port") ?? "Modem",
                StringComparer.Ordinal)
            .FirstOrDefault(group => group.Count() > 1);
        if (duplicateSerialPort is not null)
        {
            throw new ArgumentException(
                $"Only one serial component may be assigned to the {duplicateSerialPort.Key} port.",
                nameof(components));
        }

        var serialPortIds = components
            .Where(component => component.ComponentTypeId == "serial-port")
            .Select(component => component.Id)
            .ToHashSet(StringComparer.Ordinal);
        foreach (var transfer in components.Where(
                     component => component.ComponentTypeId == "protocol-transfer"))
        {
            var serialPortId = transfer.Properties.GetValueOrDefault("serialPortId");
            if (string.IsNullOrWhiteSpace(serialPortId))
            {
                throw new ArgumentException(
                    $"Protocol component '{transfer.Id}' requires a serial component reference.",
                    nameof(components));
            }
            if (!serialPortIds.Contains(serialPortId))
            {
                throw new ArgumentException(
                    $"Protocol component '{transfer.Id}' references unknown serial component '{serialPortId}'.",
                    nameof(components));
            }
            if (transfer.Properties.GetValueOrDefault("protocol") == "Zmodem")
            {
                var fileName = transfer.Properties.GetValueOrDefault("fileName");
                if (string.IsNullOrWhiteSpace(fileName) ||
                    fileName.Length > 63 ||
                    fileName.Any(character => character < 0x20 || character > 0x7E))
                {
                    throw new ArgumentException(
                        $"ZMODEM component '{transfer.Id}' requires a printable ASCII file name of at most 63 characters.",
                        nameof(components));
                }
            }
        }
    }

    /// <summary>Returns whether a name can be used as the generated form's C type.</summary>
    public static bool IsValidFormTypeName(string? formTypeName) =>
        ClassicMacCIdentifier.IsValid(formTypeName);

    /// <summary>Creates the editable C entry-point and form-initialization hook template.</summary>
    public static string CreateMainSource() => ReadFormRawResource("mac_form_main.c");

    private static string ReadFormRawResource(string name)
    {
        var text = ReadMacRuntime(name);
        return text[..^1].ReplaceLineEndings(CoreRawLineEnding);
    }

    private static string GenerateCSource(
        TargetProfile profile,
        string formTitle,
        string formTypeName,
        IReadOnlyList<DesignerControl> controls,
        DesignerWidgetRegistry widgetRegistry,
        IReadOnlyList<DesignerNonVisualComponent> components,
        DesignerNonVisualComponentRegistry componentRegistry,
        MacFormProperties formProperties)
    {
        var titleBarHeight = formProperties.ShowTitleBar ? DialogTitleBarHeight : 0;
        var source = new StringBuilder();
        AppendFormPreamble(source, components);
        AppendFormControlDispatch(source, profile, formTypeName, controls, widgetRegistry, components, componentRegistry, titleBarHeight);
        source.Append(ReadMacRuntime("mac_form_bridge_io.c").ReplaceLineEndings(Environment.NewLine));
        AppendFormControlLookup(source, profile, controls, widgetRegistry, titleBarHeight);
        AppendFormBridgeMetadata(source, formTitle, controls);
        AppendFormBridgeRequest(source, profile, formTypeName, controls, widgetRegistry, components, componentRegistry, titleBarHeight);
        AppendFormControlLifecycle(source, profile, formTypeName, controls, widgetRegistry, components, componentRegistry, formProperties,
            titleBarHeight);
        AppendFormRunLoop(source, profile, formTypeName, controls, widgetRegistry, components, componentRegistry, formProperties,
            titleBarHeight);
        source.Append(ReadMacRuntime("mac_form_bridge_finish.c").ReplaceLineEndings(Environment.NewLine));
        AppendFormRuntimeSources(source, profile, formTypeName, components, componentRegistry);
        return source.ToString();
    }

    private static void AppendFormPreamble(
        StringBuilder source,
        IReadOnlyList<DesignerNonVisualComponent> components)
    {
        var timers = new StringBuilder();
        for (var timerIndex = 0; timerIndex < components.Count; timerIndex++)
        {
            if (components[timerIndex].ComponentTypeId == "timer")
            {
                MacTimerComponentCodeGenerator.AppendState(
                    timers, components[timerIndex], timerIndex + 1);
            }
        }

        source.Append(RenderMacRuntime("mac_form_preamble.c", new Dictionary<string, string>(StringComparer.Ordinal)
        {
            ["TIMERS"] = timers.ToString(),
        }));

        // The extracted file has a final LF. The legacy raw block ended before it.
        var debug = ReadMacRuntime("mac_form_debug_api.c");
        source.AppendLine(debug[..^1].ReplaceLineEndings(CoreRawLineEnding));
        AppendNonVisualComponentRuntimeDeclarations(source, components);
        source.AppendLine();
    }

    private static void AppendFormControlDispatch(
        StringBuilder source,
        TargetProfile profile,
        string formTypeName,
        IReadOnlyList<DesignerControl> controls,
        DesignerWidgetRegistry widgetRegistry,
        IReadOnlyList<DesignerNonVisualComponent> components,
        DesignerNonVisualComponentRegistry componentRegistry,
        int titleBarHeight)
    {
        var cases = new CodeWriter(Environment.NewLine);
        for (var index = 0; index < controls.Count; index++)
        {
            var control = controls[index];
            var definition = widgetRegistry.GetRequired(control.WidgetTypeId);
            if (!definition.IsInteractive)
            {
                continue;
            }

            cases.AppendInvariantLine($"        case {index + 1}:");
            if (control.Events.TryGetValue("OnClick", out var clickHandler))
            {
                cases.AppendInvariantLine(
                    $"            {clickHandler}(({formTypeName})dialog, item);");
            }
            else
            {
                cases.AppendInvariantLine(
                    $"            MacStudioUserControlClicked(dialog, MACSTUDIO_ID_{ComponentAccessorSuffix(control.Id).ToUpperInvariant()}, item);");
            }
            cases.AppendLine("            break;");
        }
        source.Append(RenderMacRuntime("mac_form_user_dispatch.c", new Dictionary<string, string>(StringComparer.Ordinal)
        {
            ["CASES"] = cases.ToString(),
        }));
        AppendNonVisualComponentEventDispatcher(
            source,
            formTypeName,
            components,
            componentRegistry);
        for (var index = 0; index < controls.Count; index++)
        {
            var control = controls[index];
            widgetRegistry.GetRequired(control.WidgetTypeId).CodeGenerator.AppendDeclarations(
                source,
                CreateCodeGenerationContext(
                    profile,
                    control,
                    index + 1,
                    index == controls.Count - 1,
                    titleBarHeight));
        }
        if (controls.Any(control =>
                control.Events.Keys.Any(eventId => eventId != "OnClick")))
        {
            throw new NotSupportedException(
                "The Macintosh runtime currently generates OnClick event bindings only.");
        }
        source.AppendLine();
    }

    private static void AppendFormControlLookup(
        StringBuilder source,
        TargetProfile profile,
        IReadOnlyList<DesignerControl> controls,
        DesignerWidgetRegistry widgetRegistry,
        int titleBarHeight)
    {
        var identifiers = new CodeWriter(Environment.NewLine);
        identifiers.AppendLine("static short BridgeControlItem(const char *id)");
        identifiers.AppendLine("{");
        for (var index = 0; index < controls.Count; index++)
        {
            identifiers.AppendInvariantLine(
                $"    if (strcmp(id, \"{EscapeCString(controls[index].Id)}\") == 0)");
            identifiers.AppendInvariantLine($"        return {index + 1};");
        }
        identifiers.AppendLine("    return 0;");
        identifiers.AppendLine("}");
        identifiers.AppendLine();
        identifiers.AppendLine("static const char *BridgeControlId(short item)");
        identifiers.AppendLine("{");
        identifiers.AppendLine("    switch (item)");
        identifiers.AppendLine("    {");
        for (var index = 0; index < controls.Count; index++)
        {
            identifiers.AppendInvariantLine($"        case {index + 1}:");
            identifiers.AppendInvariantLine(
                $"            return \"{EscapeCString(controls[index].Id)}\";");
        }
        identifiers.AppendLine("        default:");
        identifiers.AppendLine("            return \"\";");
        identifiers.AppendLine("    }");
        identifiers.AppendLine("}");
        identifiers.AppendLine();
        source.Append(identifiers.ToString());
        AppendPropertyAccessorFunctions(
            source,
            profile,
            controls,
            widgetRegistry,
            titleBarHeight);
    }

    private static void AppendFormBridgeMetadata(
        StringBuilder source,
        string formTitle,
        IReadOnlyList<DesignerControl> controls)
    {
        var metadata = new CodeWriter(Environment.NewLine);
        foreach (var control in controls)
        {
            metadata.AppendLine("    BridgeWriteRaw(\"CONTROL|\");");
            metadata.AppendInvariantLine(
                $"    BridgeWriteField(\"{EscapeCString(control.Id)}\");");
            metadata.AppendLine("    BridgeWriteRaw(\"|\");");
            metadata.AppendInvariantLine(
                $"    BridgeWriteField(\"{EscapeCString(control.WidgetTypeId)}\");");
            metadata.AppendLine("    BridgeWriteRaw(\"|\");");
            metadata.AppendInvariantLine(
                $"    BridgeWriteField(\"{EscapeCString(control.Text)}\");");
            metadata.AppendLine("    BridgeWriteRaw(\"|\");");
            metadata.AppendInvariantLine(
                $"    if (MacStudioGetControlBounds(gDesignerDialog, \"{EscapeCString(control.Id)}\", &bounds) != noErr)");
            metadata.AppendLine("    {");
            metadata.AppendLine("        BridgeWriteError(\"BOUNDS\", \"Could not read runtime control bounds\");");
            metadata.AppendLine("        return;");
            metadata.AppendLine("    }");
            metadata.AppendLine("    BridgeWriteNumber(bounds.left);");
            metadata.AppendLine("    BridgeWriteRaw(\"|\");");
            metadata.AppendLine("    BridgeWriteNumber(bounds.top);");
            metadata.AppendLine("    BridgeWriteRaw(\"|\");");
            metadata.AppendLine("    BridgeWriteNumber(bounds.right - bounds.left);");
            metadata.AppendLine("    BridgeWriteRaw(\"|\");");
            metadata.AppendLine("    BridgeWriteNumber(bounds.bottom - bounds.top);");
            metadata.AppendLine("    BridgeWriteLine();");
        }

        source.Append(RenderMacRuntime("mac_form_bridge_metadata.c", new Dictionary<string, string>(StringComparer.Ordinal)
        {
            ["VERSION"] = MacTestBridgeProtocol.VersionHeader,
            ["TITLE"] = EscapeCString(formTitle),
            ["CONTROLS"] = metadata.ToString(),
        }));
    }

    private static void AppendFormBridgeRequest(
        StringBuilder source,
        TargetProfile profile,
        string formTypeName,
        IReadOnlyList<DesignerControl> controls,
        DesignerWidgetRegistry widgetRegistry,
        IReadOnlyList<DesignerNonVisualComponent> components,
        DesignerNonVisualComponentRegistry componentRegistry,
        int titleBarHeight)
    {
        var widgets = new StringBuilder();
        for (var index = 0; index < controls.Count; index++)
        {
            var control = controls[index];
            widgets.AppendLine($"                case {index + 1}:");
            widgetRegistry.GetRequired(control.WidgetTypeId).CodeGenerator.AppendTestInteraction(
                widgets,
                CreateCodeGenerationContext(
                    profile,
                    control,
                    index + 1,
                    index == controls.Count - 1,
                    titleBarHeight));
            widgets.AppendLine("                    break;");
        }

        var timers = new StringBuilder();
        for (var index = 0; index < components.Count; index++)
        {
            if (components[index].ComponentTypeId == "timer")
            {
                componentRegistry.GetRequired("timer").CodeGenerator.AppendEventLoopHandling(
                    timers,
                    CreateComponentCodeGenerationContext(profile, components, index + 1, formTypeName));
            }
        }

        source.Append(RenderMacRuntime("mac_form_bridge_request.c", new Dictionary<string, string>(StringComparer.Ordinal)
        {
            ["VERSION"] = MacTestBridgeProtocol.VersionHeader,
            ["WIDGETS"] = widgets.ToString(),
            ["TIMERS"] = timers.ToString(),
        }));
    }

    private static void AppendFormControlLifecycle(
        StringBuilder source,
        TargetProfile profile,
        string formTypeName,
        IReadOnlyList<DesignerControl> controls,
        DesignerWidgetRegistry widgetRegistry,
        IReadOnlyList<DesignerNonVisualComponent> components,
        DesignerNonVisualComponentRegistry componentRegistry,
        MacFormProperties formProperties,
        int titleBarHeight)
    {
        var items = new CodeWriter(Environment.NewLine);
        for (var item = 1; item <= controls.Count; item++)
        {
            items.AppendInvariantLine($"        case {item}:");
            items.AppendLine("            return 0;");
        }

        source.Append(RenderMacRuntime("mac_form_control_choice.c", new Dictionary<string, string>(StringComparer.Ordinal)
        {
            ["ITEMS"] = items.ToString(),
        }));
        AppendRadioGroupSelectionFunction(source, controls);
        source.AppendLine("static void CleanupDesignerWidgets(DialogPtr dialog)");
        source.AppendLine("{");
        for (var index = 0; index < controls.Count; index++)
        {
            var control = controls[index];
            widgetRegistry.GetRequired(control.WidgetTypeId).CodeGenerator.AppendCleanup(
                source,
                CreateCodeGenerationContext(
                    profile,
                    control,
                    index + 1,
                    index == controls.Count - 1,
                    titleBarHeight));
        }
        for (var index = 0; index < components.Count; index++)
        {
            componentRegistry.GetRequired(components[index].ComponentTypeId)
                .CodeGenerator.AppendCleanup(
                    source,
                    CreateComponentCodeGenerationContext(
                        profile,
                        components,
                        index + 1,
                        formTypeName));
        }
        AppendNonVisualComponentCleanup(source, components);
        source.AppendLine("}");
        source.AppendLine();
        AppendCompletionMarkerFunction(source, profile, formProperties);
        AppendAlertFunctions(source, components);
        AppendMenuChoiceHandler(source, components, componentRegistry);
    }

    private static void AppendFormRunLoop(
        StringBuilder source,
        TargetProfile profile,
        string formTypeName,
        IReadOnlyList<DesignerControl> controls,
        DesignerWidgetRegistry widgetRegistry,
        IReadOnlyList<DesignerNonVisualComponent> components,
        DesignerNonVisualComponentRegistry componentRegistry,
        MacFormProperties formProperties,
        int titleBarHeight)
    {
        var menus = new StringBuilder();
        AppendMenuInstallation(menus, components);

        var initialization = new StringBuilder();
        for (var index = 0; index < controls.Count; index++)
        {
            var control = controls[index];
            widgetRegistry.GetRequired(control.WidgetTypeId).CodeGenerator.AppendInitialization(
                initialization,
                CreateCodeGenerationContext(
                    profile,
                    control,
                    index + 1,
                    index == controls.Count - 1,
                    titleBarHeight));
        }
        for (var index = 0; index < components.Count; index++)
        {
            componentRegistry.GetRequired(components[index].ComponentTypeId)
                .CodeGenerator.AppendInitialization(
                    initialization,
                    CreateComponentCodeGenerationContext(
                        profile,
                        components,
                        index + 1,
                        formTypeName));
        }

        var poll = new CodeWriter(Environment.NewLine);
        poll.AppendLine(
            components.Any(component => component.ComponentTypeId == "timer")
                ? "        WaitNextEvent(everyEvent, &event, 1, NULL);"
                : "        WaitNextEvent(everyEvent, &event, 30, NULL);");

        var events = new StringBuilder();
        AppendFormWindowEventHandling(events, profile, formProperties);
        AppendMenuEventLoopHandling(events, components, componentRegistry);
        AppendSerialPortEventPolling(events, components, componentRegistry);
        for (var index = 0; index < components.Count; index++)
        {
            componentRegistry.GetRequired(components[index].ComponentTypeId)
                .CodeGenerator.AppendEventLoopHandling(
                    events,
                    CreateComponentCodeGenerationContext(
                        profile,
                        components,
                        index + 1,
                        formTypeName));
        }

        var widgetEvents = new StringBuilder();
        for (var index = 0; index < controls.Count; index++)
        {
            var control = controls[index];
            widgetRegistry.GetRequired(control.WidgetTypeId).CodeGenerator.AppendEventHandling(
                widgetEvents,
                CreateCodeGenerationContext(
                    profile,
                    control,
                    index + 1,
                    index == controls.Count - 1,
                    titleBarHeight));
        }

        var testInteractions = new StringBuilder();
        for (var index = 0; index < controls.Count; index++)
        {
            var control = controls[index];
            testInteractions.AppendLine(CultureInfo.InvariantCulture, $"            case {index + 1}:");
            widgetRegistry.GetRequired(control.WidgetTypeId).CodeGenerator.AppendTestInteraction(
                testInteractions,
                CreateCodeGenerationContext(
                    profile,
                    control,
                    index + 1,
                    index == controls.Count - 1,
                    titleBarHeight));
            testInteractions.AppendLine("                break;");
        }

        source.Append(RenderMacRuntime("mac_form_run.c", new Dictionary<string, string>(StringComparer.Ordinal)
        {
            ["MENUS"] = menus.ToString(),
            ["DIALOG_ID"] = DialogResourceId.ToString(CultureInfo.InvariantCulture),
            ["INITIALIZATION"] = initialization.ToString(),
            ["FORM_TYPE"] = formTypeName,
            ["POLL"] = poll.ToString(),
            ["EVENTS"] = events.ToString(),
            ["WIDGET_EVENTS"] = widgetEvents.ToString(),
            ["TEST_INTERACTIONS"] = testInteractions.ToString(),
        }));
    }

    private static void AppendFormRuntimeSources(
        StringBuilder source,
        TargetProfile profile,
        string formTypeName,
        IReadOnlyList<DesignerNonVisualComponent> components,
        DesignerNonVisualComponentRegistry componentRegistry)
    {
        for (var index = 0; index < components.Count; index++)
        {
            componentRegistry.GetRequired(components[index].ComponentTypeId)
                .CodeGenerator.AppendSource(
                    source,
                    CreateComponentCodeGenerationContext(
                        profile,
                        components,
                        index + 1,
                        formTypeName));
        }
        AppendNonVisualComponentRuntimeSource(source, components, componentRegistry);
    }

    private static void AppendRadioGroupSelectionFunction(
        StringBuilder source,
        IReadOnlyList<DesignerControl> controls)
    {
        source.AppendLine("static void ApplyRadioGroupSelection(short item)");
        source.AppendLine("{");
        foreach (var (control, index) in controls.Select((control, index) => (control, index)))
        {
            if (control.WidgetTypeId != "radio-button")
            {
                continue;
            }

            var group = control.Properties.GetValueOrDefault("group") ?? "default";
            source.AppendLine($"    if (item == {index + 1})");
            source.AppendLine("    {");
            foreach (var (candidate, candidateIndex) in controls
                         .Select((candidate, candidateIndex) => (candidate, candidateIndex))
                         .Where(candidate =>
                             candidate.candidate.WidgetTypeId == "radio-button" &&
                             string.Equals(
                                 candidate.candidate.Properties.GetValueOrDefault("group") ??
                                     "default",
                                 group,
                                 StringComparison.Ordinal)))
            {
                source.AppendLine("        {");
                source.AppendLine("        short itemType;");
                source.AppendLine("        Handle itemHandle;");
                source.AppendLine("        Rect itemBounds;");
                source.AppendLine(
                    $"        GetDialogItem(gDesignerDialog, {candidateIndex + 1}, &itemType, &itemHandle, &itemBounds);");
                source.AppendLine(
                    $"        SetControlValue((ControlHandle)itemHandle, item == {candidateIndex + 1} ? 1 : 0);");
                source.AppendLine("        }");
            }
            source.AppendLine("    }");
        }
        source.AppendLine("}");
        source.AppendLine();
    }

    private static void AppendCompletionMarkerFunction(
        StringBuilder source,
        TargetProfile profile,
        MacFormProperties formProperties)
    {
        var dialogClientWidth = formProperties.GetClientWidth(profile) + 2;
        var dialogClientHeight = formProperties.GetClientHeight(profile) + 2;
        var markerSize = CompletionMarkerModuleCount * CompletionMarkerModuleSize;
        var markerLeft = dialogClientWidth - markerSize - CompletionMarkerMargin;
        var markerTop = dialogClientHeight - markerSize - CompletionMarkerMargin;
        if (markerLeft < 0 || markerTop < 0)
        {
            throw new ArgumentException(
                "The target screen is too small to display the test completion marker.",
                nameof(profile));
        }

        source.AppendLine("static void DrawTestCompletionMarker(DialogPtr dialog)");
        source.AppendLine("{");
        source.AppendLine("    static const unsigned char marker[7][7] =");
        source.AppendLine("    {");
        foreach (var row in CompletionMarker)
        {
            source.AppendLine($"        {{ {string.Join(", ", row.Select(bit => bit == '1' ? "1" : "0"))} }},");
        }
        source.AppendLine("    };");
        source.AppendLine("    Rect cell;");
        source.AppendLine("    short row;");
        source.AppendLine("    short column;");
        source.AppendLine("    SetPort((GrafPtr)dialog);");
        source.AppendLine("    for (row = 0; row < 7; row++)");
        source.AppendLine("    {");
        source.AppendLine("        for (column = 0; column < 7; column++)");
        source.AppendLine("        {");
        source.AppendLine(
            $"            SetRect(&cell, {markerLeft} + column * {CompletionMarkerModuleSize}, {markerTop} + row * {CompletionMarkerModuleSize}, {markerLeft} + (column + 1) * {CompletionMarkerModuleSize}, {markerTop} + (row + 1) * {CompletionMarkerModuleSize});");
        source.AppendLine("            ForeColor(marker[row][column] ? blackColor : whiteColor);");
        source.AppendLine("            PaintRect(&cell);");
        source.AppendLine("        }");
        source.AppendLine("    }");
        source.AppendLine("}");
        source.AppendLine();
    }

    private static void AppendFormWindowEventHandling(
        StringBuilder source,
        TargetProfile profile,
        MacFormProperties formProperties)
    {
        if (!formProperties.ShowTitleBar)
        {
            return;
        }

        source.AppendLine("        if (event.what == mouseDown)");
        source.AppendLine("        {");
        source.AppendLine("            WindowPtr clickedWindow = NULL;");
        source.AppendLine("            short windowPart = FindWindow(event.where, &clickedWindow);");
        source.AppendLine("            if (clickedWindow == (WindowPtr)dialog)");
        source.AppendLine("            {");
        if (formProperties.Movable ||
            formProperties.Resizable ||
            formProperties.HasCloseBox ||
            formProperties.HasZoomBox)
        {
            source.AppendLine("                if (windowPart == inDrag)");
            source.AppendLine("                {");
            source.AppendLine(
                "                    DragWindow((WindowPtr)dialog, event.where, &qd.screenBits.bounds);");
            source.AppendLine("                    continue;");
            source.AppendLine("                }");
        }
        if (formProperties.Resizable)
        {
            source.AppendLine("                if (windowPart == inGrow)");
            source.AppendLine("                {");
            source.AppendLine("                    Rect growBounds;");
            source.AppendLine("                    long growResult;");
            source.AppendLine(
                $"                    SetRect(&growBounds, 100, 60, {profile.ScreenWidth}, {profile.ScreenHeight});");
            source.AppendLine(
                "                    growResult = GrowWindow((WindowPtr)dialog, event.where, &growBounds);");
            source.AppendLine("                    if (growResult != 0)");
            source.AppendLine(
                "                        SizeWindow((WindowPtr)dialog, LoWord(growResult), HiWord(growResult), true);");
            source.AppendLine("                    continue;");
            source.AppendLine("                }");
        }
        if (formProperties.HasZoomBox)
        {
            source.AppendLine(
                "                if (windowPart == inZoomIn || windowPart == inZoomOut)");
            source.AppendLine("                {");
            source.AppendLine(
                "                    if (TrackBox((WindowPtr)dialog, event.where, windowPart))");
            source.AppendLine(
                "                        ZoomWindow((WindowPtr)dialog, windowPart, true);");
            source.AppendLine("                    continue;");
            source.AppendLine("                }");
        }
        if (formProperties.HasCloseBox)
        {
            source.AppendLine("                if (windowPart == inGoAway)");
            source.AppendLine("                {");
            source.AppendLine(
                "                    if (TrackGoAway((WindowPtr)dialog, event.where))");
            source.AppendLine("                        formRunning = 0;");
            source.AppendLine("                    continue;");
            source.AppendLine("                }");
        }
        source.AppendLine("            }");
        source.AppendLine("        }");
    }

    private static string GenerateHeaderSource(
        string formTypeName,
        IReadOnlyList<DesignerControl> controls,
        DesignerWidgetRegistry widgetRegistry,
        TargetProfile profile,
        IReadOnlyList<DesignerNonVisualComponent> components,
        DesignerNonVisualComponentRegistry componentRegistry)
    {
        var source = new StringBuilder();
        source.AppendLine("#ifndef MACSTUDIO_DESIGNER_FORM_H");
        source.AppendLine("#define MACSTUDIO_DESIGNER_FORM_H");
        source.AppendLine();
        source.AppendLine("#include <Dialogs.h>");
        source.AppendLine("#include <Quickdraw.h>");
        source.AppendLine();
        source.AppendLine($"typedef DialogPtr {formTypeName};");
        source.AppendLine();
        source.AppendLine("/** Runs the generated form event loop and returns its result. */");
        source.AppendLine("int MacStudioRunForm(void);");
        source.AppendLine("/** Sends a bounded printable debug record to the running MacStudio Agent. */");
        source.AppendLine("OSErr MacStudioDebugLog(unsigned char severity, const char *message);");
        source.AppendLine("/** Called after the form and all designer widgets are initialized. */");
        source.AppendLine($"void MacStudioFormDidLoad({formTypeName} form);");
        source.AppendLine();
        source.AppendLine("/** Reads Pascal text from a text-bearing control by stable ID. */");
        source.AppendLine(
            "short MacStudioGetControlText(DialogPtr dialog, const char *controlId, unsigned char *text);");
        source.AppendLine("/** Updates Pascal text on a text-bearing control by stable ID. */");
        source.AppendLine(
            "short MacStudioSetControlText(DialogPtr dialog, const char *controlId, const unsigned char *text);");
        source.AppendLine("/** Gets a checkbox/radio state, popup/list selection, or scrollbar value. */");
        source.AppendLine(
            "short MacStudioGetControlValue(DialogPtr dialog, const char *controlId, short *value);");
        source.AppendLine("/** Sets a checkbox/radio state, popup/list selection, or scrollbar value. */");
        source.AppendLine(
            "short MacStudioSetControlValue(DialogPtr dialog, const char *controlId, short value);");
        source.AppendLine("/** Gets control bounds relative to the form's content area. */");
        source.AppendLine(
            "short MacStudioGetControlBounds(DialogPtr dialog, const char *controlId, Rect *bounds);");
        source.AppendLine("/** Sets control bounds relative to the form's content area. */");
        source.AppendLine(
            "short MacStudioSetControlBounds(DialogPtr dialog, const char *controlId, const Rect *bounds);");
        source.AppendLine();

        for (var index = 0; index < controls.Count; index++)
        {
            var control = controls[index];
            var definition = widgetRegistry.GetRequired(control.WidgetTypeId);
            var suffix = ComponentAccessorSuffix(control.Id);
            source.AppendLine(
                $"#define MACSTUDIO_ID_{suffix.ToUpperInvariant()} \"{EscapeCString(control.Id)}\"");
            source.AppendLine(
                $"/** Stable-ID accessor set for the {definition.DisplayName} instance '{control.Id}'. */");
            source.AppendLine(
                $"short MacStudioGet{suffix}Bounds(DialogPtr dialog, Rect *bounds);");
            source.AppendLine(
                $"short MacStudioSet{suffix}Bounds(DialogPtr dialog, const Rect *bounds);");
            if (definition.SupportsTextAccess)
            {
                source.AppendLine(
                    $"short MacStudioGet{suffix}Text(DialogPtr dialog, unsigned char *text);");
                source.AppendLine(
                    $"short MacStudioSet{suffix}Text(DialogPtr dialog, const unsigned char *text);");
            }
            if (definition.SupportsValueAccess)
            {
                source.AppendLine(
                    $"short MacStudioGet{suffix}Value(DialogPtr dialog, short *value);");
                source.AppendLine(
                    $"short MacStudioSet{suffix}Value(DialogPtr dialog, short value);");
            }
            source.AppendLine();
        }
        if (controls.Any(control => control.WidgetTypeId == "list-box"))
        {
            source.AppendLine(
                "/** Returns the selected list row (zero-based), or -1 if none is selected. */");
            source.AppendLine(
                "short MacStudioGetListBoxSelection(DialogPtr dialog, const char *controlId, short *row);");
            source.AppendLine(
                "/** Replaces list-box rows with Pascal strings; itemCount is limited to 128. */");
            source.AppendLine(
                "short MacStudioSetListBoxItems(DialogPtr dialog, const char *controlId, const unsigned char *const *items, short itemCount);");
            source.AppendLine();
        }

        for (var index = 0; index < components.Count; index++)
        {
            componentRegistry.GetRequired(components[index].ComponentTypeId)
                .CodeGenerator.AppendHeaderDeclarations(
                    source,
                    CreateComponentCodeGenerationContext(
                        profile,
                        components,
                        index + 1,
                        formTypeName));
        }
        AppendNonVisualComponentHeaderDeclarations(source, components);
        foreach (var component in components)
        {
            source.AppendLine(
                $"#define MACSTUDIO_COMPONENT_{component.Id.ToUpperInvariant()} \"{EscapeCString(component.Id)}\"");
        }
        if (components.Count > 0)
        {
            source.AppendLine();
        }

        foreach (var handlerName in controls
                     .SelectMany(control => control.Events.Values)
                     .Concat(components.SelectMany(component => component.Events.Values))
                     .Distinct(StringComparer.Ordinal))
        {
            source.AppendLine($"void {handlerName}({formTypeName} form, short item);");
        }
        if (controls.Any(control => control.Events.Count > 0) ||
            components.Any(component => component.Events.Count > 0))
        {
            source.AppendLine();
        }

        source.AppendLine(
            $"void MacStudioUserControlClicked({formTypeName} form, const char *controlId, short item);");
        source.AppendLine();
        AppendAlertDeclarations(source, components);
        source.AppendLine("#endif");
        return source.ToString();
    }

    private static void AppendControlBoundsAccessor(
        StringBuilder source,
        int titleBarHeight)
    {
        source.AppendLine("short MacStudioGetControlBounds(DialogPtr dialog, const char *controlId, Rect *bounds)");
        source.AppendLine("{");
        source.AppendLine("    short item;");
        source.AppendLine("    short itemType;");
        source.AppendLine("    Handle itemHandle;");
        source.AppendLine("    if (dialog == NULL || controlId == NULL || bounds == NULL)");
        source.AppendLine("        return paramErr;");
        source.AppendLine("    item = BridgeControlItem(controlId);");
        source.AppendLine("    if (item == 0)");
        source.AppendLine("        return paramErr;");
        source.AppendLine("    GetDialogItem(dialog, item, &itemType, &itemHandle, bounds);");
        source.AppendLine($"    bounds->top -= {titleBarHeight};");
        source.AppendLine($"    bounds->bottom -= {titleBarHeight};");
        source.AppendLine("    return noErr;");
        source.AppendLine("}");
        source.AppendLine();
    }

    private static void AppendControlBoundsSetter(
        StringBuilder source,
        TargetProfile profile,
        IReadOnlyList<DesignerControl> controls,
        DesignerWidgetRegistry widgetRegistry,
        int titleBarHeight)
    {
        source.AppendLine("short MacStudioSetControlBounds(DialogPtr dialog, const char *controlId, const Rect *bounds)");
        source.AppendLine("{");
        source.AppendLine("    short item;");
        source.AppendLine("    short itemType;");
        source.AppendLine("    Handle itemHandle;");
        source.AppendLine("    Rect oldBounds;");
        source.AppendLine("    Rect itemBounds;");
        source.AppendLine("    GrafPtr previousPort;");
        source.AppendLine("    short result = noErr;");
        source.AppendLine("    if (dialog == NULL || controlId == NULL || bounds == NULL)");
        source.AppendLine("        return paramErr;");
        source.AppendLine(
            $"    if (bounds->left < 0 || bounds->top < 0 || bounds->right <= bounds->left || bounds->bottom <= bounds->top || bounds->right > {profile.ScreenWidth - 50} || bounds->bottom > {profile.ScreenHeight - 80})");
        source.AppendLine("        return paramErr;");
        source.AppendLine("    item = BridgeControlItem(controlId);");
        source.AppendLine("    if (item == 0)");
        source.AppendLine("        return paramErr;");
        source.AppendLine("    GetDialogItem(dialog, item, &itemType, &itemHandle, &oldBounds);");
        source.AppendLine("    if (itemHandle == NULL && (itemType & ctrlItem) != 0)");
        source.AppendLine("        return paramErr;");
        source.AppendLine("    itemBounds = *bounds;");
        source.AppendLine($"    itemBounds.top += {titleBarHeight};");
        source.AppendLine($"    itemBounds.bottom += {titleBarHeight};");
        source.AppendLine("    GetPort(&previousPort);");
        source.AppendLine("    SetPort((GrafPtr)dialog);");
        source.AppendLine("    if ((itemType & ctrlItem) != 0)");
        source.AppendLine("    {");
        source.AppendLine(
            "        MoveControl((ControlHandle)itemHandle, itemBounds.left, itemBounds.top);");
        source.AppendLine(
            "        SizeControl((ControlHandle)itemHandle, (short)(itemBounds.right - itemBounds.left), (short)(itemBounds.bottom - itemBounds.top));");
        source.AppendLine(
            "        SetDialogItem(dialog, item, itemType, itemHandle, &itemBounds);");
        source.AppendLine("    }");
        source.AppendLine("    else");
        source.AppendLine("        SetDialogItem(dialog, item, itemType, itemHandle, &itemBounds);");
        source.AppendLine("    switch (item)");
        source.AppendLine("    {");
        for (var index = 0; index < controls.Count; index++)
        {
            var control = controls[index];
            source.AppendLine($"        case {index + 1}:");
            widgetRegistry.GetRequired(control.WidgetTypeId).CodeGenerator
                .AppendControlBoundsSetter(
                    source,
                    CreateCodeGenerationContext(
                        profile,
                        control,
                        index + 1,
                        index == controls.Count - 1,
                        titleBarHeight));
            source.AppendLine("            break;");
        }
        source.AppendLine("        default:");
        source.AppendLine("            result = paramErr;");
        source.AppendLine("            break;");
        source.AppendLine("    }");
        source.AppendLine("    if (result == noErr)");
        source.AppendLine("    {");
        source.AppendLine("        InvalRect(&oldBounds);");
        source.AppendLine("        InvalRect(&itemBounds);");
        source.AppendLine("    }");
        source.AppendLine("    SetPort(previousPort);");
        source.AppendLine("    return result;");
        source.AppendLine("}");
        source.AppendLine();
    }

    private static void AppendNamedControlAccessors(
        StringBuilder source,
        IReadOnlyList<DesignerControl> controls,
        DesignerWidgetRegistry widgetRegistry)
    {
        for (var index = 0; index < controls.Count; index++)
        {
            var control = controls[index];
            var definition = widgetRegistry.GetRequired(control.WidgetTypeId);
            var suffix = ComponentAccessorSuffix(control.Id);
            var idMacro = $"MACSTUDIO_ID_{suffix.ToUpperInvariant()}";
            source.AppendLine(
                $"short MacStudioGet{suffix}Bounds(DialogPtr dialog, Rect *bounds)");
            source.AppendLine("{");
            source.AppendLine(
                $"    return MacStudioGetControlBounds(dialog, {idMacro}, bounds);");
            source.AppendLine("}");
            source.AppendLine();
            source.AppendLine(
                $"short MacStudioSet{suffix}Bounds(DialogPtr dialog, const Rect *bounds)");
            source.AppendLine("{");
            source.AppendLine(
                $"    return MacStudioSetControlBounds(dialog, {idMacro}, bounds);");
            source.AppendLine("}");
            source.AppendLine();
            if (definition.SupportsTextAccess)
            {
                source.AppendLine(
                    $"short MacStudioGet{suffix}Text(DialogPtr dialog, unsigned char *text)");
                source.AppendLine("{");
                source.AppendLine(
                    $"    return MacStudioGetControlText(dialog, {idMacro}, text);");
                source.AppendLine("}");
                source.AppendLine();
                source.AppendLine(
                    $"short MacStudioSet{suffix}Text(DialogPtr dialog, const unsigned char *text)");
                source.AppendLine("{");
                source.AppendLine(
                    $"    return MacStudioSetControlText(dialog, {idMacro}, text);");
                source.AppendLine("}");
                source.AppendLine();
            }
            if (definition.SupportsValueAccess)
            {
                source.AppendLine(
                    $"short MacStudioGet{suffix}Value(DialogPtr dialog, short *value)");
                source.AppendLine("{");
                source.AppendLine(
                    $"    return MacStudioGetControlValue(dialog, {idMacro}, value);");
                source.AppendLine("}");
                source.AppendLine();
                source.AppendLine(
                    $"short MacStudioSet{suffix}Value(DialogPtr dialog, short value)");
                source.AppendLine("{");
                source.AppendLine(
                    $"    return MacStudioSetControlValue(dialog, {idMacro}, value);");
                source.AppendLine("}");
                source.AppendLine();
            }
        }
    }

    private static string ComponentAccessorSuffix(string controlId)
    {
        var suffix = new StringBuilder("Control");
        foreach (var character in controlId)
        {
            if ((character >= 'A' && character <= 'Z') ||
                (character >= 'a' && character <= 'z') ||
                (character >= '0' && character <= '9'))
            {
                suffix.Append(character);
            }
            else
            {
                suffix.Append('_');
                suffix.Append(((int)character).ToString("X4", CultureInfo.InvariantCulture));
            }
        }

        return suffix.ToString();
    }

    private static void AppendPropertyAccessorFunctions(
        StringBuilder source,
        TargetProfile profile,
        IReadOnlyList<DesignerControl> controls,
        DesignerWidgetRegistry widgetRegistry,
        int titleBarHeight)
    {
        source.AppendLine("static void InvalidateDesignerDialogItem(DialogPtr dialog, short item)");
        source.AppendLine("{");
        source.AppendLine("    short itemType;");
        source.AppendLine("    Handle itemHandle;");
        source.AppendLine("    Rect itemBounds;");
        source.AppendLine("    GrafPtr previousPort;");
        source.AppendLine("    GetDialogItem(dialog, item, &itemType, &itemHandle, &itemBounds);");
        source.AppendLine("    GetPort(&previousPort);");
        source.AppendLine("    SetPort((GrafPtr)dialog);");
        source.AppendLine("    InvalRect(&itemBounds);");
        source.AppendLine("    SetPort(previousPort);");
        source.AppendLine("}");
        source.AppendLine();
        source.AppendLine("short MacStudioGetControlText(DialogPtr dialog, const char *controlId, unsigned char *text)");
        source.AppendLine("{");
        source.AppendLine("    short item;");
        source.AppendLine("    short itemType;");
        source.AppendLine("    Handle itemHandle;");
        source.AppendLine("    Rect itemBounds;");
        source.AppendLine("    if (dialog == NULL || controlId == NULL || text == NULL)");
        source.AppendLine("        return paramErr;");
        source.AppendLine("    item = BridgeControlItem(controlId);");
        source.AppendLine("    if (item == 0)");
        source.AppendLine("        return paramErr;");
        source.AppendLine("    GetDialogItem(dialog, item, &itemType, &itemHandle, &itemBounds);");
        source.AppendLine("    if (itemHandle == NULL ||");
        source.AppendLine("        ((itemType & ctrlItem) == 0 && itemType != statText && itemType != editText))");
        source.AppendLine("        return paramErr;");
        source.AppendLine("    if ((itemType & ctrlItem) != 0)");
        source.AppendLine("        GetControlTitle((ControlHandle)itemHandle, text);");
        source.AppendLine("    else");
        source.AppendLine("        GetDialogItemText(itemHandle, text);");
        source.AppendLine("    return noErr;");
        source.AppendLine("}");
        source.AppendLine();
        source.AppendLine("short MacStudioSetControlText(DialogPtr dialog, const char *controlId, const unsigned char *text)");
        source.AppendLine("{");
        source.AppendLine("    short item;");
        source.AppendLine("    short itemType;");
        source.AppendLine("    Handle itemHandle;");
        source.AppendLine("    Rect itemBounds;");
        source.AppendLine("    if (dialog == NULL || controlId == NULL || text == NULL)");
        source.AppendLine("        return paramErr;");
        source.AppendLine("    item = BridgeControlItem(controlId);");
        source.AppendLine("    if (item == 0)");
        source.AppendLine("        return paramErr;");
        source.AppendLine("    GetDialogItem(dialog, item, &itemType, &itemHandle, &itemBounds);");
        source.AppendLine("    if (itemHandle == NULL ||");
        source.AppendLine("        ((itemType & ctrlItem) == 0 && itemType != statText && itemType != editText))");
        source.AppendLine("        return paramErr;");
        source.AppendLine("    if ((itemType & ctrlItem) != 0)");
        source.AppendLine("        SetControlTitle((ControlHandle)itemHandle, text);");
        source.AppendLine("    else");
        source.AppendLine("        SetDialogItemText(itemHandle, text);");
        source.AppendLine("    InvalidateDesignerDialogItem(dialog, item);");
        source.AppendLine("    return noErr;");
        source.AppendLine("}");
        source.AppendLine();
        AppendControlValueAccessor(
            source,
            "MacStudioGetControlValue",
            "short *value",
            controls,
            profile,
            widgetRegistry,
            isSetter: false,
            titleBarHeight);
        AppendControlValueAccessor(
            source,
            "MacStudioSetControlValue",
            "short value",
            controls,
            profile,
            widgetRegistry,
            isSetter: true,
            titleBarHeight);
        AppendControlBoundsAccessor(source, titleBarHeight);
        AppendControlBoundsSetter(
            source,
            profile,
            controls,
            widgetRegistry,
            titleBarHeight);
        AppendNamedControlAccessors(source, controls, widgetRegistry);
        AppendListBoxSelectionAccessor(source, controls);
        AppendListBoxItemsAccessor(source, controls);
    }

    private static void AppendListBoxSelectionAccessor(
        StringBuilder source,
        IReadOnlyList<DesignerControl> controls)
    {
        var listBoxIndexes = controls
            .Select((control, index) => (control, index))
            .Where(item => item.control.WidgetTypeId == "list-box")
            .Select(item => item.index)
            .ToArray();
        if (listBoxIndexes.Length == 0)
        {
            return;
        }

        source.AppendLine(
            "short MacStudioGetListBoxSelection(DialogPtr dialog, const char *controlId, short *row)");
        source.AppendLine("{");
        source.AppendLine("    short item;");
        source.AppendLine("    ListHandle list = NULL;");
        source.AppendLine("    Cell cell;");
        source.AppendLine("    if (dialog == NULL || controlId == NULL || row == NULL)");
        source.AppendLine("        return paramErr;");
        source.AppendLine("    item = BridgeControlItem(controlId);");
        source.AppendLine("    switch (item)");
        source.AppendLine("    {");
        foreach (var index in listBoxIndexes)
        {
            source.AppendLine($"        case {index + 1}:");
            source.AppendLine($"            list = gList{index + 1};");
            source.AppendLine("            break;");
        }
        source.AppendLine("        default:");
        source.AppendLine("            return paramErr;");
        source.AppendLine("    }");
        source.AppendLine("    if (list == NULL)");
        source.AppendLine("        return paramErr;");
        source.AppendLine("    *row = -1;");
        source.AppendLine("    if (LGetSelect(false, &cell, list))");
        source.AppendLine("        *row = cell.v;");
        source.AppendLine("    return noErr;");
        source.AppendLine("}");
        source.AppendLine();
    }

    private static void AppendListBoxItemsAccessor(
        StringBuilder source,
        IReadOnlyList<DesignerControl> controls)
    {
        var listBoxIndexes = controls
            .Select((control, index) => (control, index))
            .Where(item => item.control.WidgetTypeId == "list-box")
            .Select(item => item.index)
            .ToArray();
        if (listBoxIndexes.Length == 0)
        {
            return;
        }

        source.AppendLine(
            "short MacStudioSetListBoxItems(DialogPtr dialog, const char *controlId, const unsigned char *const *items, short itemCount)");
        source.AppendLine("{");
        source.AppendLine("    short item;");
        source.AppendLine("    short row;");
        source.AppendLine("    ListHandle list = NULL;");
        source.AppendLine(
            "    if (dialog == NULL || controlId == NULL || itemCount < 0 || itemCount > 128 || (itemCount > 0 && items == NULL))");
        source.AppendLine("        return paramErr;");
        source.AppendLine("    item = BridgeControlItem(controlId);");
        source.AppendLine("    switch (item)");
        source.AppendLine("    {");
        foreach (var index in listBoxIndexes)
        {
            source.AppendLine($"        case {index + 1}:");
            source.AppendLine($"            list = gList{index + 1};");
            source.AppendLine("            break;");
        }
        source.AppendLine("        default:");
        source.AppendLine("            return paramErr;");
        source.AppendLine("    }");
        source.AppendLine("    if (list == NULL)");
        source.AppendLine("        return paramErr;");
        source.AppendLine("    for (row = 0; row < itemCount; row++)");
        source.AppendLine("    {");
        source.AppendLine("        if (items[row] == NULL)");
        source.AppendLine("            return paramErr;");
        source.AppendLine("    }");
        source.AppendLine("    LDelRow(0, 0, list);");
        source.AppendLine("    if (itemCount > 0)");
        source.AppendLine("        LAddRow(itemCount, 0, list);");
        source.AppendLine("    {");
        source.AppendLine("        Cell cell;");
        source.AppendLine("        cell.h = 0;");
        source.AppendLine("        for (row = 0; row < itemCount; row++)");
        source.AppendLine("        {");
        source.AppendLine("            cell.v = row;");
        source.AppendLine(
            "            LSetCell((Ptr)(items[row] + 1), (short)items[row][0], cell, list);");
        source.AppendLine("        }");
        source.AppendLine("    }");
        source.AppendLine("    LUpdate(((WindowPtr)dialog)->visRgn, list);");
        source.AppendLine("    return noErr;");
        source.AppendLine("}");
        source.AppendLine();
    }

    private static void AppendControlValueAccessor(
        StringBuilder source,
        string functionName,
        string valueParameter,
        IReadOnlyList<DesignerControl> controls,
        TargetProfile profile,
        DesignerWidgetRegistry widgetRegistry,
        bool isSetter,
        int titleBarHeight)
    {
        source.AppendLine(
            $"short {functionName}(DialogPtr dialog, const char *controlId, {valueParameter})");
        source.AppendLine("{");
        source.AppendLine("    short item;");
        if (!isSetter)
        {
            source.AppendLine("    if (value == NULL)");
            source.AppendLine("        return paramErr;");
        }
        source.AppendLine("    if (dialog == NULL || controlId == NULL)");
        source.AppendLine("        return paramErr;");
        source.AppendLine("    item = BridgeControlItem(controlId);");
        source.AppendLine("    if (item == 0)");
        source.AppendLine("        return paramErr;");
        source.AppendLine("    switch (item)");
        source.AppendLine("    {");
        for (var index = 0; index < controls.Count; index++)
        {
            var control = controls[index];
            var definition = widgetRegistry.GetRequired(control.WidgetTypeId);
            var context = CreateCodeGenerationContext(
                profile,
                control,
                index + 1,
                index == controls.Count - 1,
                titleBarHeight);
            source.AppendLine($"        case {index + 1}:");
            source.AppendLine("        {");
            if (isSetter)
            {
                definition.CodeGenerator.AppendControlValueSetter(source, context);
            }
            else
            {
                definition.CodeGenerator.AppendControlValueGetter(source, context);
            }
            source.AppendLine("            break;");
            source.AppendLine("        }");
        }
        source.AppendLine("        default:");
        source.AppendLine("            break;");
        source.AppendLine("    }");
        source.AppendLine("    return paramErr;");
        source.AppendLine("}");
        source.AppendLine();
    }

    private static string GenerateResourceSource(
        TargetProfile profile,
        string appName,
        string formTitle,
        string formTypeName,
        IReadOnlyList<DesignerControl> controls,
        DesignerWidgetRegistry widgetRegistry,
        IReadOnlyList<DesignerNonVisualComponent> components,
        DesignerNonVisualComponentRegistry componentRegistry,
        MacFormProperties formProperties,
        MacApplicationInfo? applicationInfo = null)
    {
        var titleBarHeight = formProperties.ShowTitleBar ? DialogTitleBarHeight : 0;
        var clientWidth = formProperties.GetClientWidth(profile);
        var clientHeight = formProperties.GetClientHeight(profile);
        var dialogWidth = clientWidth + 2;
        var dialogHeight = clientHeight + titleBarHeight + 2;
        var dialogTop = formProperties.Top;
        var dialogLeft = formProperties.Left;
        var items = new StringBuilder();
        for (var index = 0; index < controls.Count; index++)
        {
            var control = controls[index];
            var definition = widgetRegistry.GetRequired(control.WidgetTypeId);
            definition.CodeGenerator.AppendResourceItem(
                items,
                new MacWidgetCodeGenerationContext(
                    profile,
                    control,
                    index + 1,
                    Pixel(control.X),
                    titleBarHeight + Pixel(control.Y),
                    Pixel(control.Width),
                    Pixel(control.Height),
                    EscapeRezString(control.Text),
                    index == controls.Count - 1));
        }

        var resources = new StringBuilder();
        resources.Append(RenderMacRuntime("mac_form_dialog.r", new Dictionary<string, string>(StringComparer.Ordinal)
        {
            ["DIALOG_ID"] = DialogResourceId.ToString(CultureInfo.InvariantCulture),
            ["TOP"] = dialogTop.ToString(CultureInfo.CurrentCulture),
            ["LEFT"] = dialogLeft.ToString(CultureInfo.CurrentCulture),
            ["BOTTOM"] = (dialogTop + dialogHeight).ToString(CultureInfo.CurrentCulture),
            ["RIGHT"] = (dialogLeft + dialogWidth).ToString(CultureInfo.CurrentCulture),
            ["PROCEDURE"] = WindowProcedure(formProperties),
            ["VISIBLE"] = formProperties.Visible ? "visible" : "invisible",
            ["CLOSE_BOX"] = formProperties.HasCloseBox ? "goAway" : "noGoAway",
            ["TITLE"] = EscapeRezString(formTitle),
            ["CENTER"] = formProperties.CenterOnScreen ? "centerMainScreen" : "noAutoCenter",
            ["ITEMS"] = items.ToString(),
        }));
        for (var index = 0; index < controls.Count; index++)
        {
            var control = controls[index];
            widgetRegistry.GetRequired(control.WidgetTypeId).CodeGenerator.AppendAdditionalResources(
                resources,
                CreateCodeGenerationContext(
                    profile,
                    control,
                    index + 1,
                    index == controls.Count - 1,
                    titleBarHeight));
        }
        for (var index = 0; index < components.Count; index++)
        {
            componentRegistry.GetRequired(components[index].ComponentTypeId)
                .CodeGenerator.AppendResources(
                    resources,
                    CreateComponentCodeGenerationContext(
                        profile,
                        components,
                        index + 1,
                        formTypeName));
        }
        AppendMenuItemResources(resources, components);
        AppendAlertResources(resources, components);
        AppendStandardMenuResources(resources, components);
        resources.AppendLine("#include \"Processes.r\"");
        resources.AppendLine();
        if (applicationInfo is null)
        {
            MacApplicationInfo.Default.AppendSizeResource(resources);
        }
        else
        {
            applicationInfo.AppendSizeResource(resources);
            applicationInfo.AppendIdentityResources(resources, appName);
        }
        return resources.ToString();
    }

    private static string WindowProcedure(MacFormProperties formProperties)
    {
        if (!formProperties.ShowTitleBar)
        {
            return "plainDBox";
        }

        if (formProperties.Resizable)
        {
            return formProperties.HasZoomBox ? "zoomDocProc" : "documentProc";
        }

        if (formProperties.HasZoomBox)
        {
            return "zoomNoGrow";
        }

        if (formProperties.HasCloseBox)
        {
            return "noGrowDocProc";
        }

        return formProperties.Movable ? "movableDBoxProc" : "dBoxProc";
    }

    private static string GenerateCMakeLists(string appName, MacApplicationInfo? applicationInfo = null)
    {
        const string name = "mac_form.cmake";
        var creator = applicationInfo is { CreatorCode: not MacApplicationInfo.NoCreator }
            ? $" CREATOR \"{applicationInfo.CreatorCode}\""
            : string.Empty;
        return StrictTemplate.Render(name, ReadFormRawResource(name), new Dictionary<string, string>(StringComparer.Ordinal)
        {
            ["APP"] = appName,
            ["CREATOR"] = creator,
        });
    }

    private static void ValidateRezString(string value, string parameterName)
    {
        if (value.Length > byte.MaxValue)
        {
            throw new ArgumentException(
                "Classic Macintosh resource strings cannot exceed 255 printable ASCII characters.",
                parameterName);
        }

        foreach (var character in value)
        {
            if (character < 0x20 || character > 0x7e)
            {
                throw new ArgumentException(
                    "This initial form generator supports printable ASCII resource text only.",
                    parameterName);
            }
        }
    }

    private static string EscapeRezString(string value) =>
        value.Replace("\\", "\\\\", StringComparison.Ordinal)
            .Replace("\"", "\\\"", StringComparison.Ordinal);

    private static string EscapeCString(string value) =>
        value.Replace("\\", "\\\\", StringComparison.Ordinal)
            .Replace("\"", "\\\"", StringComparison.Ordinal);

    private static MacWidgetCodeGenerationContext CreateCodeGenerationContext(
        TargetProfile profile,
        DesignerControl control,
        int itemNumber,
        bool isLastItem,
        int titleBarHeight = DialogTitleBarHeight) =>
        new(
            profile,
            control,
            itemNumber,
            Pixel(control.X),
            titleBarHeight + Pixel(control.Y),
            Pixel(control.Width),
            Pixel(control.Height),
            EscapeRezString(control.Text),
            isLastItem);

    private static int Pixel(double value) =>
        (int)Math.Round(value, MidpointRounding.AwayFromZero);

    [GeneratedRegex("^[A-Za-z][A-Za-z0-9_]{0,30}$", RegexOptions.CultureInvariant)]
    private static partial Regex AppNamePattern();
}
