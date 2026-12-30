static OSErr MacStudioPrefsSpec/*@ID@*/(FSSpec *spec, Boolean create)
{
    unsigned char name[32];
    short volume = 0;
    long directory = 0;
    long response;
    const char *fileName = "/*@FILE_NAME@*/";
    OSErr error;
    name[0] = (unsigned char)strlen(fileName);
    memcpy(name + 1, fileName, name[0]);
    if (Gestalt(gestaltFindFolderAttr, &response) == noErr && (response & 1))
    {
        error = FindFolder(-32768, kPreferencesFolderType, create ? true : false, &volume, &directory);
        if (error != noErr)
            return error;
    }
    error = FSMakeFSSpec(volume, directory, name, spec);
    if (error == fnfErr && create)
        return noErr;
    return error;
}

short MacStudioPrefsLoad/*@ID@*/(void)
{
    FSSpec spec;
    short file;
    long count;
    MacStudioPrefs/*@ID@*/Data loaded;
    OSErr error;
    MacStudioPrefsDefaults/*@ID@*/();
    error = MacStudioPrefsSpec/*@ID@*/(&spec, false);
    if (error != noErr)
        return error;
    error = FSpOpenDF(&spec, fsRdPerm, &file);
    if (error != noErr)
        return error;
    count = sizeof(loaded);
    error = FSRead(file, &count, &loaded);
    FSClose(file);
    if (error != noErr || count != (long)sizeof(loaded))
        return error != noErr ? error : eofErr;
    gMacStudioPrefs/*@ID@*/ = loaded;
    return noErr;
}

short MacStudioPrefsSave/*@ID@*/(void)
{
    FSSpec spec;
    short file;
    long count = sizeof(gMacStudioPrefs/*@ID@*/);
    OSErr error;
    error = MacStudioPrefsSpec/*@ID@*/(&spec, true);
    if (error != noErr)
        return error;
    error = FSpCreate(&spec, '????', 'pref', smSystemScript);
    if (error != noErr && error != dupFNErr)
        return error;
    error = FSpOpenDF(&spec, fsWrPerm, &file);
    if (error != noErr)
        return error;
    error = FSWrite(file, &count, &gMacStudioPrefs/*@ID@*/);
    if (error == noErr)
        error = SetEOF(file, count);
    FSClose(file);
    return error;
}

