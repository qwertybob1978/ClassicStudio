static int BridgeProcessRequest(void)
{
    ProcessSerialNumber processNumber;
    ProcessInfoRec processInfo;
    Str255 processName;
    FSSpec appSpec;
    FSSpec requestSpec;
    unsigned char requestName[256];
    const char *requestFileName = "MacStudio.in";
    OSErr error;
    short requestFile;
    long requestLength;
    long bytesRead;
    char request[4097];
    char *line;
    int quitSeen = 0;
    error = GetCurrentProcess(&processNumber);
    if (error != noErr)
    {
        BridgeWriteError("PROCESS_INFO", "Could not identify the application volume");
        return 1;
    }
    memset(&processInfo, 0, sizeof(processInfo));
    processInfo.processInfoLength = sizeof(processInfo);
    processInfo.processName = processName;
    processInfo.processAppSpec = &appSpec;
    error = GetProcessInformation(&processNumber, &processInfo);
    if (error != noErr)
    {
        BridgeWriteError("PROCESS_INFO", "Could not locate the application volume");
        return 1;
    }
    requestName[0] = (unsigned char)strlen(requestFileName);
    memcpy(&requestName[1], requestFileName, requestName[0]);
    error = FSMakeFSSpec(appSpec.vRefNum, 2, (ConstStringPtr)requestName, &requestSpec);
    if (error == fnfErr)
        return 0;
    if (error != noErr)
    {
        BridgeWriteError("REQUEST_FILE", "Could not locate the request file");
        return 1;
    }
    error = FSpOpenDF(&requestSpec, fsRdPerm, &requestFile);
    if (error != noErr)
    {
        BridgeWriteError("REQUEST_FILE", "Could not open the request file");
        return 1;
    }
    gTestSession = 1;
    error = GetEOF(requestFile, &requestLength);
    if (error != noErr || requestLength < 1 || requestLength > 4096)
    {
        FSClose(requestFile);
        BridgeWriteError("REQUEST_SIZE", "Request file must contain 1 to 4096 bytes");
        return 1;
    }
    bytesRead = requestLength;
    error = FSRead(requestFile, &bytesRead, request);
    FSClose(requestFile);
    if (error != noErr || bytesRead != requestLength)
    {
        BridgeWriteError("REQUEST_READ", "Could not read the complete request file");
        return 1;
    }
    request[requestLength] = '\0';
    line = strtok(request, "\r\n");
    if (line == NULL || strcmp(line, "/*@VERSION@*/") != 0)
    {
        BridgeWriteError("PROTOCOL", "Request protocol header is invalid");
        return 1;
    }
    while ((line = strtok(NULL, "\r\n")) != NULL)
    {
        if (strcmp(line, "QUERY_FORM") == 0)
            continue;
        if (strncmp(line, "CLICK|", 6) == 0)
        {
            const char *id = line + 6;
            short item = BridgeControlItem(id);
            int result;
            if (item == 0)
            {
                BridgeWriteError("UNKNOWN_CONTROL", id);
                continue;
            }
            result = HandleDesignerControl(item);
            if (result == 0)
                DispatchUserControlEvent(gDesignerDialog, item);
            ApplyRadioGroupSelection(item);
            switch (item)
            {
/*@WIDGETS@*/                default:
                    break;
            }
            BridgeWriteEvent("CLICK", id, result == 0 ? "HANDLED" : "UNHANDLED");
            continue;
        }
        if (strncmp(line, "GET_TEXT|", 9) == 0)
        {
            const char *id = line + 9;
            unsigned char value[256];
            char printable[256];
            if (MacStudioGetControlText(gDesignerDialog, id, value) != noErr)
            {
                BridgeWriteError("GET_TEXT", id);
                continue;
            }
            memcpy(printable, value + 1, value[0]);
            printable[value[0]] = '\0';
            BridgeWriteRaw("TEXT|");
            BridgeWriteField(id);
            BridgeWriteRaw("|");
            BridgeWriteField(printable);
            BridgeWriteLine();
            continue;
        }
        if (strncmp(line, "WAIT|", 5) == 0)
        {
            long waitTicks = atol(line + 5);
            unsigned long waitUntil;
            EventRecord waitEvent;
            DialogPtr dialog = gDesignerDialog;
            if (waitTicks < 1 || waitTicks > 3600)
            {
                BridgeWriteError("WAIT", "Tick count out of range");
                continue;
            }
            waitUntil = TickCount() + (unsigned long)waitTicks;
            while (TickCount() < waitUntil)
            {
                WaitNextEvent(everyEvent, &waitEvent, 1, NULL);
/*@TIMERS@*/            }
            (void)dialog;
            continue;
        }
        if (strncmp(line, "MENU|", 5) == 0)
        {
            short menuId = (short)atol(line + 5);
            const char *separator = strchr(line + 5, '|');
            short menuItem = separator == NULL ? 0 : (short)atol(separator + 1);
            int stillRunning = 1;
            char menuName[32];
            sprintf(menuName, "Menu_%d_%d", (int)menuId, (int)menuItem);
            BridgeWriteEvent("MENU", menuName, HandleDesignerMenuChoice(gDesignerDialog, menuId, menuItem, &stillRunning) ? "HANDLED" : "UNHANDLED");
            if (!stillRunning)
                BridgeWriteEvent("QUIT", menuName, "HANDLED");
            continue;
        }
        if (strcmp(line, "QUIT") == 0)
        {
            quitSeen = 1;
            if (strtok(NULL, "\r\n") != NULL)
                BridgeWriteError("PROTOCOL", "QUIT must be the final request command");
            break;
        }
        BridgeWriteError("UNKNOWN_COMMAND", line);
    }
    if (!quitSeen)
        BridgeWriteError("PROTOCOL", "Request did not contain QUIT");
    return 1;
}

