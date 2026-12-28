/*
 * Built using ClassicStudio, the retro IDE by Maarten Roest (https://github.com/qwertybob1978/ClassicStudio).
 * Licensed under the GNU General Public License v3 (GPLv3). See LICENSE-NOTICE.md.
 */

#include <Files.h>
#include <string.h>

extern "C" {
#include "designer_form.h"
}

#include "pascal_text.hpp"
#include "note_file.hpp"

namespace
{

NoteFile note;

void set_status(NotepadForm form, const char *message)
{
    MacStudioSetControlText(form, "StatusText", PascalText(message).bytes());
}

} // namespace

extern "C" {

void MacStudioFormDidLoad(NotepadForm) {}

void NotepadSaveClick(NotepadForm form, short)
{
    unsigned char text[256];

    OSErr error = MacStudioGetControlText(form, "NoteText", text);
    if (error == noErr) error = note.save(text);
    set_status(form, error == noErr ? "Saved Note.txt beside the application."
                                    : "Save failed; check the disk and note length.");
}

void NotepadLoadClick(NotepadForm form, short)
{
    unsigned char text[256];
    Boolean truncated;

    OSErr error = note.load(text, truncated);
    if (error == noErr) error = MacStudioSetControlText(form, "NoteText", text);
    if (error == fnfErr) set_status(form, "No Note.txt has been saved yet.");
    else if (error != noErr) set_status(form, "Load failed; check the disk.");
    else if (truncated) set_status(form, "Loaded the first 255 bytes of Note.txt.");
    else set_status(form, "Loaded Note.txt.");
}

void NotepadClearClick(NotepadForm form, short)
{
    static const unsigned char empty_text[] = {0};

    MacStudioSetControlText(form, "NoteText", empty_text);
    set_status(form, "Text cleared; the saved note is unchanged.");
}

void MacStudioUserControlClicked(NotepadForm, const char *, short) {}

} // extern "C"
