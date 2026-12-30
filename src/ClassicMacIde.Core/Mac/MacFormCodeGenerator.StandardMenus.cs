using System.Text;
using ClassicMacIde.Core.Designer;
using ClassicMacIde.Core.Generation;

namespace ClassicMacIde.Core.Mac;

/// <summary>
/// The Standard Menus component: an Apple menu (About plus desk accessories),
/// an optional File menu with Quit (Cmd-Q) and an Edit menu (Cmd-Z/X/C/V) wired
/// to the dialog's text fields. Cmd-key equivalents work through <c>MenuKey</c>.
/// </summary>
public static partial class MacFormCodeGenerator
{
    private const int AppleMenuId = 128;
    private const int FileMenuId = 129;
    private const int EditMenuId = 130;
    private const int AboutAlertId = 650;

    private static DesignerNonVisualComponent? GetStandardMenus(
        IReadOnlyList<DesignerNonVisualComponent> components) =>
        components.FirstOrDefault(component => component.ComponentTypeId == "standard-menus");

    private static bool StandardMenuFlag(DesignerNonVisualComponent component, string key) =>
        !bool.TryParse(component.Properties.GetValueOrDefault(key), out var value) || value;

    private static string StandardMenuText(DesignerNonVisualComponent component, string key, string fallback)
    {
        var value = component.Properties.GetValueOrDefault(key);
        return string.IsNullOrWhiteSpace(value) ? fallback : value;
    }

    private static void ValidateStandardMenus(IReadOnlyList<DesignerNonVisualComponent> components)
    {
        var menus = components.Where(component => component.ComponentTypeId == "standard-menus").ToArray();
        if (menus.Length > 1)
        {
            throw new ArgumentException(
                "A form can contain only one Standard Menus component.",
                nameof(components));
        }

        if (menus.Length == 1)
        {
            ValidateRezString(StandardMenuText(menus[0], "aboutName", "this application"), nameof(components));
            ValidateRezString(StandardMenuText(menus[0], "aboutMessage", "About."), nameof(components));
        }
    }

    private static void AppendStandardMenuResources(
        StringBuilder source,
        IReadOnlyList<DesignerNonVisualComponent> components)
    {
        if (GetStandardMenus(components) is not { } menus)
        {
            return;
        }

        var name = EscapeRezString(StandardMenuText(menus, "aboutName", "this application"));
        source.AppendLine($"resource 'MENU' ({AppleMenuId}) {{");
        source.AppendLine($"    {AppleMenuId}, textMenuProc, 0x7FFFFFFF, enabled, apple,");
        source.AppendLine("    {");
        source.AppendLine($"        \"About {name}\\0xC9\", noIcon, noKey, noMark, plain;");
        source.AppendLine("        \"-\", noIcon, noKey, noMark, plain");
        source.AppendLine("    }");
        source.AppendLine("};");
        source.AppendLine();
        if (StandardMenuFlag(menus, "fileMenu"))
        {
            source.AppendLine($"resource 'MENU' ({FileMenuId}) {{");
            source.AppendLine($"    {FileMenuId}, textMenuProc, 0x7FFFFFFF, enabled, \"File\",");
            source.AppendLine("    {");
            source.AppendLine("        \"Quit\", noIcon, \"Q\", noMark, plain");
            source.AppendLine("    }");
            source.AppendLine("};");
            source.AppendLine();
        }

        if (StandardMenuFlag(menus, "editMenu"))
        {
            source.AppendLine($"resource 'MENU' ({EditMenuId}) {{");
            source.AppendLine($"    {EditMenuId}, textMenuProc, 0x7FFFFFFF, enabled, \"Edit\",");
            source.AppendLine("    {");
            source.AppendLine("        \"Undo\", noIcon, \"Z\", noMark, plain;");
            source.AppendLine("        \"-\", noIcon, noKey, noMark, plain;");
            source.AppendLine("        \"Cut\", noIcon, \"X\", noMark, plain;");
            source.AppendLine("        \"Copy\", noIcon, \"C\", noMark, plain;");
            source.AppendLine("        \"Paste\", noIcon, \"V\", noMark, plain;");
            source.AppendLine("        \"Clear\", noIcon, noKey, noMark, plain");
            source.AppendLine("    }");
            source.AppendLine("};");
            source.AppendLine();
        }

        source.AppendLine($"resource 'ALRT' ({AboutAlertId}) {{");
        source.AppendLine("    { 60, 60, 170, 420 },");
        source.AppendLine($"    {AboutAlertId},");
        source.AppendLine("    {");
        source.AppendLine("        OK, visible, silent,");
        source.AppendLine("        OK, visible, silent,");
        source.AppendLine("        OK, visible, silent,");
        source.AppendLine("        OK, visible, silent");
        source.AppendLine("    },");
        source.AppendLine("    alertPositionMainScreen");
        source.AppendLine("};");
        source.AppendLine();
        source.AppendLine($"resource 'DITL' ({AboutAlertId}) {{");
        source.AppendLine("    {");
        source.AppendLine("        { 80, 290, 100, 350 }, Button { enabled, \"OK\" };");
        source.AppendLine("        { 10, 20, 42, 52 }, Icon { disabled, 1 };");
        source.AppendLine("        { 10, 70, 70, 350 }, StaticText { disabled, \"^0\" }");
        source.AppendLine("    }");
        source.AppendLine("};");
        source.AppendLine();
    }

