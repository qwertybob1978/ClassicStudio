using System.Text;
using ClassicMacIde.Core.Designer;
using ClassicMacIde.Core.Generation;

namespace ClassicMacIde.Core.Mac;

public static partial class MacFormCodeGenerator
{
    private const int AlertResourceBase = 700;

    private static IReadOnlyList<(DesignerNonVisualComponent Component, int ResourceId)> GetAlerts(
        IReadOnlyList<DesignerNonVisualComponent> components) =>
        components
            .Where(component => component.ComponentTypeId == "alert")
            .Select((component, index) => (component, AlertResourceBase + index))
            .ToArray();

    private static string AlertKind(DesignerNonVisualComponent component) =>
        component.Properties.GetValueOrDefault("kind") ?? "Note";

    private static bool AlertHasCancel(DesignerNonVisualComponent component) =>
        (component.Properties.GetValueOrDefault("buttons") ?? "Ok") == "OkCancel";

    /// <summary>Validates alert components; called from <see cref="Generate"/>.</summary>
    private static void ValidateAlerts(IReadOnlyList<DesignerNonVisualComponent> components)
    {
        foreach (var (component, _) in GetAlerts(components))
        {
            var message = component.Properties.GetValueOrDefault("message") ?? string.Empty;
            ValidateRezString(message, nameof(components));
            if (message.Length == 0)
            {
                throw new ArgumentException(
                    $"Alert component '{component.Id}' requires a message.",
                    nameof(components));
            }
        }
    }

    private static void AppendAlertResources(
        StringBuilder source,
        IReadOnlyList<DesignerNonVisualComponent> components)
    {
        var writer = new CodeWriter(Environment.NewLine);
        foreach (var (component, id) in GetAlerts(components))
        {
            var icon = AlertKind(component) switch
            {
                "Stop" => 0,
                "Caution" => 2,
                _ => 1,
            };
            var cancel = AlertHasCancel(component);
            writer.AppendInvariantLine($"resource 'ALRT' ({id}) {{");
            writer.AppendLine("    { 60, 60, 170, 420 },");
            writer.AppendInvariantLine($"    {id},");
            writer.AppendLine("    {");
            writer.AppendLine("        OK, visible, silent,");
            writer.AppendLine("        OK, visible, silent,");
            writer.AppendLine("        OK, visible, silent,");
            writer.AppendLine("        OK, visible, silent");
            writer.AppendLine("    },");
            writer.AppendLine("    alertPositionMainScreen");
            writer.AppendLine("};");
            writer.AppendLine();
            writer.AppendInvariantLine($"resource 'DITL' ({id}) {{");
            writer.AppendLine("    {");
            writer.AppendInvariantLine(
                $"        {{ 80, {(cancel ? 190 : 290)}, 100, {(cancel ? 260 : 350)} }}, Button {{ enabled, \"OK\" }};");
            if (cancel)
            {
                writer.AppendLine("        { 80, 280, 100, 350 }, Button { enabled, \"Cancel\" };");
            }

            writer.AppendInvariantLine($"        {{ 10, 20, 42, 52 }}, Icon {{ disabled, {icon} }};");
            writer.AppendLine("        { 10, 70, 70, 350 }, StaticText { disabled, \"^0\" }");
            writer.AppendLine("    }");
            writer.AppendLine("};");
            writer.AppendLine();
        }

        source.Append(writer.ToString());
    }

    private static void AppendAlertDeclarations(
        StringBuilder source,
        IReadOnlyList<DesignerNonVisualComponent> components)
    {
        var writer = new CodeWriter(Environment.NewLine);
        foreach (var (component, _) in GetAlerts(components))
        {
            var cancel = AlertHasCancel(component);
            writer.AppendInvariantLine(
                $"/** Shows alert '{component.Id}'. Pass NULL to use its designed message. Returns 1 for OK{(cancel ? " or 2 for Cancel" : string.Empty)}, or a negative error. */");
            writer.AppendInvariantLine(
                $"short MacStudioAlertShow{component.Id}(const char *message);");
        }

        if (GetAlerts(components).Count > 0)
        {
            writer.AppendLine();
        }

        source.Append(writer.ToString());
    }

    private static void AppendAlertFunctions(
        StringBuilder source,
        IReadOnlyList<DesignerNonVisualComponent> components)
    {
        foreach (var (component, id) in GetAlerts(components))
        {
            var call = AlertKind(component) switch
            {
                "Stop" => "StopAlert",
                "Caution" => "CautionAlert",
                _ => "NoteAlert",
            };
            var message = EscapeRezString(component.Properties.GetValueOrDefault("message") ?? string.Empty);
            var showAlert = new CodeWriter(Environment.NewLine);
            showAlert.AppendInvariantLine($"    item = {call}({id}, NULL);");
            source.Append(RenderMacRuntime("mac_form_alert.c", new Dictionary<string, string>(StringComparer.Ordinal)
            {
                ["ID"] = component.Id,
                ["MESSAGE"] = message,
                ["SHOW_ALERT"] = showAlert.ToString(),
            }));
        }
    }
}
