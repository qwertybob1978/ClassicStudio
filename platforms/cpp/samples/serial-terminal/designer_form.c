/*
 * Built using ClassicStudio, the retro IDE by Maarten Roest (https://github.com/qwertybob1978/ClassicStudio).
 * Licensed under the GNU General Public License v3 (GPLv3). See LICENSE-NOTICE.md.
 */

#include <Dialogs.h>
#include <Events.h>
#include <AppleEvents.h>
#include <Files.h>
#include <Fonts.h>
#include <Menus.h>
#include <Multiverse.h>
#include <Processes.h>
#include <Quickdraw.h>
#include <TextEdit.h>
#include <Windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "designer_form.h"

static void DispatchUserControlEvent(DialogPtr dialog, short item);
static int HandleDesignerMenuChoice(DialogPtr dialog, short menuId, short menuItem, int *formRunning);
static void DispatchNonVisualComponentEvent(DialogPtr dialog, short componentIndex, short eventIndex);
static void BridgeFinish(void);
static int HandleDesignerControl(short item);
static void ApplyRadioGroupSelection(short item);
static void CleanupDesignerWidgets(DialogPtr dialog);
static Handle DesignerDialogItem(DialogPtr dialog, short item);
static void InvalidateDesignerDialogItem(DialogPtr dialog, short item);
static DialogPtr gDesignerDialog = NULL;
static short gTelemetryFile = -1;
static short gTelemetryVolumeRefNum = 0;
static int gTelemetryFailed = 0;
static int gTestFailed = 0;
static int gTestSession = 0;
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
static void MacStudioDispatchNonVisualEventById(const char *componentId, short eventIndex);
static Boolean gMacStudioSerialOpen1 = false;
static short gMacStudioSerialInputRef1 = 0;
static short gMacStudioSerialOutputRef1 = 0;
static OSErr gMacStudioLastSerialError1 = noErr;
static unsigned char gMacStudioSerialBuffer1[512];

static void DispatchUserControlEvent(DialogPtr dialog, short item)
{
    switch (item)
    {
        case 2:
            MacStudioUserControlClicked(dialog, MACSTUDIO_ID_CONTROLRECEIVEDTEXT, item);
            break;
        case 4:
            MacStudioUserControlClicked(dialog, MACSTUDIO_ID_CONTROLSENDTEXT, item);
            break;
        case 5:
            TerminalSendClick((TerminalForm)dialog, item);
            break;
        case 6:
            TerminalClearClick((TerminalForm)dialog, item);
            break;
        default:
            break;
    }
}
static void DispatchNonVisualComponentEvent(DialogPtr dialog, short componentIndex, short eventIndex)
{
    switch (componentIndex)
    {
        case 1:
            switch (eventIndex)
            {
                case 1:
                    SerialDataAvailable((TerminalForm)dialog, eventIndex);
                    break;
                case 2:
                    SerialError((TerminalForm)dialog, eventIndex);
                    break;
                default:
                    break;
            }
            break;
        default:
            break;
    }
}


static int BridgeWriteRaw(const char *text)
{
    long count = (long)strlen(text);
    if (gTelemetryFile < 0 || gTelemetryFailed)
        return 0;
    if (FSWrite(gTelemetryFile, &count, text) != noErr ||
        count != (long)strlen(text))
    {
        gTelemetryFailed = 1;
        return 0;
    }
    return 1;
}

static void BridgeWriteField(const char *text)
{
    static const char hex[] = "0123456789ABCDEF";
    char encoded[256];
    short encodedLength = 0;
    while (*text != '\0')
    {
        unsigned char value = (unsigned char)*text++;
        short sequenceLength;
        if ((value >= 'A' && value <= 'Z') ||
            (value >= 'a' && value <= 'z') ||
            (value >= '0' && value <= '9') ||
            value == '.' || value == '_' || value == '-')
        {
            sequenceLength = 1;
        }
        else
        {
            sequenceLength = 3;
        }
        if (encodedLength + sequenceLength >= sizeof(encoded))
        {
            encoded[encodedLength] = '\0';
            if (!BridgeWriteRaw(encoded))
                return;
            encodedLength = 0;
        }
        if (sequenceLength == 1)
            encoded[encodedLength++] = (char)value;
        else
        {
            encoded[encodedLength++] = '%';
            encoded[encodedLength++] = hex[value >> 4];
            encoded[encodedLength++] = hex[value & 15];
        }
    }
    if (encodedLength > 0)
    {
        encoded[encodedLength] = '\0';
        BridgeWriteRaw(encoded);
    }
}

static void BridgeWriteNumber(int value)
{
    char digits[12];
    int cursor = 11;
    digits[cursor] = '\0';
    do
    {
        digits[--cursor] = (char)('0' + (value % 10));
        value /= 10;
    } while (value > 0 && cursor > 0);
    BridgeWriteRaw(&digits[cursor]);
}

