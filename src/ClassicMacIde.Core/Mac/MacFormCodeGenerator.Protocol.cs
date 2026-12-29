using System.Globalization;
using System.Text;
using ClassicMacIde.Core.Designer;
using ClassicMacIde.Core.Generation;

namespace ClassicMacIde.Core.Mac;

public static partial class MacFormCodeGenerator
{
    private static void AppendProtocolRuntimeSource(
        StringBuilder source,
        IReadOnlyList<(DesignerNonVisualComponent component, int ComponentIndex)> protocols,
        short errorEventIndex)
    {
        var writer = new CodeWriter(Environment.NewLine);
        AppendProtocolEventConstants(writer, errorEventIndex);
        AppendProtocolConfiguration(writer, protocols);
        AppendProtocolProgress(writer, protocols);
        source.Append(writer.ToString());

        // The raw literals used the C# checkout's EOL inside each block and AppendLine between blocks.
        var blocks = ReadMacRuntime("mac_form_protocol.c").Split("\n/*@BLOCK_BREAK@*/\n", StringSplitOptions.None);
        source.AppendLine(blocks[0].ReplaceLineEndings(ProtocolRawLineEnding));
        source.AppendLine();
        source.AppendLine(blocks[1][..^1].ReplaceLineEndings(ProtocolRawLineEnding));
        source.AppendLine();
    }

    // The single newline inside this literal follows the same checkout convention as the old protocol literals.
    private const string ProtocolRawLineEnding = """


        """;

    private static string ReadMacRuntime(string name)
    {
        using var stream = EmbeddedSource.Open(typeof(MacFormCodeGenerator).Assembly, "ClassicMacIde.Mac.Runtime." + name);
        using var reader = new StreamReader(stream, Encoding.UTF8, detectEncodingFromByteOrderMarks: false);
        return reader.ReadToEnd();
    }

    private static void AppendProtocolEventConstants(CodeWriter source, short errorEventIndex)
    {
        var progressEventIndex = EventIndex(
            ClassicMacNonVisualComponentCatalog.CreateRegistry(),
            "protocol-transfer",
            "OnProgress");
        var completeEventIndex = EventIndex(
            ClassicMacNonVisualComponentCatalog.CreateRegistry(),
            "protocol-transfer",
            "OnComplete");
        source.AppendLine("#include <OSUtils.h>");
        source.AppendLine("#include <Serial.h>");
        source.AppendLine("#include <stdio.h>");
        source.AppendLine();
        source.AppendInvariantLine($"#define MACSTUDIO_PROTOCOL_ON_PROGRESS {progressEventIndex}");
        source.AppendInvariantLine($"#define MACSTUDIO_PROTOCOL_ON_COMPLETE {completeEventIndex}");
        source.AppendInvariantLine($"#define MACSTUDIO_PROTOCOL_ON_ERROR {errorEventIndex}");
        source.AppendLine();
    }

    private static void AppendProtocolConfiguration(
        CodeWriter source,
        IReadOnlyList<(DesignerNonVisualComponent component, int ComponentIndex)> protocols)
    {
        source.AppendLine("static short MacStudioProtocolConfiguration(");
        source.AppendLine("    const char *componentId, const char **serialId, short *mode,");
        source.AppendLine("    short *timeoutSeconds, const char **fileName, short *componentIndex)");
        source.AppendLine("{");
        foreach (var (component, componentIndex) in protocols)
        {
            var mode = component.Properties.GetValueOrDefault("protocol") switch
            {
                "Xmodem" => 0,
                "XmodemCRC" => 1,
                "Xmodem1K" => 2,
                "Zmodem" => 3,
                _ => 1,
            };
            var timeoutSeconds = short.TryParse(
                component.Properties.GetValueOrDefault("timeoutSeconds"),
                NumberStyles.Integer,
                CultureInfo.InvariantCulture,
                out var parsedTimeout)
                ? Math.Clamp(parsedTimeout, (short)1, (short)120)
                : (short)10;
            var serialId = component.Properties.GetValueOrDefault("serialPortId") ?? string.Empty;
            var fileName = component.Properties.GetValueOrDefault("fileName") ?? "TRANSFER.BIN";
            source.AppendInvariantLine(
                $"    if (strcmp(componentId, \"{EscapeCString(component.Id)}\") == 0)");
            source.AppendLine("    {");
            source.AppendInvariantLine($"        *serialId = \"{EscapeCString(serialId)}\";");
            source.AppendInvariantLine($"        *mode = {mode};");
            source.AppendInvariantLine($"        *timeoutSeconds = {timeoutSeconds};");
            source.AppendInvariantLine($"        *fileName = \"{EscapeCString(fileName)}\";");
            source.AppendInvariantLine($"        *componentIndex = {componentIndex};");
            source.AppendLine("        return 1;");
            source.AppendLine("    }");
        }

        source.AppendLine("    return 0;");
        source.AppendLine("}");
        source.AppendLine();
    }

    private static void AppendProtocolProgress(
        CodeWriter source,
        IReadOnlyList<(DesignerNonVisualComponent component, int ComponentIndex)> protocols)
    {
        source.AppendLine("static short MacStudioProtocolProgressValue(short componentIndex)");
        source.AppendLine("{");
        source.AppendLine("    switch (componentIndex)");
        source.AppendLine("    {");
        foreach (var (_, componentIndex) in protocols)
        {
            source.AppendInvariantLine($"        case {componentIndex}:");
            source.AppendInvariantLine($"            return gMacStudioProtocolProgress{componentIndex};");
        }

        source.AppendLine("        default:");
        source.AppendLine("            return 0;");
        source.AppendLine("    }");
        source.AppendLine("}");
        source.AppendLine();
        source.AppendLine("static void MacStudioProtocolProgressStore(short componentIndex, short value)");
        source.AppendLine("{");
        source.AppendLine("    short *progress = NULL;");
        source.AppendLine("    switch (componentIndex)");
        source.AppendLine("    {");
        foreach (var (_, componentIndex) in protocols)
        {
            source.AppendInvariantLine($"        case {componentIndex}:");
            source.AppendInvariantLine($"            progress = &gMacStudioProtocolProgress{componentIndex};");
            source.AppendLine("            break;");
        }

        source.AppendLine("        default:");
        source.AppendLine("            return;");
        source.AppendLine("    }");
        source.AppendLine("    if (*progress != value)");
        source.AppendLine("    {");
        source.AppendLine("        *progress = value;");
        source.AppendLine(
            "        DispatchNonVisualComponentEvent(gDesignerDialog, componentIndex, MACSTUDIO_PROTOCOL_ON_PROGRESS);");
        source.AppendLine("    }");
        source.AppendLine("}");
        source.AppendLine();
        source.AppendLine(
            "static short MacStudioProtocolFailure(const char *componentId, OSErr error)");
        source.AppendLine("{");
        source.AppendLine(
            "    MacStudioDispatchNonVisualEventById(componentId, MACSTUDIO_PROTOCOL_ON_ERROR);");
        source.AppendLine("    return error;");
        source.AppendLine("}");
        source.AppendLine();
        source.AppendLine("static void MacStudioProtocolComplete(const char *componentId)");
        source.AppendLine("{");
        source.AppendLine(
            "    MacStudioDispatchNonVisualEventById(componentId, MACSTUDIO_PROTOCOL_ON_COMPLETE);");
        source.AppendLine("}");
        source.AppendLine();
    }
}
