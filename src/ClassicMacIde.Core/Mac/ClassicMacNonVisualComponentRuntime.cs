using System.Globalization;
using System.Text;
using ClassicMacIde.Core.Designer;
using ClassicMacIde.Core.Generation;

namespace ClassicMacIde.Core.Mac;

public static partial class MacFormCodeGenerator
{
    private static void AppendNonVisualComponentHeaderDeclarations(
        StringBuilder source,
        IReadOnlyList<DesignerNonVisualComponent> components)
    {
        if (components.Any(component => component.ComponentTypeId == "file-access"))
        {
            source.AppendLine("/** Opens a file with the Standard File dialog and reads it into a caller-owned buffer. */");
            source.AppendLine(
                "short MacStudioFileLoad(const char *componentId, unsigned char *data, long capacity, long *length);");
            source.AppendLine("/** Selects a destination with Standard File and writes a caller-owned buffer. */");
            source.AppendLine(
                "short MacStudioFileSave(const char *componentId, const unsigned char *data, long length);");
        }

        if (components.Any(component => component.ComponentTypeId == "serial-port"))
        {
            source.AppendLine("/** Configures the selected built-in Macintosh serial port. */");
            source.AppendLine("short MacStudioSerialOpen(const char *componentId);");
            source.AppendLine("/** Opens a serial component on port 1 (Modem)/2 (Printer) at the selected baud rate. */");
            source.AppendLine(
                "short MacStudioSerialOpenConfigured(const char *componentId, short portIndex, long baudRate);");
            source.AppendLine("/** Stops pending serial I/O for the selected component. */");
            source.AppendLine("short MacStudioSerialClose(const char *componentId);");
            source.AppendLine("/** Returns the most recent Macintosh serial driver error. */");
            source.AppendLine("short MacStudioGetLastSerialError(const char *componentId);");
            source.AppendLine("/** Reads currently buffered serial bytes without waiting for more data. */");
            source.AppendLine(
                "short MacStudioSerialRead(const char *componentId, unsigned char *data, long capacity, long *readCount);");
            source.AppendLine("/** Writes bytes to the selected serial output port. */");
            source.AppendLine(
                "short MacStudioSerialWrite(const char *componentId, const unsigned char *data, long length);");
        }

        if (components.Any(component => component.ComponentTypeId == "protocol-transfer"))
        {
            source.AppendLine("/** Sends a memory buffer using the configured XMODEM or ZMODEM protocol. */");
            source.AppendLine(
                "short MacStudioProtocolSend(const char *componentId, const unsigned char *data, long length);");
            source.AppendLine("/** Receives a transfer into a caller-owned buffer. */");
            source.AppendLine(
                "short MacStudioProtocolReceive(const char *componentId, unsigned char *data, long capacity, long *length);");
            source.AppendLine("/** Receives an XMODEM transfer with an exact unpadded byte length. */");
            source.AppendLine(
                "short MacStudioProtocolReceiveExact(const char *componentId, unsigned char *data, long capacity, long expectedLength, long *length);");
            source.AppendLine("/** Gets the last transfer progress percentage. */");
            source.AppendLine(
                "short MacStudioProtocolGetProgress(const char *componentId, short *percentage);");
        }

        if (components.Count > 0)
        {
            source.AppendLine();
        }
    }

    private static void AppendNonVisualComponentRuntimeDeclarations(
        StringBuilder source,
        IReadOnlyList<DesignerNonVisualComponent> components)
    {
        if (components.Count > 0)
        {
            source.AppendLine(
                "static void MacStudioDispatchNonVisualEventById(const char *componentId, short eventIndex);");
        }
        for (var index = 0; index < components.Count; index++)
        {
            if (components[index].ComponentTypeId == "serial-port")
            {
                source.AppendLine(
                    $"static Boolean gMacStudioSerialOpen{index + 1} = false;");
                source.AppendLine(
                    $"static short gMacStudioSerialInputRef{index + 1} = 0;");
                source.AppendLine(
                    $"static short gMacStudioSerialOutputRef{index + 1} = 0;");
                source.AppendLine(
                    $"static OSErr gMacStudioLastSerialError{index + 1} = noErr;");
                source.AppendLine(
                    $"static unsigned char gMacStudioSerialBuffer{index + 1}[512];");
            }
            else if (components[index].ComponentTypeId == "protocol-transfer")
            {
                source.AppendLine(
                    $"static short gMacStudioProtocolProgress{index + 1} = 0;");
            }
        }
    }

