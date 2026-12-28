/*
 * Built using ClassicStudio, the retro IDE by Maarten Roest (https://github.com/qwertybob1978/ClassicStudio).
 * Licensed under the GNU General Public License v3 (GPLv3). See LICENSE-NOTICE.md.
 */

#ifndef MACSTUDIO_DESIGNER_FORM_H
#define MACSTUDIO_DESIGNER_FORM_H

#include <Dialogs.h>
#include <Quickdraw.h>

typedef DialogPtr TerminalForm;

/** Runs the generated form event loop and returns its result. */
int MacStudioRunForm(void);
/** Sends a bounded printable debug record to the running MacStudio Agent. */
OSErr MacStudioDebugLog(unsigned char severity, const char *message);
/** Called after the form and all designer widgets are initialized. */
void MacStudioFormDidLoad(TerminalForm form);

/** Reads Pascal text from a text-bearing control by stable ID. */
short MacStudioGetControlText(DialogPtr dialog, const char *controlId, unsigned char *text);
/** Updates Pascal text on a text-bearing control by stable ID. */
short MacStudioSetControlText(DialogPtr dialog, const char *controlId, const unsigned char *text);
/** Gets a checkbox/radio state, popup/list selection, or scrollbar value. */
short MacStudioGetControlValue(DialogPtr dialog, const char *controlId, short *value);
/** Sets a checkbox/radio state, popup/list selection, or scrollbar value. */
short MacStudioSetControlValue(DialogPtr dialog, const char *controlId, short value);
/** Gets control bounds relative to the form's content area. */
short MacStudioGetControlBounds(DialogPtr dialog, const char *controlId, Rect *bounds);
/** Sets control bounds relative to the form's content area. */
short MacStudioSetControlBounds(DialogPtr dialog, const char *controlId, const Rect *bounds);

#define MACSTUDIO_ID_CONTROLINSTRUCTIONS "Instructions"
/** Stable-ID accessor set for the Static Text instance 'Instructions'. */
short MacStudioGetControlInstructionsBounds(DialogPtr dialog, Rect *bounds);
short MacStudioSetControlInstructionsBounds(DialogPtr dialog, const Rect *bounds);
short MacStudioGetControlInstructionsText(DialogPtr dialog, unsigned char *text);
short MacStudioSetControlInstructionsText(DialogPtr dialog, const unsigned char *text);

#define MACSTUDIO_ID_CONTROLRECEIVEDTEXT "ReceivedText"
/** Stable-ID accessor set for the Editable Text instance 'ReceivedText'. */
short MacStudioGetControlReceivedTextBounds(DialogPtr dialog, Rect *bounds);
short MacStudioSetControlReceivedTextBounds(DialogPtr dialog, const Rect *bounds);
short MacStudioGetControlReceivedTextText(DialogPtr dialog, unsigned char *text);
short MacStudioSetControlReceivedTextText(DialogPtr dialog, const unsigned char *text);

#define MACSTUDIO_ID_CONTROLINPUTLABEL "InputLabel"
/** Stable-ID accessor set for the Static Text instance 'InputLabel'. */
short MacStudioGetControlInputLabelBounds(DialogPtr dialog, Rect *bounds);
short MacStudioSetControlInputLabelBounds(DialogPtr dialog, const Rect *bounds);
short MacStudioGetControlInputLabelText(DialogPtr dialog, unsigned char *text);
short MacStudioSetControlInputLabelText(DialogPtr dialog, const unsigned char *text);

#define MACSTUDIO_ID_CONTROLSENDTEXT "SendText"
/** Stable-ID accessor set for the Editable Text instance 'SendText'. */
short MacStudioGetControlSendTextBounds(DialogPtr dialog, Rect *bounds);
short MacStudioSetControlSendTextBounds(DialogPtr dialog, const Rect *bounds);
short MacStudioGetControlSendTextText(DialogPtr dialog, unsigned char *text);
short MacStudioSetControlSendTextText(DialogPtr dialog, const unsigned char *text);

#define MACSTUDIO_ID_CONTROLSENDBUTTON "SendButton"
/** Stable-ID accessor set for the Push Button instance 'SendButton'. */
short MacStudioGetControlSendButtonBounds(DialogPtr dialog, Rect *bounds);
short MacStudioSetControlSendButtonBounds(DialogPtr dialog, const Rect *bounds);
short MacStudioGetControlSendButtonText(DialogPtr dialog, unsigned char *text);
short MacStudioSetControlSendButtonText(DialogPtr dialog, const unsigned char *text);

#define MACSTUDIO_ID_CONTROLCLEARBUTTON "ClearButton"
/** Stable-ID accessor set for the Push Button instance 'ClearButton'. */
short MacStudioGetControlClearButtonBounds(DialogPtr dialog, Rect *bounds);
short MacStudioSetControlClearButtonBounds(DialogPtr dialog, const Rect *bounds);
short MacStudioGetControlClearButtonText(DialogPtr dialog, unsigned char *text);
short MacStudioSetControlClearButtonText(DialogPtr dialog, const unsigned char *text);

#define MACSTUDIO_ID_CONTROLCONNECTIONSTATUS "ConnectionStatus"
/** Stable-ID accessor set for the Static Text instance 'ConnectionStatus'. */
short MacStudioGetControlConnectionStatusBounds(DialogPtr dialog, Rect *bounds);
short MacStudioSetControlConnectionStatusBounds(DialogPtr dialog, const Rect *bounds);
short MacStudioGetControlConnectionStatusText(DialogPtr dialog, unsigned char *text);
short MacStudioSetControlConnectionStatusText(DialogPtr dialog, const unsigned char *text);

/** Configures the selected built-in Macintosh serial port. */
short MacStudioSerialOpen(const char *componentId);
/** Opens a serial component on port 1 (Modem)/2 (Printer) at the selected baud rate. */
short MacStudioSerialOpenConfigured(const char *componentId, short portIndex, long baudRate);
/** Stops pending serial I/O for the selected component. */
short MacStudioSerialClose(const char *componentId);
/** Returns the most recent Macintosh serial driver error. */
short MacStudioGetLastSerialError(const char *componentId);
/** Reads currently buffered serial bytes without waiting for more data. */
short MacStudioSerialRead(const char *componentId, unsigned char *data, long capacity, long *readCount);
/** Writes bytes to the selected serial output port. */
short MacStudioSerialWrite(const char *componentId, const unsigned char *data, long length);

#define MACSTUDIO_COMPONENT_SERIALPORT1 "SerialPort1"

void TerminalSendClick(TerminalForm form, short item);
void TerminalClearClick(TerminalForm form, short item);
void SerialDataAvailable(TerminalForm form, short item);
void SerialError(TerminalForm form, short item);

void MacStudioUserControlClicked(TerminalForm form, const char *controlId, short item);

#endif
