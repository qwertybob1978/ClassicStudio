static int BridgeStart(void)
{
    ProcessSerialNumber processNumber;
    ProcessInfoRec processInfo;
    Str255 processName;
    FSSpec appSpec;
    FSSpec telemetrySpec;
    unsigned char telemetryName[256];
    const char *telemetryFileName = "MacStudio.out";
    OSErr error;
    error = GetCurrentProcess(&processNumber);
    if (error != noErr)
        return 0;
    memset(&processInfo, 0, sizeof(processInfo));
    processInfo.processInfoLength = sizeof(processInfo);
    processInfo.processName = processName;
    processInfo.processAppSpec = &appSpec;
    error = GetProcessInformation(&processNumber, &processInfo);
    if (error != noErr)
        return 0;
    telemetryName[0] = (unsigned char)strlen(telemetryFileName);
    memcpy(&telemetryName[1], telemetryFileName, telemetryName[0]);
    error = FSMakeFSSpec(appSpec.vRefNum, 2, (ConstStringPtr)telemetryName, &telemetrySpec);
    if (error == noErr)
    {
        error = FSpDelete(&telemetrySpec);
        if (error != noErr)
            return 0;
    }
    else if (error != fnfErr)
        return 0;
    error = FSpCreate(&telemetrySpec, 'MIDE', 'TEXT', smSystemScript);
    if (error != noErr)
        return 0;
    error = FSpOpenDF(&telemetrySpec, fsWrPerm, &gTelemetryFile);
    if (error != noErr)
        return 0;
    gTelemetryVolumeRefNum = telemetrySpec.vRefNum;
    BridgeWriteRaw("/*@VERSION@*/\rREADY\r");
    return !gTelemetryFailed;
}

static void BridgeWriteMetadata(void)
{
    Rect bounds;
    BridgeWriteRaw("FORM|");
    BridgeWriteField("/*@TITLE@*/");
    BridgeWriteLine();
/*@CONTROLS@*/}