    private static void AppendNonVisualComponentRuntimeSource(
        StringBuilder source,
        IReadOnlyList<DesignerNonVisualComponent> components,
        DesignerNonVisualComponentRegistry componentRegistry)
    {
        if (components.Count == 0)
        {
            return;
        }

        source.AppendLine();
        source.AppendLine("static short MacStudioNonVisualComponentIndex(const char *componentId)");
        source.AppendLine("{");
        source.AppendLine("    if (componentId == NULL)");
        source.AppendLine("        return 0;");
        for (var index = 0; index < components.Count; index++)
        {
            source.AppendLine(
                $"    if (strcmp(componentId, \"{EscapeCString(components[index].Id)}\") == 0)");
            source.AppendLine($"        return {index + 1};");
        }
        source.AppendLine("    return 0;");
        source.AppendLine("}");
        source.AppendLine();
        source.AppendLine("static void MacStudioDispatchNonVisualEventById(const char *componentId, short eventIndex)");
        source.AppendLine("{");
        source.AppendLine("    short componentIndex = MacStudioNonVisualComponentIndex(componentId);");
        source.AppendLine("    if (componentIndex > 0)");
        source.AppendLine(
            "        DispatchNonVisualComponentEvent(gDesignerDialog, componentIndex, eventIndex);");
        source.AppendLine("}");
        source.AppendLine();

        var fileComponents = components
            .Select((component, index) => (component, ComponentIndex: index + 1))
            .Where(item => item.component.ComponentTypeId == "file-access")
            .ToArray();
        var serialComponents = components
            .Select((component, index) => (component, ComponentIndex: index + 1))
            .Where(item => item.component.ComponentTypeId == "serial-port")
            .ToArray();
        if (fileComponents.Length > 0)
        {
            AppendFileRuntimeSource(
                source,
                fileComponents,
                EventIndex(componentRegistry, "file-access", "OnError"));
        }
        if (serialComponents.Length > 0)
        {
            AppendSerialRuntimeSource(
                source,
                serialComponents,
                EventIndex(componentRegistry, "serial-port", "OnError"));
        }
        var protocolComponents = components
            .Select((component, index) => (component, ComponentIndex: index + 1))
            .Where(item => item.component.ComponentTypeId == "protocol-transfer")
            .ToArray();
        if (protocolComponents.Length > 0)
        {
            AppendProtocolRuntimeSource(
                source,
                protocolComponents,
                EventIndex(componentRegistry, "protocol-transfer", "OnError"));
        }
    }

    private static short EventIndex(
        DesignerNonVisualComponentRegistry componentRegistry,
        string componentTypeId,
        string eventId)
    {
        var index = componentRegistry.GetRequired(componentTypeId).Events
            .ToList()
            .FindIndex(eventDefinition => eventDefinition.Id == eventId);
        return index < 0 ? (short)0 : (short)(index + 1);
    }

    private static void AppendNonVisualComponentCleanup(
        StringBuilder source,
        IReadOnlyList<DesignerNonVisualComponent> components)
    {
        for (var index = 0; index < components.Count; index++)
        {
            var component = components[index];
            if (component.ComponentTypeId != "serial-port")
            {
                continue;
            }

            source.AppendLine(
                $"    if (gMacStudioSerialOpen{index + 1})");
            source.AppendLine(
                $"        MacStudioSerialClose(\"{EscapeCString(component.Id)}\");");
        }
    }