static void BridgeWriteLine(void)
{
    BridgeWriteRaw("\r");
}

static void BridgeWriteError(const char *code, const char *message)
{
    BridgeWriteRaw("ERROR|");
    BridgeWriteField(code);
    BridgeWriteRaw("|");
    BridgeWriteField(message);
    BridgeWriteLine();
    gTestFailed = 1;
}

static void BridgeWriteEvent(const char *action, const char *id, const char *outcome)
{
    BridgeWriteRaw("EVENT|");
    BridgeWriteField(action);
    BridgeWriteRaw("|");
    BridgeWriteField(id);
    BridgeWriteRaw("|");
    BridgeWriteField(outcome);
    BridgeWriteLine();
    if (strcmp(outcome, "HANDLED") != 0)
        gTestFailed = 1;
}

static Handle DesignerDialogItem(DialogPtr dialog, short item)
{
    short itemType;
    Handle itemHandle;
    Rect itemBounds;
    GetDialogItem(dialog, item, &itemType, &itemHandle, &itemBounds);
    return itemHandle;
}

static short BridgeControlItem(const char *id)
{
    if (strcmp(id, "Instructions") == 0)
        return 1;
    if (strcmp(id, "ReceivedText") == 0)
        return 2;
    if (strcmp(id, "InputLabel") == 0)
        return 3;
    if (strcmp(id, "SendText") == 0)
        return 4;
    if (strcmp(id, "SendButton") == 0)
        return 5;
    if (strcmp(id, "ClearButton") == 0)
        return 6;
    if (strcmp(id, "ConnectionStatus") == 0)
        return 7;
    return 0;
}

static const char *BridgeControlId(short item)
{
    switch (item)
    {
        case 1:
            return "Instructions";
        case 2:
            return "ReceivedText";
        case 3:
            return "InputLabel";
        case 4:
            return "SendText";
        case 5:
            return "SendButton";
        case 6:
            return "ClearButton";
        case 7:
            return "ConnectionStatus";
        default:
            return "";
    }
}

static void InvalidateDesignerDialogItem(DialogPtr dialog, short item)
{
    short itemType;
    Handle itemHandle;
    Rect itemBounds;
    GrafPtr previousPort;
    GetDialogItem(dialog, item, &itemType, &itemHandle, &itemBounds);
    GetPort(&previousPort);
    SetPort((GrafPtr)dialog);
    InvalRect(&itemBounds);
    SetPort(previousPort);
}

short MacStudioGetControlText(DialogPtr dialog, const char *controlId, unsigned char *text)
{
    short item;
    short itemType;
    Handle itemHandle;
    Rect itemBounds;
    if (dialog == NULL || controlId == NULL || text == NULL)
        return paramErr;
    item = BridgeControlItem(controlId);
    if (item == 0)
        return paramErr;
    GetDialogItem(dialog, item, &itemType, &itemHandle, &itemBounds);
    if (itemHandle == NULL ||
        ((itemType & ctrlItem) == 0 && itemType != statText && itemType != editText))
        return paramErr;
    if ((itemType & ctrlItem) != 0)
        GetControlTitle((ControlHandle)itemHandle, text);
    else
        GetDialogItemText(itemHandle, text);
    return noErr;
}

short MacStudioSetControlText(DialogPtr dialog, const char *controlId, const unsigned char *text)
{
    short item;
    short itemType;
    Handle itemHandle;
    Rect itemBounds;
    if (dialog == NULL || controlId == NULL || text == NULL)
        return paramErr;
    item = BridgeControlItem(controlId);
    if (item == 0)
        return paramErr;
    GetDialogItem(dialog, item, &itemType, &itemHandle, &itemBounds);
    if (itemHandle == NULL ||
        ((itemType & ctrlItem) == 0 && itemType != statText && itemType != editText))
        return paramErr;
    if ((itemType & ctrlItem) != 0)
        SetControlTitle((ControlHandle)itemHandle, text);
    else
        SetDialogItemText(itemHandle, text);
    InvalidateDesignerDialogItem(dialog, item);
    return noErr;
}

short MacStudioGetControlValue(DialogPtr dialog, const char *controlId, short *value)
{
    short item;
    if (value == NULL)
        return paramErr;
    if (dialog == NULL || controlId == NULL)
        return paramErr;
    item = BridgeControlItem(controlId);
    if (item == 0)
        return paramErr;
    switch (item)
    {
        case 1:
        {
            break;
        }
        case 2:
        {
            break;
        }
        case 3:
        {
            break;
        }
        case 4:
        {
            break;
        }
        case 5:
        {
            break;
        }
        case 6:
        {
            break;
        }
        case 7:
        {
            break;
        }
        default:
            break;
    }
    return paramErr;
}

