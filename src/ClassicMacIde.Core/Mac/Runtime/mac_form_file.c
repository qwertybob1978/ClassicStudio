static short MacStudioFileComponentConfiguration(
    const char *componentId, ConstStringPtr *openPrompt,
    ConstStringPtr *savePrompt, ConstStringPtr *defaultName,
    OSType *fileType)
{
/*@FILE_CASES@*/    return 0;
}

short MacStudioFileLoad(
    const char *componentId, unsigned char *data,
    long capacity, long *length)
{
    ConstStringPtr openPrompt;
    ConstStringPtr savePrompt;
    ConstStringPtr defaultName;
    OSType fileType;
    SFTypeList fileTypes;
    StandardFileReply reply;
    INTEGER fileRef = 0;
    LONGINT fileLength = 0;
    LONGINT count;
    OSErr error;
    if (componentId == NULL || data == NULL || length == NULL || capacity < 0)
        return paramErr;
    *length = 0;
    if (!MacStudioFileComponentConfiguration(
            componentId, &openPrompt, &savePrompt, &defaultName, &fileType))
        return paramErr;
    fileTypes[0] = fileType;
    StandardGetFile(NULL, 1, fileTypes, &reply);
    if (!reply.sfGood)
        return -128;
    error = HOpenDF(reply.sfFile.vRefNum, reply.sfFile.parID,
        reply.sfFile.name, fsRdPerm, &fileRef);
    if (error == noErr)
        error = GetEOF(fileRef, &fileLength);
    if (error == noErr && fileLength > capacity)
        error = memFullErr;
    if (error == noErr && fileLength > 0)
    {
        count = fileLength;
        error = FSRead(fileRef, &count, data);
        if (error == noErr && count != fileLength)
            error = ioErr;
    }
    if (fileRef != 0)
    {
        OSErr closeError = FSClose(fileRef);
        if (error == noErr)
            error = closeError;
    }
    if (error != noErr)
    {
        MacStudioSetLastSerialError(componentIndex, error);
        MacStudioDispatchNonVisualEventById(componentId, /*@ERROR_EVENT@*/);
        return error;
    }
    *length = fileLength;
    return noErr;
}

short MacStudioFileSave(
    const char *componentId, const unsigned char *data, long length)
{
    ConstStringPtr openPrompt;
    ConstStringPtr savePrompt;
    ConstStringPtr defaultName;
    OSType fileType;
    StandardFileReply reply;
    INTEGER fileRef = 0;
    LONGINT count;
    OSErr error;
    if (componentId == NULL || (data == NULL && length > 0) || length < 0)
        return paramErr;
    if (!MacStudioFileComponentConfiguration(
            componentId, &openPrompt, &savePrompt, &defaultName, &fileType))
        return paramErr;
    StandardPutFile(savePrompt, defaultName, &reply);
    if (!reply.sfGood)
        return -128;
    if (reply.sfReplacing)
    {
        error = HDelete(reply.sfFile.vRefNum, reply.sfFile.parID,
            reply.sfFile.name);
        if (error != noErr)
            goto file_save_error;
    }
    error = HCreate(reply.sfFile.vRefNum, reply.sfFile.parID,
        reply.sfFile.name, 'MSID', fileType);
    if (error == noErr)
        error = HOpenDF(reply.sfFile.vRefNum, reply.sfFile.parID,
            reply.sfFile.name, fsWrPerm, &fileRef);
    if (error == noErr && length > 0)
    {
        count = length;
        error = FSWrite(fileRef, &count, data);
        if (error == noErr && count != length)
            error = ioErr;
    }
    if (fileRef != 0)
    {
        OSErr closeError = FSClose(fileRef);
        if (error == noErr)
            error = closeError;
    }
    if (error == noErr)
        return noErr;
file_save_error:
    MacStudioDispatchNonVisualEventById(componentId, /*@ERROR_EVENT@*/);
    return error;
}