    /// <summary>Inserts the standard menus; called before user menus so the Apple menu comes first.</summary>
    private static void AppendStandardMenuInstallation(
        StringBuilder source,
        IReadOnlyList<DesignerNonVisualComponent> components)
    {
        if (GetStandardMenus(components) is not { } menus)
        {
            return;
        }

        source.AppendLine($"    MenuHandle standardApple = GetMenu({AppleMenuId});");
        source.AppendLine("    if (standardApple != NULL)");
        source.AppendLine("    {");
        source.AppendLine("        AppendResMenu(standardApple, 'DRVR');");
        source.AppendLine("        InsertMenu(standardApple, 0);");
        source.AppendLine("    }");
        if (StandardMenuFlag(menus, "fileMenu"))
        {
            source.AppendLine($"    MenuHandle standardFile = GetMenu({FileMenuId});");
            source.AppendLine("    if (standardFile != NULL)");
            source.AppendLine("        InsertMenu(standardFile, 0);");
        }

        if (StandardMenuFlag(menus, "editMenu"))
        {
            source.AppendLine($"    MenuHandle standardEdit = GetMenu({EditMenuId});");
            source.AppendLine("    if (standardEdit != NULL)");
            source.AppendLine("    {");
            source.AppendLine("        DisableItem(standardEdit, 1);");
            source.AppendLine("        InsertMenu(standardEdit, 0);");
            source.AppendLine("    }");
        }

        source.AppendLine("    DrawMenuBar();");
    }

    /// <summary>
    /// Emits <c>HandleDesignerMenuChoice</c>: dispatches a menu choice (from the menu bar,
    /// a Cmd key or a test request) to the standard menus and to Menu Item components.
    /// Returns 1 when the choice was handled.
    /// </summary>
    private static void AppendMenuChoiceHandler(
        StringBuilder source,
        IReadOnlyList<DesignerNonVisualComponent> components,
        DesignerNonVisualComponentRegistry componentRegistry)
    {
        var writer = new CodeWriter(Environment.NewLine);
        var standard = GetStandardMenus(components);
        if (standard is not null && StandardMenuFlag(standard, "editMenu"))
        {
            writer.Append(ReadMacRuntime("mac_form_menu_edit.c").ReplaceLineEndings(Environment.NewLine));
        }
        writer.AppendLine(
            "static int HandleDesignerMenuChoice(DialogPtr dialog, short menuId, short menuItem, int *formRunning)");
        writer.AppendLine("{");
        writer.AppendLine("    (void)dialog;");
        writer.AppendLine("    (void)menuItem;");
        writer.AppendLine("    (void)formRunning;");
        writer.AppendLine("    switch (menuId)");
        writer.AppendLine("    {");
        if (standard is not null)
        {
            AppendStandardMenuChoices(writer, standard);
        }

        AppendCustomMenuChoices(writer, components, componentRegistry);

        writer.AppendLine("        default:");
        writer.AppendLine("            return 0;");
        writer.AppendLine("    }");
        writer.AppendLine("}");
        writer.AppendLine();
        source.Append(writer.ToString());
    }

