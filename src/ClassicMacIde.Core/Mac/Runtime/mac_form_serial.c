/*@DRIVER_DECLARATIONS@*/
static short MacStudioSerialBaudConfiguration(long baudRate)
{
    switch (baudRate)
    {
        case 300: return baud300;
        case 600: return baud600;
        case 1200: return baud1200;
        case 1800: return baud1800;
        case 2400: return baud2400;
        case 3600: return baud3600;
        case 4800: return baud4800;
        case 7200: return baud7200;
        case 9600: return baud9600;
        case 14400: return baud14400;
        case 19200: return baud19200;
        case 28800: return baud28800;
        case 38400: return baud38400;
        case 57600: return baud57600;
        default: return -1;
    }
}

static short MacStudioSerialConfiguration(
    const char *componentId, short *inputRef, short *outputRef,
    short *configuration, SerShk *handshake)
{
/*@CONFIGURATION_CASES@*/    return 0;
}

static void MacStudioSetSerialOpenState(short componentIndex, Boolean isOpen)
{
    switch (componentIndex)
    {
/*@SET_OPEN_CASES@*/        default:
            break;
    }
}

static Boolean MacStudioSerialIsOpen(short componentIndex)
{
    switch (componentIndex)
    {
/*@IS_OPEN_CASES@*/        default:
            return false;
    }
}

static void MacStudioSetSerialReferences(
    short componentIndex, short inputRef, short outputRef)
{
    switch (componentIndex)
    {
/*@SET_REFERENCES_CASES@*/        default:
            break;
    }
}

static Boolean MacStudioGetSerialReferences(
    short componentIndex, short *inputRef, short *outputRef)
{
    if (inputRef == NULL || outputRef == NULL)
        return false;
    switch (componentIndex)
    {
/*@GET_REFERENCES_CASES@*/        default:
            return false;
    }
}

static void MacStudioSetLastSerialError(short componentIndex, OSErr error)
{
    switch (componentIndex)
    {
/*@SET_ERROR_CASES@*/        default:
            break;
    }
}

short MacStudioGetLastSerialError(const char *componentId)
{
    if (componentId == NULL)
        return paramErr;
/*@GET_ERROR_CASES@*/    return paramErr;
}

static OSErr MacStudioOpenSerialDrivers(
    short componentIndex, short *inputRef, short *outputRef)
{
    short configuredInputRef;
    short configuredOutputRef;
    OSErr error;
    if (inputRef == NULL || outputRef == NULL)
        return paramErr;
    configuredInputRef = *inputRef;
    configuredOutputRef = *outputRef;
    *inputRef = 0;
    *outputRef = 0;
    switch (componentIndex)
    {
/*@OPEN_DRIVER_CASES@*/        default:
            return paramErr;
    }
}

static OSErr MacStudioSetSerialBuffer(short componentIndex, short inputRef)
{
    switch (componentIndex)
    {
/*@SET_BUFFER_CASES@*/        default:
            return paramErr;
    }
}

static void MacStudioSetSerialOverrides(
    short componentIndex, short portIndex, long baudRate)
{
    switch (componentIndex)
    {
/*@SET_OVERRIDES_CASES@*/        default:
            break;
    }
}

short MacStudioSerialOpen(const char *componentId)
{
    short inputRef = 0;
    short outputRef = 0;
    short configuration = 0;
    short componentIndex;
    SerShk handshake;
    OSErr error;
    if (componentId == NULL)
        return paramErr;
    componentIndex = MacStudioSerialConfiguration(
        componentId, &inputRef, &outputRef, &configuration, &handshake);
    if (componentIndex == 0)
        return paramErr;
    MacStudioSetLastSerialError(componentIndex, noErr);
    if (MacStudioSerialIsOpen(componentIndex))
        return noErr;
    error = MacStudioOpenSerialDrivers(componentIndex, &inputRef, &outputRef);
    if (error != noErr)
        goto serial_open_failed;
    error = SerReset(inputRef, configuration);
    if (error == noErr)
        error = SerReset(outputRef, configuration);
    if (error == noErr)
        error = MacStudioSetSerialBuffer(componentIndex, inputRef);
    if (error == noErr)
        error = SerHShake(inputRef, &handshake);
    if (error != noErr)
    {
        if (outputRef != 0)
            CloseDriver(outputRef);
        if (inputRef != 0)
            CloseDriver(inputRef);
        goto serial_open_failed;
    }
    MacStudioSetSerialReferences(componentIndex, inputRef, outputRef);
    MacStudioSetSerialOpenState(componentIndex, true);
    return noErr;
serial_open_failed:
    MacStudioSetLastSerialError(componentIndex, error);
    MacStudioSetSerialOpenState(componentIndex, false);
    MacStudioSetSerialReferences(componentIndex, 0, 0);
    MacStudioDispatchNonVisualEventById(componentId, /*@ERROR_EVENT@*/);
    return error;
}

