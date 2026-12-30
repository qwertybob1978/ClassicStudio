static int BridgeWriteRaw(const char *text)
{
    long count = (long)strlen(text);
    if (gTelemetryFile < 0 || gTelemetryFailed)
        return 0;
    if (FSWrite(gTelemetryFile, &count, text) != noErr ||
        count != (long)strlen(text))
    {
        gTelemetryFailed = 1;
        return 0;
    }
    return 1;
}

static void BridgeWriteField(const char *text)
{
    static const char hex[] = "0123456789ABCDEF";
    char encoded[256];
    short encodedLength = 0;
    while (*text != '\0')
    {
        unsigned char value = (unsigned char)*text++;
        short sequenceLength;
        if ((value >= 'A' && value <= 'Z') ||
            (value >= 'a' && value <= 'z') ||
            (value >= '0' && value <= '9') ||
            value == '.' || value == '_' || value == '-')
        {
            sequenceLength = 1;
        }
        else
        {
            sequenceLength = 3;
        }
        if (encodedLength + sequenceLength >= sizeof(encoded))
        {
            encoded[encodedLength] = '\0';
            if (!BridgeWriteRaw(encoded))
                return;
            encodedLength = 0;
        }
        if (sequenceLength == 1)
            encoded[encodedLength++] = (char)value;
        else
        {
            encoded[encodedLength++] = '%';
            encoded[encodedLength++] = hex[value >> 4];
            encoded[encodedLength++] = hex[value & 15];
        }
    }
    if (encodedLength > 0)
    {
        encoded[encodedLength] = '\0';
        BridgeWriteRaw(encoded);
    }
}

static void BridgeWriteNumber(int value)
{
    char digits[12];
    int cursor = 11;
    digits[cursor] = '\0';
    do
    {
        digits[--cursor] = (char)('0' + (value % 10));
        value /= 10;
    } while (value > 0 && cursor > 0);
    BridgeWriteRaw(&digits[cursor]);
}

static void BridgeWriteLine(void)
{
    BridgeWriteRaw("\r");
}

static void BridgeWriteError(const char *code, const char *message)
{
    BridgeWriteRaw("ERROR|");
    BridgeWriteField(code);
    BridgeWriteRaw("|");
    BridgeWriteField(message);
    BridgeWriteLine();
    gTestFailed = 1;
}

static void BridgeWriteEvent(const char *action, const char *id, const char *outcome)
{
    BridgeWriteRaw("EVENT|");
    BridgeWriteField(action);
    BridgeWriteRaw("|");
    BridgeWriteField(id);
    BridgeWriteRaw("|");
    BridgeWriteField(outcome);
    BridgeWriteLine();
    if (strcmp(outcome, "HANDLED") != 0)
        gTestFailed = 1;
}

static Handle DesignerDialogItem(DialogPtr dialog, short item)
{
    short itemType;
    Handle itemHandle;
    Rect itemBounds;
    GetDialogItem(dialog, item, &itemType, &itemHandle, &itemBounds);
    return itemHandle;
}