short MacStudioSetControlValue(DialogPtr dialog, const char *controlId, short value)
{
    short item;
    if (dialog == NULL || controlId == NULL)
        return paramErr;
    item = BridgeControlItem(controlId);
    if (item == 0)
        return paramErr;
    switch (item)
    {
        case 1:
        {
            break;
        }
        case 2:
        {
            break;
        }
        case 3:
        {
            break;
        }
        case 4:
        {
            break;
        }
        case 5:
        {
            break;
        }
        case 6:
        {
            break;
        }
        case 7:
        {
            break;
        }
        default:
            break;
    }
    return paramErr;
}

short MacStudioGetControlBounds(DialogPtr dialog, const char *controlId, Rect *bounds)
{
    short item;
    short itemType;
    Handle itemHandle;
    if (dialog == NULL || controlId == NULL || bounds == NULL)
        return paramErr;
    item = BridgeControlItem(controlId);
    if (item == 0)
        return paramErr;
    GetDialogItem(dialog, item, &itemType, &itemHandle, bounds);
    bounds->top -= 20;
    bounds->bottom -= 20;
    return noErr;
}

short MacStudioSetControlBounds(DialogPtr dialog, const char *controlId, const Rect *bounds)
{
    short item;
    short itemType;
    Handle itemHandle;
    Rect oldBounds;
    Rect itemBounds;
    GrafPtr previousPort;
    short result = noErr;
    if (dialog == NULL || controlId == NULL || bounds == NULL)
        return paramErr;
    if (bounds->left < 0 || bounds->top < 0 || bounds->right <= bounds->left || bounds->bottom <= bounds->top || bounds->right > 462 || bounds->bottom > 304)
        return paramErr;
    item = BridgeControlItem(controlId);
    if (item == 0)
        return paramErr;
    GetDialogItem(dialog, item, &itemType, &itemHandle, &oldBounds);
    if (itemHandle == NULL && (itemType & ctrlItem) != 0)
        return paramErr;
    itemBounds = *bounds;
    itemBounds.top += 20;
    itemBounds.bottom += 20;
    GetPort(&previousPort);
    SetPort((GrafPtr)dialog);
    if ((itemType & ctrlItem) != 0)
    {
        MoveControl((ControlHandle)itemHandle, itemBounds.left, itemBounds.top);
        SizeControl((ControlHandle)itemHandle, (short)(itemBounds.right - itemBounds.left), (short)(itemBounds.bottom - itemBounds.top));
        SetDialogItem(dialog, item, itemType, itemHandle, &itemBounds);
    }
    else
        SetDialogItem(dialog, item, itemType, itemHandle, &itemBounds);
    switch (item)
    {
        case 1:
            break;
        case 2:
            break;
        case 3:
            break;
        case 4:
            break;
        case 5:
            break;
        case 6:
            break;
        case 7:
            break;
        default:
            result = paramErr;
            break;
    }
    if (result == noErr)
    {
        InvalRect(&oldBounds);
        InvalRect(&itemBounds);
    }
    SetPort(previousPort);
    return result;
}

short MacStudioGetControlInstructionsBounds(DialogPtr dialog, Rect *bounds)
{
    return MacStudioGetControlBounds(dialog, MACSTUDIO_ID_CONTROLINSTRUCTIONS, bounds);
}

short MacStudioSetControlInstructionsBounds(DialogPtr dialog, const Rect *bounds)
{
    return MacStudioSetControlBounds(dialog, MACSTUDIO_ID_CONTROLINSTRUCTIONS, bounds);
}

short MacStudioGetControlInstructionsText(DialogPtr dialog, unsigned char *text)
{
    return MacStudioGetControlText(dialog, MACSTUDIO_ID_CONTROLINSTRUCTIONS, text);
}

short MacStudioSetControlInstructionsText(DialogPtr dialog, const unsigned char *text)
{
    return MacStudioSetControlText(dialog, MACSTUDIO_ID_CONTROLINSTRUCTIONS, text);
}

short MacStudioGetControlReceivedTextBounds(DialogPtr dialog, Rect *bounds)
{
    return MacStudioGetControlBounds(dialog, MACSTUDIO_ID_CONTROLRECEIVEDTEXT, bounds);
}

short MacStudioSetControlReceivedTextBounds(DialogPtr dialog, const Rect *bounds)
{
    return MacStudioSetControlBounds(dialog, MACSTUDIO_ID_CONTROLRECEIVEDTEXT, bounds);
}

short MacStudioGetControlReceivedTextText(DialogPtr dialog, unsigned char *text)
{
    return MacStudioGetControlText(dialog, MACSTUDIO_ID_CONTROLRECEIVEDTEXT, text);
}

