using System.Globalization;
using System.Text;
using ClassicMacIde.Core.Designer;
using ClassicMacIde.Core.Generation;

namespace ClassicMacIde.Core.Mac;

/// <summary>
/// Generates the Timer component: an <c>OnTimer</c> event driven by
/// <c>TickCount()</c> (60 ticks per second) from the application event loop.
/// </summary>
public sealed class MacTimerComponentCodeGenerator : MacNonVisualComponentCodeGenerator
{
    public override string ComponentTypeId => "timer";

    /// <summary>Converts milliseconds to ticks (rounded up, at least one).</summary>
    public static long MillisecondsToTicks(long milliseconds) =>
        Math.Max(1, ((milliseconds * 60) + 999) / 1000);

    private static bool StartsEnabled(MacNonVisualComponentCodeGenerationContext context) =>
        !bool.TryParse(context.Component.Properties.GetValueOrDefault("enabled"), out var enabled) || enabled;

    /// <summary>
    /// Emits the timer's state variables. Called near the top of the C file
    /// because the event loop uses them before component sources are emitted.
    /// </summary>
    internal static void AppendState(
        StringBuilder source,
        DesignerNonVisualComponent component,
        int componentIndex)
    {
        var ticks = MillisecondsToTicks(long.Parse(
            component.Properties.GetValueOrDefault("intervalMs") ?? "1000",
            CultureInfo.InvariantCulture));
        var writer = new CodeWriter(Environment.NewLine);
        writer.AppendInvariantLine($"static int gMacStudioTimerEnabled{componentIndex} = 0;");
        writer.AppendInvariantLine($"static unsigned long gMacStudioTimerInterval{componentIndex} = {ticks};");
        writer.AppendInvariantLine($"static unsigned long gMacStudioTimerNext{componentIndex} = 0;");
        source.Append(writer.ToString());
    }

    public override void AppendHeaderDeclarations(
        StringBuilder source,
        MacNonVisualComponentCodeGenerationContext context)
    {
        var id = context.Component.Id;
        var writer = new CodeWriter(Environment.NewLine);
        writer.AppendInvariantLine($"/** Starts timer '{id}'; the next OnTimer fires one interval from now. */");
        writer.AppendInvariantLine($"void MacStudioTimerStart{id}(void);");
        writer.AppendInvariantLine($"/** Stops timer '{id}'. */");
        writer.AppendInvariantLine($"void MacStudioTimerStop{id}(void);");
        writer.AppendInvariantLine($"/** Changes the interval of timer '{id}' in milliseconds (resolution 1/60 s). */");
        writer.AppendInvariantLine($"void MacStudioTimerSetInterval{id}(long milliseconds);");
        writer.AppendLine();
        source.Append(writer.ToString());
    }

    public override void AppendSource(
        StringBuilder source,
        MacNonVisualComponentCodeGenerationContext context)
    {
        var id = context.Component.Id;
        var i = context.ComponentIndex;
        const string resourceName = "ClassicMacIde.Mac.Runtime.mac_form_timer.c";
        using var stream = EmbeddedSource.Open(typeof(MacTimerComponentCodeGenerator).Assembly, resourceName);
        using var reader = new StreamReader(stream, Encoding.UTF8, detectEncodingFromByteOrderMarks: false);
        source.Append(StrictTemplate.Render(resourceName, reader.ReadToEnd().ReplaceLineEndings(Environment.NewLine),
            new Dictionary<string, string>(StringComparer.Ordinal)
            {
                ["ID"] = id,
                ["INDEX"] = i.ToString(CultureInfo.InvariantCulture),
            }));
    }

    public override void AppendInitialization(
        StringBuilder source,
        MacNonVisualComponentCodeGenerationContext context)
    {
        if (StartsEnabled(context))
        {
            var writer = new CodeWriter(Environment.NewLine);
            writer.AppendInvariantLine($"    MacStudioTimerStart{context.Component.Id}();");
            source.Append(writer.ToString());
        }
    }

    public override void AppendEventLoopHandling(
        StringBuilder source,
        MacNonVisualComponentCodeGenerationContext context)
    {
        var i = context.ComponentIndex;
        var writer = new CodeWriter(Environment.NewLine);
        writer.AppendInvariantLine($"        if (gMacStudioTimerEnabled{i} && TickCount() >= gMacStudioTimerNext{i})");
        writer.AppendLine("        {");
        writer.AppendLine("            unsigned long timerNow = TickCount();");
        writer.AppendInvariantLine($"            gMacStudioTimerNext{i} += gMacStudioTimerInterval{i};");
        writer.AppendInvariantLine($"            if (gMacStudioTimerNext{i} <= timerNow)");
        writer.AppendInvariantLine($"                gMacStudioTimerNext{i} = timerNow + gMacStudioTimerInterval{i};");
        writer.AppendInvariantLine($"            DispatchNonVisualComponentEvent(dialog, {i}, 1);");
        writer.AppendLine("        }");
        source.Append(writer.ToString());
    }
}
