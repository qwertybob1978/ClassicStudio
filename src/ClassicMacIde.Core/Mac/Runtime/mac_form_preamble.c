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
/*@TIMERS@*/static void BridgeFinish(void);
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