    private static void AppendSerialPortEventPolling(
        StringBuilder source,
        IReadOnlyList<DesignerNonVisualComponent> components,
        DesignerNonVisualComponentRegistry componentRegistry)
    {
        for (var index = 0; index < components.Count; index++)
        {
            var component = components[index];
            if (component.ComponentTypeId != "serial-port")
            {
                continue;
            }

            var events = componentRegistry.GetRequired(component.ComponentTypeId).Events;
            var dataAvailableIndex = events
                .ToList()
                .FindIndex(eventDefinition => eventDefinition.Id == "OnDataAvailable") + 1;
            var errorIndex = events
                .ToList()
                .FindIndex(eventDefinition => eventDefinition.Id == "OnError") + 1;
            source.AppendLine($"        if (gMacStudioSerialOpen{index + 1})");
            source.AppendLine("        {");
            source.AppendLine("            LONGINT serialAvailable = 0;");
            source.AppendLine(
                $"            OSErr serialStatus = SerGetBuf(gMacStudioSerialInputRef{index + 1}, &serialAvailable);");
            source.AppendLine("            if (serialStatus != noErr)");
            source.AppendLine("            {");
            source.AppendLine(
                $"                gMacStudioLastSerialError{index + 1} = serialStatus;");
            source.AppendLine(
                $"                DispatchNonVisualComponentEvent(dialog, {index + 1}, {errorIndex});");
            source.AppendLine("            }");
            if (component.Events.ContainsKey("OnDataAvailable"))
            {
                source.AppendLine("            else if (serialAvailable > 0)");
                source.AppendLine(
                    $"                DispatchNonVisualComponentEvent(dialog, {index + 1}, {dataAvailableIndex});");
            }
            source.AppendLine("        }");
        }
    }

    private static void AppendFileRuntimeSource(
        StringBuilder source,
        IReadOnlyList<(DesignerNonVisualComponent component, int ComponentIndex)> files,
        short errorEventIndex)
    {
        var declarations = new CodeWriter(Environment.NewLine);
        foreach (var (component, componentIndex) in files)
        {
            AppendPascalStringArray(
                declarations,
                $"gMacStudioFileOpenPrompt{componentIndex}",
                component.Properties.GetValueOrDefault("openPrompt") ?? "Open:");
            AppendPascalStringArray(
                declarations,
                $"gMacStudioFileSavePrompt{componentIndex}",
                component.Properties.GetValueOrDefault("savePrompt") ?? "Save as:");
            AppendPascalStringArray(
                declarations,
                $"gMacStudioFileDefaultName{componentIndex}",
                component.Properties.GetValueOrDefault("defaultName") ?? "Untitled");
        }

        source.Append(declarations.ToString());

        var cases = new CodeWriter(Environment.NewLine);
        foreach (var (component, componentIndex) in files)
        {
            cases.AppendInvariantLine(
                $"    if (strcmp(componentId, \"{EscapeCString(component.Id)}\") == 0)");
            cases.AppendLine("    {");
            cases.AppendInvariantLine($"        *openPrompt = gMacStudioFileOpenPrompt{componentIndex};");
            cases.AppendInvariantLine($"        *savePrompt = gMacStudioFileSavePrompt{componentIndex};");
            cases.AppendInvariantLine($"        *defaultName = gMacStudioFileDefaultName{componentIndex};");
            cases.AppendInvariantLine(
                $"        *fileType = '{component.Properties.GetValueOrDefault("fileType") ?? "TEXT"}';");
            cases.AppendLine("        return 1;");
            cases.AppendLine("    }");
        }

        source.Append(RenderMacRuntime("mac_form_file.c", new Dictionary<string, string>(StringComparer.Ordinal)
        {
            ["FILE_CASES"] = cases.ToString(),
            ["ERROR_EVENT"] = errorEventIndex.ToString(CultureInfo.InvariantCulture),
        }));
    }