    private static void AppendStandardMenuChoices(CodeWriter source, DesignerNonVisualComponent standard)
    {
        var aboutMessage = EscapeCString(StandardMenuText(standard, "aboutMessage", "About."));
        source.AppendInvariantLine($"        case {AppleMenuId}:");
        source.AppendLine("            if (menuItem == 1)");
        source.AppendLine("            {");
        source.AppendLine("                if (!gTestSession)");
        source.AppendLine("                {");
        source.AppendInvariantLine($"                    ParamText(\"\\p{aboutMessage}\", \"\\p\", \"\\p\", \"\\p\");");
        source.AppendInvariantLine($"                    NoteAlert({AboutAlertId}, NULL);");
        source.AppendLine("                }");
        source.AppendLine("                return 1;");
        source.AppendLine("            }");
        source.AppendLine("            if (menuItem > 2 && !gTestSession)");
        source.AppendLine("            {");
        source.AppendLine("                Str255 accessoryName;");
        source.AppendInvariantLine($"                GetMenuItemText(GetMenuHandle({AppleMenuId}), menuItem, accessoryName);");
        source.AppendLine("                OpenDeskAcc(accessoryName);");
        source.AppendLine("                return 1;");
        source.AppendLine("            }");
        source.AppendLine("            return 0;");
        if (StandardMenuFlag(standard, "fileMenu"))
        {
            source.AppendInvariantLine($"        case {FileMenuId}:");
            source.AppendLine("            if (menuItem == 1)");
            source.AppendLine("            {");
            source.AppendLine("                *formRunning = 0;");
            source.AppendLine("                return 1;");
            source.AppendLine("            }");
            source.AppendLine("            return 0;");
        }

        if (StandardMenuFlag(standard, "editMenu"))
        {
            source.AppendInvariantLine($"        case {EditMenuId}:");
            source.AppendLine("            if (!gTestSession && SystemEdit(menuItem - 1))");
            source.AppendLine("                return 1;");
            source.AppendLine("            switch (menuItem)");
            source.AppendLine("            {");
            source.AppendLine("                case 3:");
            source.AppendLine("                    MacStudioDialogEdit(dialog, 3);");
            source.AppendLine("                    return 1;");
            source.AppendLine("                case 4:");
            source.AppendLine("                    MacStudioDialogEdit(dialog, 4);");
            source.AppendLine("                    return 1;");
            source.AppendLine("                case 5:");
            source.AppendLine("                    MacStudioDialogEdit(dialog, 5);");
            source.AppendLine("                    return 1;");
            source.AppendLine("                case 6:");
            source.AppendLine("                    MacStudioDialogEdit(dialog, 6);");
            source.AppendLine("                    return 1;");
            source.AppendLine("                default:");
            source.AppendLine("                    return 0;");
            source.AppendLine("            }");
        }
    }

    private static void AppendCustomMenuChoices(
        CodeWriter source,
        IReadOnlyList<DesignerNonVisualComponent> components,
        DesignerNonVisualComponentRegistry componentRegistry)
    {
        foreach (var menu in GetGeneratedMenus(components))
        {
            source.AppendInvariantLine($"        case {menu.ResourceId}:");
            source.AppendLine("            switch (menuItem)");
            source.AppendLine("            {");
            foreach (var (component, componentIndex, itemIndex) in menu.Items.Select(
                         (item, index) => (item.Component, item.ComponentIndex, ItemIndex: index + 1)))
            {
                if (!bool.TryParse(component.Properties.GetValueOrDefault("enabled"), out var enabled) || !enabled)
                {
                    continue;
                }

                var definition = componentRegistry.GetRequired(component.ComponentTypeId);
                var clickEventIndex = definition.Events.ToList()
                    .FindIndex(eventDefinition => eventDefinition.Id == "OnClick");
                if (clickEventIndex < 0 || !component.Events.ContainsKey("OnClick"))
                {
                    continue;
                }

                source.AppendInvariantLine($"                case {itemIndex}:");
                source.AppendInvariantLine(
                    $"                    DispatchNonVisualComponentEvent(dialog, {componentIndex}, {clickEventIndex + 1});");
                source.AppendLine("                    return 1;");
            }

            source.AppendLine("                default:");
            source.AppendLine("                    return 0;");
            source.AppendLine("            }");
        }
    }
}