short MacStudioSetControlReceivedTextText(DialogPtr dialog, const unsigned char *text)
{
    return MacStudioSetControlText(dialog, MACSTUDIO_ID_CONTROLRECEIVEDTEXT, text);
}

short MacStudioGetControlInputLabelBounds(DialogPtr dialog, Rect *bounds)
{
    return MacStudioGetControlBounds(dialog, MACSTUDIO_ID_CONTROLINPUTLABEL, bounds);
}

short MacStudioSetControlInputLabelBounds(DialogPtr dialog, const Rect *bounds)
{
    return MacStudioSetControlBounds(dialog, MACSTUDIO_ID_CONTROLINPUTLABEL, bounds);
}

short MacStudioGetControlInputLabelText(DialogPtr dialog, unsigned char *text)
{
    return MacStudioGetControlText(dialog, MACSTUDIO_ID_CONTROLINPUTLABEL, text);
}

short MacStudioSetControlInputLabelText(DialogPtr dialog, const unsigned char *text)
{
    return MacStudioSetControlText(dialog, MACSTUDIO_ID_CONTROLINPUTLABEL, text);
}

short MacStudioGetControlSendTextBounds(DialogPtr dialog, Rect *bounds)
{
    return MacStudioGetControlBounds(dialog, MACSTUDIO_ID_CONTROLSENDTEXT, bounds);
}

short MacStudioSetControlSendTextBounds(DialogPtr dialog, const Rect *bounds)
{
    return MacStudioSetControlBounds(dialog, MACSTUDIO_ID_CONTROLSENDTEXT, bounds);
}

short MacStudioGetControlSendTextText(DialogPtr dialog, unsigned char *text)
{
    return MacStudioGetControlText(dialog, MACSTUDIO_ID_CONTROLSENDTEXT, text);
}

short MacStudioSetControlSendTextText(DialogPtr dialog, const unsigned char *text)
{
    return MacStudioSetControlText(dialog, MACSTUDIO_ID_CONTROLSENDTEXT, text);
}

short MacStudioGetControlSendButtonBounds(DialogPtr dialog, Rect *bounds)
{
    return MacStudioGetControlBounds(dialog, MACSTUDIO_ID_CONTROLSENDBUTTON, bounds);
}

short MacStudioSetControlSendButtonBounds(DialogPtr dialog, const Rect *bounds)
{
    return MacStudioSetControlBounds(dialog, MACSTUDIO_ID_CONTROLSENDBUTTON, bounds);
}

short MacStudioGetControlSendButtonText(DialogPtr dialog, unsigned char *text)
{
    return MacStudioGetControlText(dialog, MACSTUDIO_ID_CONTROLSENDBUTTON, text);
}

short MacStudioSetControlSendButtonText(DialogPtr dialog, const unsigned char *text)
{
    return MacStudioSetControlText(dialog, MACSTUDIO_ID_CONTROLSENDBUTTON, text);
}

short MacStudioGetControlClearButtonBounds(DialogPtr dialog, Rect *bounds)
{
    return MacStudioGetControlBounds(dialog, MACSTUDIO_ID_CONTROLCLEARBUTTON, bounds);
}

short MacStudioSetControlClearButtonBounds(DialogPtr dialog, const Rect *bounds)
{
    return MacStudioSetControlBounds(dialog, MACSTUDIO_ID_CONTROLCLEARBUTTON, bounds);
}

short MacStudioGetControlClearButtonText(DialogPtr dialog, unsigned char *text)
{
    return MacStudioGetControlText(dialog, MACSTUDIO_ID_CONTROLCLEARBUTTON, text);
}

short MacStudioSetControlClearButtonText(DialogPtr dialog, const unsigned char *text)
{
    return MacStudioSetControlText(dialog, MACSTUDIO_ID_CONTROLCLEARBUTTON, text);
}

short MacStudioGetControlConnectionStatusBounds(DialogPtr dialog, Rect *bounds)
{
    return MacStudioGetControlBounds(dialog, MACSTUDIO_ID_CONTROLCONNECTIONSTATUS, bounds);
}

short MacStudioSetControlConnectionStatusBounds(DialogPtr dialog, const Rect *bounds)
{
    return MacStudioSetControlBounds(dialog, MACSTUDIO_ID_CONTROLCONNECTIONSTATUS, bounds);
}

short MacStudioGetControlConnectionStatusText(DialogPtr dialog, unsigned char *text)
{
    return MacStudioGetControlText(dialog, MACSTUDIO_ID_CONTROLCONNECTIONSTATUS, text);
}

short MacStudioSetControlConnectionStatusText(DialogPtr dialog, const unsigned char *text)
{
    return MacStudioSetControlText(dialog, MACSTUDIO_ID_CONTROLCONNECTIONSTATUS, text);
}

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
    BridgeWriteRaw("MACSTUDIO/2\rREADY\r");
    return !gTelemetryFailed;
}