short MacStudioSerialOpenConfigured(
    const char *componentId, short portIndex, long baudRate)
{
    short inputRef = 0;
    short outputRef = 0;
    short configuration = 0;
    short componentIndex;
    SerShk handshake;
    OSErr error;
    if (componentId == NULL || portIndex < 0 || portIndex > 2)
        return paramErr;
    if (baudRate != 0 && MacStudioSerialBaudConfiguration(baudRate) < 0)
        return paramErr;
    componentIndex = MacStudioSerialConfiguration(
        componentId, &inputRef, &outputRef, &configuration, &handshake);
    if (componentIndex == 0)
        return paramErr;
    if (MacStudioSerialIsOpen(componentIndex))
    {
        error = MacStudioSerialClose(componentId);
        if (error != noErr)
            return error;
    }
    MacStudioSetSerialOverrides(componentIndex, portIndex, baudRate);
    return MacStudioSerialOpen(componentId);
}

static OSErr MacStudioKillSerialIO(short serialRefNum)
{
    ParamBlockRec parameterBlock;
    memset(&parameterBlock, 0, sizeof(parameterBlock));
    parameterBlock.cntrlParam.ioCRefNum = serialRefNum;
    return PBKillIOSync(&parameterBlock);
}

short MacStudioSerialClose(const char *componentId)
{
    short inputRef = 0;
    short outputRef = 0;
    short configuration = 0;
    short componentIndex;
    SerShk handshake;
    OSErr error;
    OSErr closeError;
    if (componentId == NULL)
        return paramErr;
    componentIndex = MacStudioSerialConfiguration(
        componentId, &inputRef, &outputRef, &configuration, &handshake);
    if (componentIndex == 0)
        return paramErr;
    if (!MacStudioGetSerialReferences(componentIndex, &inputRef, &outputRef))
        return noErr;
    error = MacStudioKillSerialIO(inputRef);
    closeError = MacStudioKillSerialIO(outputRef);
    if (error == noErr)
        error = closeError;
    closeError = CloseDriver(outputRef);
    if (error == noErr)
        error = closeError;
    closeError = CloseDriver(inputRef);
    if (error == noErr)
        error = closeError;
    MacStudioSetSerialReferences(componentIndex, 0, 0);
    MacStudioSetSerialOpenState(componentIndex, false);
    if (error != noErr)
    {
        MacStudioSetLastSerialError(componentIndex, error);
        MacStudioDispatchNonVisualEventById(componentId, /*@ERROR_EVENT@*/);
    }
    return error;
}

short MacStudioSerialRead(
    const char *componentId, unsigned char *data,
    long capacity, long *readCount)
{
    short inputRef = 0;
    short outputRef = 0;
    short configuration = 0;
    short componentIndex;
    long available = 0;
    LONGINT count;
    SerShk handshake;
    OSErr error;
    if (componentId == NULL || data == NULL || readCount == NULL || capacity < 0)
        return paramErr;
    *readCount = 0;
    componentIndex = MacStudioSerialConfiguration(
        componentId, &inputRef, &outputRef, &configuration, &handshake);
    if (componentIndex == 0 || !MacStudioGetSerialReferences(componentIndex, &inputRef, &outputRef))
        return paramErr;
    if (capacity == 0)
        return noErr;
    error = SerGetBuf(inputRef, &available);
    if (error != noErr)
        goto serial_read_error;
    if (available <= 0)
        return noErr;
    count = available < capacity ? available : capacity;
    error = FSRead(inputRef, &count, data);
    if (error != noErr)
        goto serial_read_error;
    *readCount = count;
    return noErr;
serial_read_error:
    MacStudioSetLastSerialError(componentIndex, error);
    MacStudioDispatchNonVisualEventById(componentId, /*@ERROR_EVENT@*/);
    return error;
}

short MacStudioSerialWrite(
    const char *componentId, const unsigned char *data, long length)
{
    short inputRef = 0;
    short outputRef = 0;
    short configuration = 0;
    short componentIndex;
    LONGINT count;
    SerShk handshake;
    OSErr error;
    if (componentId == NULL || (data == NULL && length > 0) || length < 0)
        return paramErr;
    componentIndex = MacStudioSerialConfiguration(
        componentId, &inputRef, &outputRef, &configuration, &handshake);
    if (componentIndex == 0 || !MacStudioGetSerialReferences(componentIndex, &inputRef, &outputRef))
        return paramErr;
    if (length == 0)
        return noErr;
    count = length;
    error = FSWrite(outputRef, &count, data);
    if (error == noErr && count != length)
        error = ioErr;
    if (error != noErr)
        MacStudioDispatchNonVisualEventById(componentId, /*@ERROR_EVENT@*/);
    return error;
}