    private static string RenderMacRuntime(string name, IReadOnlyDictionary<string, string> values) =>
        StrictTemplate.Render(name, ReadMacRuntime(name).ReplaceLineEndings(Environment.NewLine), values);

    private static void AppendSerialRuntimeSource(
        StringBuilder source,
        IReadOnlyList<(DesignerNonVisualComponent component, int ComponentIndex)> serialPorts,
        short errorEventIndex)
    {
        var slots = new Dictionary<string, string>(StringComparer.Ordinal)
        {
            ["DRIVER_DECLARATIONS"] = SerialDriverDeclarations(serialPorts),
            ["CONFIGURATION_CASES"] = SerialConfigurationCases(serialPorts),
            ["ERROR_EVENT"] = errorEventIndex.ToString(CultureInfo.InvariantCulture),
        };
        AddSerialStateCases(slots, serialPorts);
        AddSerialDriverCases(slots, serialPorts);

        source.Append(RenderMacRuntime("mac_form_serial.c", slots));
    }

    private static string SerialDriverDeclarations(
        IReadOnlyList<(DesignerNonVisualComponent component, int ComponentIndex)> serialPorts)
    {
        var writer = new CodeWriter(Environment.NewLine);
        foreach (var (_, componentIndex) in serialPorts)
        {
            AppendPascalStringArray(
                writer,
                $"gMacStudioSerialModemInputDriverName{componentIndex}",
                ".AIn");
            AppendPascalStringArray(
                writer,
                $"gMacStudioSerialModemOutputDriverName{componentIndex}",
                ".AOut");
            AppendPascalStringArray(
                writer,
                $"gMacStudioSerialPrinterInputDriverName{componentIndex}",
                ".BIn");
            AppendPascalStringArray(
                writer,
                $"gMacStudioSerialPrinterOutputDriverName{componentIndex}",
                ".BOut");
            writer.AppendInvariantLine(
                $"static short gMacStudioSerialPortOverride{componentIndex} = 0;");
            writer.AppendInvariantLine(
                $"static long gMacStudioSerialBaudOverride{componentIndex} = 0;");
        }
        return writer.ToString();
    }

