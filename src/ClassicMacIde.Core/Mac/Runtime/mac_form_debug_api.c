static const unsigned char gMacStudioAgentName[] = {
    14, 'M', 'a', 'c', 'S', 't', 'u', 'd', 'i', 'o', 'A', 'g', 'e', 'n', 't'
};

static OSErr MacStudioFindAgent(ProcessSerialNumber *agentProcess)
{
    ProcessSerialNumber currentProcess;
    unsigned char processName[64];
    ProcessInfoRec processInfo;
    OSErr error;

    if (agentProcess == NULL)
        return paramErr;

    memset(&currentProcess, 0, sizeof(currentProcess));
    for (;;)
    {
        error = GetNextProcess(&currentProcess);
        if (error != noErr)
            return error;

        memset(processName, 0, sizeof(processName));
        memset(&processInfo, 0, sizeof(processInfo));
        processInfo.processInfoLength = sizeof(processInfo);
        processInfo.processName = (StringPtr)processName;
        error = GetProcessInformation(&currentProcess, &processInfo);
        if (error != noErr)
            return error;
        if (processName[0] == 14 &&
            memcmp(processName, gMacStudioAgentName, sizeof(gMacStudioAgentName)) == 0)
        {
            *agentProcess = currentProcess;
            return noErr;
        }
    }
}

OSErr MacStudioDebugLog(unsigned char severity, const char *message)
{
    unsigned char request[515];
    unsigned short length = 0;
    ProcessSerialNumber agentProcess;
    AEAddressDesc target;
    AppleEvent event;
    AppleEvent reply;
    OSErr error;
    OSErr disposeError;
    Boolean targetCreated = false;
    Boolean eventCreated = false;
    Boolean replyCreated = false;

    if (message == NULL)
        return paramErr;
    while (length <= 512 && message[length] != '\0')
        ++length;
    if (length > 512)
        return paramErr;
    for (unsigned short index = 0; index < length; ++index)
    {
        unsigned char value = (unsigned char)message[index];
        if (value != '\t' && (value < 0x20 || value > 0x7E))
            return paramErr;
    }

    error = MacStudioFindAgent(&agentProcess);
    if (error != noErr)
        return error;

    memset(&target, 0, sizeof(target));
    memset(&event, 0, sizeof(event));
    memset(&reply, 0, sizeof(reply));
    error = AECreateDesc(
        typeProcessSerialNumber,
        &agentProcess,
        sizeof(agentProcess),
        &target);
    if (error != noErr)
        goto cleanup;
    targetCreated = true;
    error = AECreateAppleEvent(
        'MSAG',
        'DBUG',
        &target,
        kAutoGenerateReturnID,
        kAnyTransactionID,
        &event);
    if (error != noErr)
        goto cleanup;
    eventCreated = true;

    request[0] = severity;
    request[1] = (unsigned char)(length >> 8);
    request[2] = (unsigned char)length;
    if (length != 0)
        memcpy(request + 3, message, length);
    error = AEPutParamPtr(
        &event,
        keyDirectObject,
        typeChar,
        request,
        3 + length);
    if (error != noErr)
        goto cleanup;
    error = AESend(
        &event,
        &reply,
        kAEWaitReply,
        kAENormalPriority,
        kAEDefaultTimeout,
        (IdleUPP)0,
        (EventFilterUPP)0);
    if (error == noErr)
        replyCreated = true;

cleanup:
    if (replyCreated)
    {
        disposeError = AEDisposeDesc((AEDesc *)&reply);
        if (error == noErr)
            error = disposeError;
    }
    if (eventCreated)
    {
        disposeError = AEDisposeDesc((AEDesc *)&event);
        if (error == noErr)
            error = disposeError;
    }
    if (targetCreated)
    {
        disposeError = AEDisposeDesc((AEDesc *)&target);
        if (error == noErr)
            error = disposeError;
    }
    return error;
}