static void BridgeWriteMetadata(void)
{
    Rect bounds;
    BridgeWriteRaw("FORM|");
    BridgeWriteField("Serial Terminal Demo");
    BridgeWriteLine();
    BridgeWriteRaw("CONTROL|");
    BridgeWriteField("Instructions");
    BridgeWriteRaw("|");
    BridgeWriteField("static-text");
    BridgeWriteRaw("|");
    BridgeWriteField("Type a line and press Send. Incoming text appears below.");
    BridgeWriteRaw("|");
    if (MacStudioGetControlBounds(gDesignerDialog, "Instructions", &bounds) != noErr)
    {
        BridgeWriteError("BOUNDS", "Could not read runtime control bounds");
        return;
    }
    BridgeWriteNumber(bounds.left);
    BridgeWriteRaw("|");
    BridgeWriteNumber(bounds.top);
    BridgeWriteRaw("|");
    BridgeWriteNumber(bounds.right - bounds.left);
    BridgeWriteRaw("|");
    BridgeWriteNumber(bounds.bottom - bounds.top);
    BridgeWriteLine();
    BridgeWriteRaw("CONTROL|");
    BridgeWriteField("ReceivedText");
    BridgeWriteRaw("|");
    BridgeWriteField("editable-text");
    BridgeWriteRaw("|");
    BridgeWriteField("");
    BridgeWriteRaw("|");
    if (MacStudioGetControlBounds(gDesignerDialog, "ReceivedText", &bounds) != noErr)
    {
        BridgeWriteError("BOUNDS", "Could not read runtime control bounds");
        return;
    }
    BridgeWriteNumber(bounds.left);
    BridgeWriteRaw("|");
    BridgeWriteNumber(bounds.top);
    BridgeWriteRaw("|");
    BridgeWriteNumber(bounds.right - bounds.left);
    BridgeWriteRaw("|");
    BridgeWriteNumber(bounds.bottom - bounds.top);
    BridgeWriteLine();
    BridgeWriteRaw("CONTROL|");
    BridgeWriteField("InputLabel");
    BridgeWriteRaw("|");
    BridgeWriteField("static-text");
    BridgeWriteRaw("|");
    BridgeWriteField("Transmit:");
    BridgeWriteRaw("|");
    if (MacStudioGetControlBounds(gDesignerDialog, "InputLabel", &bounds) != noErr)
    {
        BridgeWriteError("BOUNDS", "Could not read runtime control bounds");
        return;
    }
    BridgeWriteNumber(bounds.left);
    BridgeWriteRaw("|");
    BridgeWriteNumber(bounds.top);
    BridgeWriteRaw("|");
    BridgeWriteNumber(bounds.right - bounds.left);
    BridgeWriteRaw("|");
    BridgeWriteNumber(bounds.bottom - bounds.top);
    BridgeWriteLine();
    BridgeWriteRaw("CONTROL|");
    BridgeWriteField("SendText");
    BridgeWriteRaw("|");
    BridgeWriteField("editable-text");
    BridgeWriteRaw("|");
    BridgeWriteField("");
    BridgeWriteRaw("|");
    if (MacStudioGetControlBounds(gDesignerDialog, "SendText", &bounds) != noErr)
    {
        BridgeWriteError("BOUNDS", "Could not read runtime control bounds");
        return;
    }
    BridgeWriteNumber(bounds.left);
    BridgeWriteRaw("|");
    BridgeWriteNumber(bounds.top);
    BridgeWriteRaw("|");
    BridgeWriteNumber(bounds.right - bounds.left);
    BridgeWriteRaw("|");
    BridgeWriteNumber(bounds.bottom - bounds.top);
    BridgeWriteLine();
    BridgeWriteRaw("CONTROL|");
    BridgeWriteField("SendButton");
    BridgeWriteRaw("|");
    BridgeWriteField("button");
    BridgeWriteRaw("|");
    BridgeWriteField("Send");
    BridgeWriteRaw("|");
    if (MacStudioGetControlBounds(gDesignerDialog, "SendButton", &bounds) != noErr)
    {
        BridgeWriteError("BOUNDS", "Could not read runtime control bounds");
        return;
    }
    BridgeWriteNumber(bounds.left);
    BridgeWriteRaw("|");
    BridgeWriteNumber(bounds.top);
    BridgeWriteRaw("|");
    BridgeWriteNumber(bounds.right - bounds.left);
    BridgeWriteRaw("|");
    BridgeWriteNumber(bounds.bottom - bounds.top);
    BridgeWriteLine();
    BridgeWriteRaw("CONTROL|");
    BridgeWriteField("ClearButton");
    BridgeWriteRaw("|");
    BridgeWriteField("button");
    BridgeWriteRaw("|");
    BridgeWriteField("Clear");
    BridgeWriteRaw("|");
    if (MacStudioGetControlBounds(gDesignerDialog, "ClearButton", &bounds) != noErr)
    {
        BridgeWriteError("BOUNDS", "Could not read runtime control bounds");
        return;
    }
    BridgeWriteNumber(bounds.left);
    BridgeWriteRaw("|");
    BridgeWriteNumber(bounds.top);
    BridgeWriteRaw("|");
    BridgeWriteNumber(bounds.right - bounds.left);
    BridgeWriteRaw("|");
    BridgeWriteNumber(bounds.bottom - bounds.top);
    BridgeWriteLine();
    BridgeWriteRaw("CONTROL|");
    BridgeWriteField("ConnectionStatus");
    BridgeWriteRaw("|");
    BridgeWriteField("static-text");
    BridgeWriteRaw("|");
    BridgeWriteField("Opening serial port...");
    BridgeWriteRaw("|");
    if (MacStudioGetControlBounds(gDesignerDialog, "ConnectionStatus", &bounds) != noErr)
    {
        BridgeWriteError("BOUNDS", "Could not read runtime control bounds");
        return;
    }
    BridgeWriteNumber(bounds.left);
    BridgeWriteRaw("|");
    BridgeWriteNumber(bounds.top);
    BridgeWriteRaw("|");
    BridgeWriteNumber(bounds.right - bounds.left);
    BridgeWriteRaw("|");
    BridgeWriteNumber(bounds.bottom - bounds.top);
    BridgeWriteLine();
}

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
    if (line == NULL || strcmp(line, "MACSTUDIO/2") != 0)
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
                case 1:
                    break;
                case 2:
                    break;
                case 3:
                    break;
                case 4:
                    break;
                case 5:
                    break;
                case 6:
                    break;
                case 7:
                    break;
                default:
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
            }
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