    private static string SerialConfigurationCases(
        IReadOnlyList<(DesignerNonVisualComponent component, int ComponentIndex)> serialPorts)
    {
        var writer = new CodeWriter(Environment.NewLine);
        foreach (var (component, componentIndex) in serialPorts)
        {
            var defaultPrinterPort =
                component.Properties.GetValueOrDefault("port") == "Printer";
            var inputRef = defaultPrinterPort ? "PRNTRIRNUM" : "MODEMIRNUM";
            var outputRef = defaultPrinterPort ? "PRNTRORNUM" : "MODEMORNUM";
            var baud = component.Properties.GetValueOrDefault("baud") switch
            {
                "300" => "baud300",
                "1200" => "baud1200",
                "2400" => "baud2400",
                "4800" => "baud4800",
                "9600" => "baud9600",
                "19200" => "baud19200",
                "38400" => "baud38400",
                "57600" => "baud57600",
                _ => "baud9600",
            };
            var dataBits = component.Properties.GetValueOrDefault("dataBits") == "7"
                ? "data7"
                : "data8";
            var parity = component.Properties.GetValueOrDefault("parity") switch
            {
                "Even" => "evenParity",
                "Odd" => "oddParity",
                _ => "noParity",
            };
            var stopBits = component.Properties.GetValueOrDefault("stopBits") == "2"
                ? "stop20"
                : "stop10";
            var flowControl = component.Properties.GetValueOrDefault("flowControl") ?? "None";
            writer.AppendInvariantLine(
                $"    if (strcmp(componentId, \"{EscapeCString(component.Id)}\") == 0)");
            writer.AppendLine("    {");
            writer.AppendInvariant($"        *inputRef = gMacStudioSerialPortOverride{componentIndex} == 0 ? {inputRef} : ")
                .AppendInvariantLine($"gMacStudioSerialPortOverride{componentIndex} == 1 ? MODEMIRNUM : PRNTRIRNUM;");
            writer.AppendInvariant($"        *outputRef = gMacStudioSerialPortOverride{componentIndex} == 0 ? {outputRef} : ")
                .AppendInvariantLine($"gMacStudioSerialPortOverride{componentIndex} == 1 ? MODEMORNUM : PRNTRORNUM;");
            writer.AppendInvariant($"        *configuration = (gMacStudioSerialBaudOverride{componentIndex} == 0 ? {baud} : ")
                .AppendInvariant($"MacStudioSerialBaudConfiguration(gMacStudioSerialBaudOverride{componentIndex}))")
                .AppendInvariantLine($" | {dataBits} | {parity} | {stopBits};");
            writer.AppendLine("        handshake->fXOn = 0;");
            writer.AppendLine("        handshake->fCTS = 0;");
            writer.AppendLine("        handshake->xOn = 0x11;");
            writer.AppendLine("        handshake->xOff = 0x13;");
            writer.AppendLine("        handshake->errs = 0;");
            writer.AppendLine("        handshake->evts = 0;");
            writer.AppendLine("        handshake->fInX = 0;");
            writer.AppendLine("        handshake->null = 0;");
            if (flowControl == "Hardware")
            {
                writer.AppendLine("        handshake->fCTS = 1;");
            }
            else if (flowControl == "Software")
            {
                writer.AppendLine("        handshake->fXOn = 1;");
                writer.AppendLine("        handshake->fInX = 1;");
            }
            writer.AppendInvariantLine($"        return {componentIndex};");
            writer.AppendLine("    }");
        }
        return writer.ToString();
    }

    private static void AddSerialStateCases(
        Dictionary<string, string> slots,
        IReadOnlyList<(DesignerNonVisualComponent component, int ComponentIndex)> serialPorts)
    {
        var setOpen = new CodeWriter(Environment.NewLine);
        var isOpen = new CodeWriter(Environment.NewLine);
        var setReferences = new CodeWriter(Environment.NewLine);
        var getReferences = new CodeWriter(Environment.NewLine);
        var setError = new CodeWriter(Environment.NewLine);
        var getError = new CodeWriter(Environment.NewLine);
        foreach (var (component, componentIndex) in serialPorts)
        {
            setOpen.AppendInvariantLine($"        case {componentIndex}:");
            setOpen.AppendInvariantLine($"            gMacStudioSerialOpen{componentIndex} = isOpen;");
            setOpen.AppendLine("            break;");

            isOpen.AppendInvariantLine($"        case {componentIndex}:");
            isOpen.AppendInvariantLine($"            return gMacStudioSerialOpen{componentIndex};");

            setReferences.AppendInvariantLine($"        case {componentIndex}:");
            setReferences.AppendInvariantLine(
                $"            gMacStudioSerialInputRef{componentIndex} = inputRef;");
            setReferences.AppendInvariantLine(
                $"            gMacStudioSerialOutputRef{componentIndex} = outputRef;");
            setReferences.AppendLine("            break;");

            getReferences.AppendInvariantLine($"        case {componentIndex}:");
            getReferences.AppendInvariantLine(
                $"            if (!gMacStudioSerialOpen{componentIndex})");
            getReferences.AppendLine("                return false;");
            getReferences.AppendInvariantLine(
                $"            *inputRef = gMacStudioSerialInputRef{componentIndex};");
            getReferences.AppendInvariantLine(
                $"            *outputRef = gMacStudioSerialOutputRef{componentIndex};");
            getReferences.AppendLine("            if (*inputRef == 0 || *outputRef == 0)");
            getReferences.AppendLine("                return false;");
            getReferences.AppendLine("            return true;");

            setError.AppendInvariantLine($"        case {componentIndex}:");
            setError.AppendInvariantLine(
                $"            gMacStudioLastSerialError{componentIndex} = error;");
            setError.AppendLine("            break;");

            getError.AppendInvariantLine(
                $"    if (strcmp(componentId, \"{EscapeCString(component.Id)}\") == 0)");
            getError.AppendInvariantLine(
                $"        return gMacStudioLastSerialError{componentIndex};");
        }

        slots["SET_OPEN_CASES"] = setOpen.ToString();
        slots["IS_OPEN_CASES"] = isOpen.ToString();
        slots["SET_REFERENCES_CASES"] = setReferences.ToString();
        slots["GET_REFERENCES_CASES"] = getReferences.ToString();
        slots["SET_ERROR_CASES"] = setError.ToString();
        slots["GET_ERROR_CASES"] = getError.ToString();
    }

