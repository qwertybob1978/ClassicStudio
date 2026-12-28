/*
 * Built using ClassicStudio, the retro IDE by Maarten Roest (https://github.com/qwertybob1978/ClassicStudio).
 * Licensed under the GNU General Public License v3 (GPLv3). See LICENSE-NOTICE.md.
 */

#include <stdio.h>
#include <string.h>

extern "C" {
#include "designer_form.h"
}

#include "pascal_text.hpp"
#include "receive_buffer.hpp"

namespace
{

ReceiveBuffer received;
const unsigned char empty_text[] = {0};

void set_status(TerminalForm form, const char *value)
{
    MacStudioSetControlText(form, "ConnectionStatus", PascalText(value).bytes());
}

} // namespace

extern "C" {

void MacStudioFormDidLoad(TerminalForm form)
{
    const short result = MacStudioSerialOpen("SerialPort1");

    if (result == noErr) {
        set_status(form, "Modem ready - waiting for input.");
    } else {
        char status[64];
        sprintf(status, "Open failed (OSErr %d).", result);
        set_status(form, status);
    }
}

void TerminalSendClick(TerminalForm form, short)
{
    unsigned char input[256];
    unsigned char output[256];

    if (MacStudioGetControlText(form, "SendText", input) != noErr || input[0] == 0) return;
    if (MacStudioSerialWrite("SerialPort1", output, line_to_send(input, output)) == noErr) {
        MacStudioSetControlText(form, "SendText", empty_text);
        set_status(form, "Line sent.");
    } else {
        set_status(form, "Send failed - check serial connection.");
    }
}

void TerminalClearClick(TerminalForm form, short)
{
    received.clear();
    MacStudioSetControlText(form, "ReceivedText", empty_text);
    set_status(form, "Receive display cleared.");
}

void SerialDataAvailable(TerminalForm form, short)
{
    unsigned char data[128];
    long count = 0;

    if (MacStudioSerialRead("SerialPort1", data, sizeof(data), &count) != noErr || count <= 0) return;
    for (long i = 0; i < count; i++) received.receive(data[i]);
    MacStudioSetControlText(form, "ReceivedText", received.bytes());
    set_status(form, "Receiving serial data.");
}

void SerialError(TerminalForm form, short)
{
    set_status(form, "Serial I/O error - check endpoint and cable.");
}

void MacStudioUserControlClicked(TerminalForm, const char *, short) {}

} // extern "C"