static int HandleDesignerControl(short item)
{
    switch (item)
    {
        case 1:
            return 0;
        case 2:
            return 0;
        case 3:
            return 0;
        case 4:
            return 0;
        case 5:
            return 0;
        case 6:
            return 0;
        case 7:
            return 0;
        default:
            return 1;
    }
}

static void ApplyRadioGroupSelection(short item)
{
}

static void CleanupDesignerWidgets(DialogPtr dialog)
{
    if (gMacStudioSerialOpen1)
        MacStudioSerialClose("SerialPort1");
}

static void DrawTestCompletionMarker(DialogPtr dialog)
{
    static const unsigned char marker[7][7] =
    {
        { 1, 1, 1, 1, 1, 1, 1 },
        { 1, 0, 0, 0, 0, 0, 1 },
        { 1, 0, 1, 1, 1, 0, 1 },
        { 1, 0, 1, 0, 1, 0, 1 },
        { 1, 0, 1, 1, 1, 0, 1 },
        { 1, 0, 0, 0, 0, 0, 1 },
        { 1, 1, 1, 1, 1, 1, 1 },
    };
    Rect cell;
    short row;
    short column;
    SetPort((GrafPtr)dialog);
    for (row = 0; row < 7; row++)
    {
        for (column = 0; column < 7; column++)
        {
            SetRect(&cell, 435 + column * 3, 277 + row * 3, 435 + (column + 1) * 3, 277 + (row + 1) * 3);
            ForeColor(marker[row][column] ? blackColor : whiteColor);
            PaintRect(&cell);
        }
    }
}

static int HandleDesignerMenuChoice(DialogPtr dialog, short menuId, short menuItem, int *formRunning)
{
    (void)dialog;
    (void)menuItem;
    (void)formRunning;
    switch (menuId)
    {
        default:
            return 0;
    }
}