    private static void AddSerialDriverCases(
        Dictionary<string, string> slots,
        IReadOnlyList<(DesignerNonVisualComponent component, int ComponentIndex)> serialPorts)
    {
        var openDriver = new CodeWriter(Environment.NewLine);
        var setBuffer = new CodeWriter(Environment.NewLine);
        var setOverrides = new CodeWriter(Environment.NewLine);
        foreach (var (_, componentIndex) in serialPorts)
        {
            openDriver.AppendInvariantLine($"        case {componentIndex}:");
            openDriver.Append("            error = OpenDriver(configuredInputRef == PRNTRIRNUM ? ")
                .AppendInvariant($"gMacStudioSerialPrinterInputDriverName{componentIndex} : ")
                .AppendInvariantLine($"gMacStudioSerialModemInputDriverName{componentIndex}, inputRef);");
            openDriver.AppendLine("            if (error != noErr)");
            openDriver.AppendLine("                return error;");
            openDriver.Append("            error = OpenDriver(configuredOutputRef == PRNTRORNUM ? ")
                .AppendInvariant($"gMacStudioSerialPrinterOutputDriverName{componentIndex} : ")
                .AppendInvariantLine($"gMacStudioSerialModemOutputDriverName{componentIndex}, outputRef);");
            openDriver.AppendLine("            if (error != noErr)");
            openDriver.AppendLine("            {");
            openDriver.AppendLine("                CloseDriver(*inputRef);");
            openDriver.AppendLine("                *inputRef = 0;");
            openDriver.AppendLine("                return error;");
            openDriver.AppendLine("            }");
            openDriver.AppendLine("            return noErr;");

            setBuffer.AppendInvariantLine($"        case {componentIndex}:");
            setBuffer.AppendInvariant($"            return SerSetBuf(inputRef, (Ptr)gMacStudioSerialBuffer{componentIndex}, ")
                .AppendInvariantLine($"(short)sizeof(gMacStudioSerialBuffer{componentIndex}));");

            setOverrides.AppendInvariantLine($"        case {componentIndex}:");
            setOverrides.AppendInvariantLine(
                $"            gMacStudioSerialPortOverride{componentIndex} = portIndex;");
            setOverrides.AppendInvariantLine(
                $"            gMacStudioSerialBaudOverride{componentIndex} = baudRate;");
            setOverrides.AppendLine("            break;");
        }

        slots["OPEN_DRIVER_CASES"] = openDriver.ToString();
        slots["SET_BUFFER_CASES"] = setBuffer.ToString();
        slots["SET_OVERRIDES_CASES"] = setOverrides.ToString();
    }

    private static void AppendPascalStringArray(
        CodeWriter source,
        string identifier,
        string value)
    {
        var bytes = Encoding.ASCII.GetBytes(value);
        source.AppendInvariant($"static const unsigned char {identifier}[] = {{ {bytes.Length}");
        foreach (var valueByte in bytes)
        {
            source.AppendInvariant($", {valueByte}");
        }
        source.AppendLine(" };");
    }
}
