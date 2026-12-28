/*
 * Built using ClassicStudio, the retro IDE by Maarten Roest (https://github.com/qwertybob1978/ClassicStudio).
 * Licensed under the GNU General Public License v3 (GPLv3). See LICENSE-NOTICE.md.
 */

#include <Files.h>
#include <Processes.h>
#include <string.h>

#include "note_file.hpp"

OSErr NoteFile::find()
{
    ProcessSerialNumber current;
    ProcessInfoRec info;
    FSSpec application;
    unsigned char process_name[64];
    const unsigned char file_name[] = {8, 'N', 'o', 't', 'e', '.', 't', 'x', 't'};

    memset(&current, 0, sizeof(current));
    memset(&info, 0, sizeof(info));
    memset(&application, 0, sizeof(application));
    memset(process_name, 0, sizeof(process_name));
    info.processInfoLength = sizeof(info);
    info.processName = static_cast<StringPtr>(process_name);
    info.processAppSpec = &application;

    OSErr error = GetCurrentProcess(&current);
    if (error != noErr) return error;
    error = GetProcessInformation(&current, &info);
    if (error != noErr) return error;
    return FSMakeFSSpec(application.vRefNum, application.parID, file_name, &file_);
}

OSErr NoteFile::save(const unsigned char *text)
{
    short ref = 0;
    const long length = text[0];

    OSErr error = find();
    if (error == fnfErr) error = FSpCreate(&file_, 'MIDE', 'TEXT', smSystemScript);
    if (error != noErr && error != dupFNErr) return error;
    error = FSpOpenDF(&file_, fsWrPerm, &ref);
    if (error != noErr) return error;

    error = SetEOF(ref, 0);
    if (error == noErr && length > 0) {
        long written = length;
        error = FSWrite(ref, &written, text + 1);
        if (error == noErr && written != length) error = dskFulErr;
    }
    const OSErr close_error = FSClose(ref);
    return error == noErr ? close_error : error;
}

OSErr NoteFile::load(unsigned char *text, Boolean &truncated)
{
    short ref = 0;
    long size = 0;

    truncated = false;
    OSErr error = find();
    if (error != noErr) return error;
    error = FSpOpenDF(&file_, fsRdPerm, &ref);
    if (error != noErr) return error;
    error = GetEOF(ref, &size);
    if (error == noErr) {
        long length = size > 255 ? 255 : size;
        truncated = size > 255;
        if (length > 0) {
            long actual = length;
            error = FSRead(ref, &actual, text + 1);
            if (error == noErr && actual != length) error = eofErr;
            length = actual;
        }
        text[0] = static_cast<unsigned char>(length);
    }
    const OSErr close_error = FSClose(ref);
    return error == noErr ? close_error : error;
}