int MacStudioRunForm(void)
{
    int formRunning = 1;
    int bridgeStarted = 0;
    InitGraf(&qd.thePort);
    InitFonts();
    InitWindows();
    InitMenus();
    TEInit();
    InitDialogs(NULL);
    InitCursor();

    DialogPtr dialog = GetNewDialog(128, NULL, (WindowPtr)-1);
    if (dialog == NULL)
    {
        BridgeWriteError("FORM_RESOURCE", "Could not create the form dialog");
        BridgeFinish();
        return 1;
    }
    gDesignerDialog = dialog;
    ShowWindow((WindowPtr)dialog);
    bridgeStarted = BridgeStart();

                    if (gTestSession)
                    {
                        Str255 testValue;
                        Handle textItem;
                        const char *testText = "Widget Test";
                        short textLength = (short)strlen(testText);
                        textItem = DesignerDialogItem(gDesignerDialog, 2);
                        testValue[0] = (unsigned char)textLength;
                        memcpy(&testValue[1], testText, (size_t)textLength);
                        SetDialogItemText(textItem, testValue);
                        GetDialogItemText(textItem, testValue);
                        if (testValue[0] != (unsigned char)textLength || memcmp(&testValue[1], testText, (size_t)textLength) != 0)
                            BridgeWriteError("EDIT_TEXT", "Edit field value did not round-trip");
                    }
                    if (gTestSession)
                    {
                        Str255 testValue;
                        Handle textItem;
                        const char *testText = "Widget Test";
                        short textLength = (short)strlen(testText);
                        textItem = DesignerDialogItem(gDesignerDialog, 4);
                        testValue[0] = (unsigned char)textLength;
                        memcpy(&testValue[1], testText, (size_t)textLength);
                        SetDialogItemText(textItem, testValue);
                        GetDialogItemText(textItem, testValue);
                        if (testValue[0] != (unsigned char)textLength || memcmp(&testValue[1], testText, (size_t)textLength) != 0)
                            BridgeWriteError("EDIT_TEXT", "Edit field value did not round-trip");
                    }
    MacStudioFormDidLoad((TerminalForm)dialog);
    if (bridgeStarted)
        BridgeWriteMetadata();
    if (bridgeStarted && BridgeProcessRequest())
    {
        BridgeFinish();
        if (gTestSession)
        {
            DrawTestCompletionMarker(dialog);
            EventRecord event;
            while (1)
                WaitNextEvent(everyEvent, &event, 30, NULL);
        }
        CleanupDesignerWidgets(dialog);
        DisposeDialog(dialog);
        return (gTestFailed || gTelemetryFailed) ? 1 : 0;
    }

    EventRecord event;
    short item = 0;
    while (formRunning)
    {
        short clickedItemType;
        Handle clickedItemHandle;
        Rect clickedItemBounds;
        Boolean clickedControl = false;
        item = 0;
        WaitNextEvent(everyEvent, &event, 30, NULL);
        if (event.what == mouseDown)
        {
            WindowPtr clickedWindow = NULL;
            short windowPart = FindWindow(event.where, &clickedWindow);
            if (clickedWindow == (WindowPtr)dialog)
            {
            }
        }
        if (gMacStudioSerialOpen1)
        {
            LONGINT serialAvailable = 0;
            OSErr serialStatus = SerGetBuf(gMacStudioSerialInputRef1, &serialAvailable);
            if (serialStatus != noErr)
            {
                gMacStudioLastSerialError1 = serialStatus;
                DispatchNonVisualComponentEvent(dialog, 1, 2);
            }
            else if (serialAvailable > 0)
                DispatchNonVisualComponentEvent(dialog, 1, 1);
        }
        if (IsDialogEvent(&event))
            DialogSelect(&event, &dialog, &item);
        if (item > 0)
        {
            GetDialogItem(dialog, item, &clickedItemType, &clickedItemHandle, &clickedItemBounds);
            clickedControl = (clickedItemType & ctrlItem) != 0;
        }
        if (item > 0)
            ApplyRadioGroupSelection(item);
        if (event.what == mouseDown && !clickedControl)
        {
            Point where = event.where;
            SetPort((GrafPtr)dialog);
            GlobalToLocal(&where);
        }
        if (item <= 0)
            continue;
        const char *controlId = BridgeControlId(item);
        int result = HandleDesignerControl(item);
        if (result == 0)
            DispatchUserControlEvent(dialog, item);
        ApplyRadioGroupSelection(item);
        if (*controlId != '\0')
        {
            BridgeWriteEvent("CLICK", controlId, result == 0 ? "HANDLED" : "UNHANDLED");
        }
        else
        {
            BridgeWriteError("UNKNOWN_CONTROL", "Dialog returned an unknown item number");
        }
        switch (item)
        {
            case 1:
                break;
            case 2:
                break;
            case 3:
                break;
            case 4:
                break;
            case 5:
                break;
            case 6:
                break;
            case 7:
                break;
            default:
                break;
        }
    }
    CleanupDesignerWidgets(dialog);
    DisposeDialog(dialog);
    BridgeFinish();
    return (gTestFailed || gTelemetryFailed || !bridgeStarted) ? 1 : 0;
}

static void BridgeFinish(void)
{
    if (gTelemetryFile >= 0)
    {
        BridgeWriteRaw("DONE\r");
        FSClose(gTelemetryFile);
        gTelemetryFile = -1;
        FlushVol(0, gTelemetryVolumeRefNum);
    }
}

static short MacStudioNonVisualComponentIndex(const char *componentId)
{
    if (componentId == NULL)
        return 0;
    if (strcmp(componentId, "SerialPort1") == 0)
        return 1;
    return 0;
}

static void MacStudioDispatchNonVisualEventById(const char *componentId, short eventIndex)
{
    short componentIndex = MacStudioNonVisualComponentIndex(componentId);
    if (componentIndex > 0)
        DispatchNonVisualComponentEvent(gDesignerDialog, componentIndex, eventIndex);
}

static const unsigned char gMacStudioSerialModemInputDriverName1[] = { 4, 46, 65, 73, 110 };
static const unsigned char gMacStudioSerialModemOutputDriverName1[] = { 5, 46, 65, 79, 117, 116 };
static const unsigned char gMacStudioSerialPrinterInputDriverName1[] = { 4, 46, 66, 73, 110 };
static const unsigned char gMacStudioSerialPrinterOutputDriverName1[] = { 5, 46, 66, 79, 117, 116 };
static short gMacStudioSerialPortOverride1 = 0;
static long gMacStudioSerialBaudOverride1 = 0;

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
    if (strcmp(componentId, "SerialPort1") == 0)
    {
        *inputRef = gMacStudioSerialPortOverride1 == 0 ? MODEMIRNUM : gMacStudioSerialPortOverride1 == 1 ? MODEMIRNUM : PRNTRIRNUM;
        *outputRef = gMacStudioSerialPortOverride1 == 0 ? MODEMORNUM : gMacStudioSerialPortOverride1 == 1 ? MODEMORNUM : PRNTRORNUM;
        *configuration = (gMacStudioSerialBaudOverride1 == 0 ? baud9600 : MacStudioSerialBaudConfiguration(gMacStudioSerialBaudOverride1)) | data8 | noParity | stop10;
        handshake->fXOn = 0;
        handshake->fCTS = 0;
        handshake->xOn = 0x11;
        handshake->xOff = 0x13;
        handshake->errs = 0;
        handshake->evts = 0;
        handshake->fInX = 0;
        handshake->null = 0;
        return 1;
    }
    return 0;
}

static void MacStudioSetSerialOpenState(short componentIndex, Boolean isOpen)
{
    switch (componentIndex)
    {
        case 1:
            gMacStudioSerialOpen1 = isOpen;
            break;
        default:
            break;
    }
}

static Boolean MacStudioSerialIsOpen(short componentIndex)
{
    switch (componentIndex)
    {
        case 1:
            return gMacStudioSerialOpen1;
        default:
            return false;
    }
}

static void MacStudioSetSerialReferences(
    short componentIndex, short inputRef, short outputRef)
{
    switch (componentIndex)
    {
        case 1:
            gMacStudioSerialInputRef1 = inputRef;
            gMacStudioSerialOutputRef1 = outputRef;
            break;
        default:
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
        case 1:
            if (!gMacStudioSerialOpen1)
                return false;
            *inputRef = gMacStudioSerialInputRef1;
            *outputRef = gMacStudioSerialOutputRef1;
            if (*inputRef == 0 || *outputRef == 0)
                return false;
            return true;
        default:
            return false;
    }
}

static void MacStudioSetLastSerialError(short componentIndex, OSErr error)
{
    switch (componentIndex)
    {
        case 1:
            gMacStudioLastSerialError1 = error;
            break;
        default:
            break;
    }
}

short MacStudioGetLastSerialError(const char *componentId)
{
    if (componentId == NULL)
        return paramErr;
    if (strcmp(componentId, "SerialPort1") == 0)
        return gMacStudioLastSerialError1;
    return paramErr;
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
        case 1:
            error = OpenDriver(configuredInputRef == PRNTRIRNUM ? gMacStudioSerialPrinterInputDriverName1 : gMacStudioSerialModemInputDriverName1, inputRef);
            if (error != noErr)
                return error;
            error = OpenDriver(configuredOutputRef == PRNTRORNUM ? gMacStudioSerialPrinterOutputDriverName1 : gMacStudioSerialModemOutputDriverName1, outputRef);
            if (error != noErr)
            {
                CloseDriver(*inputRef);
                *inputRef = 0;
                return error;
            }
            return noErr;
        default:
            return paramErr;
    }
}

static OSErr MacStudioSetSerialBuffer(short componentIndex, short inputRef)
{
    switch (componentIndex)
    {
        case 1:
            return SerSetBuf(inputRef, (Ptr)gMacStudioSerialBuffer1, (short)sizeof(gMacStudioSerialBuffer1));
        default:
            return paramErr;
    }
}

static void MacStudioSetSerialOverrides(
    short componentIndex, short portIndex, long baudRate)
{
    switch (componentIndex)
    {
        case 1:
            gMacStudioSerialPortOverride1 = portIndex;
            gMacStudioSerialBaudOverride1 = baudRate;
            break;
        default:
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
    MacStudioDispatchNonVisualEventById(componentId, 2);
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
        MacStudioDispatchNonVisualEventById(componentId, 2);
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
    MacStudioDispatchNonVisualEventById(componentId, 2);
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
        MacStudioDispatchNonVisualEventById(componentId, 2);
    return error;
}

