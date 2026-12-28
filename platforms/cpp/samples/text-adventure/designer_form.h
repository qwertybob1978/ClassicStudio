/*
 * Built using ClassicStudio, the retro IDE by Maarten Roest (https://github.com/qwertybob1978/ClassicStudio).
 * Licensed under the GNU General Public License v3 (GPLv3). See LICENSE-NOTICE.md.
 */

#ifndef MACSTUDIO_DESIGNER_FORM_H
#define MACSTUDIO_DESIGNER_FORM_H

#include <Dialogs.h>
#include <Quickdraw.h>

typedef DialogPtr AdventureForm;

/** Runs the generated form event loop and returns its result. */
int MacStudioRunForm(void);
/** Sends a bounded printable debug record to the running MacStudio Agent. */
OSErr MacStudioDebugLog(unsigned char severity, const char *message);
/** Called after the form and all designer widgets are initialized. */
void MacStudioFormDidLoad(AdventureForm form);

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

#define MACSTUDIO_ID_CONTROLSCENETEXT "SceneText"
/** Stable-ID accessor set for the Static Text instance 'SceneText'. */
short MacStudioGetControlSceneTextBounds(DialogPtr dialog, Rect *bounds);
short MacStudioSetControlSceneTextBounds(DialogPtr dialog, const Rect *bounds);
short MacStudioGetControlSceneTextText(DialogPtr dialog, unsigned char *text);
short MacStudioSetControlSceneTextText(DialogPtr dialog, const unsigned char *text);

#define MACSTUDIO_ID_CONTROLINVENTORYTEXT "InventoryText"
/** Stable-ID accessor set for the Static Text instance 'InventoryText'. */
short MacStudioGetControlInventoryTextBounds(DialogPtr dialog, Rect *bounds);
short MacStudioSetControlInventoryTextBounds(DialogPtr dialog, const Rect *bounds);
short MacStudioGetControlInventoryTextText(DialogPtr dialog, unsigned char *text);
short MacStudioSetControlInventoryTextText(DialogPtr dialog, const unsigned char *text);

#define MACSTUDIO_ID_CONTROLSTATUSTEXT "StatusText"
/** Stable-ID accessor set for the Static Text instance 'StatusText'. */
short MacStudioGetControlStatusTextBounds(DialogPtr dialog, Rect *bounds);
short MacStudioSetControlStatusTextBounds(DialogPtr dialog, const Rect *bounds);
short MacStudioGetControlStatusTextText(DialogPtr dialog, unsigned char *text);
short MacStudioSetControlStatusTextText(DialogPtr dialog, const unsigned char *text);

#define MACSTUDIO_ID_CONTROLLOOKBUTTON "LookButton"
/** Stable-ID accessor set for the Push Button instance 'LookButton'. */
short MacStudioGetControlLookButtonBounds(DialogPtr dialog, Rect *bounds);
short MacStudioSetControlLookButtonBounds(DialogPtr dialog, const Rect *bounds);
short MacStudioGetControlLookButtonText(DialogPtr dialog, unsigned char *text);
short MacStudioSetControlLookButtonText(DialogPtr dialog, const unsigned char *text);

#define MACSTUDIO_ID_CONTROLTAKEKEYBUTTON "TakeKeyButton"
/** Stable-ID accessor set for the Push Button instance 'TakeKeyButton'. */
short MacStudioGetControlTakeKeyButtonBounds(DialogPtr dialog, Rect *bounds);
short MacStudioSetControlTakeKeyButtonBounds(DialogPtr dialog, const Rect *bounds);
short MacStudioGetControlTakeKeyButtonText(DialogPtr dialog, unsigned char *text);
short MacStudioSetControlTakeKeyButtonText(DialogPtr dialog, const unsigned char *text);

#define MACSTUDIO_ID_CONTROLOPENCHESTBUTTON "OpenChestButton"
/** Stable-ID accessor set for the Push Button instance 'OpenChestButton'. */
short MacStudioGetControlOpenChestButtonBounds(DialogPtr dialog, Rect *bounds);
short MacStudioSetControlOpenChestButtonBounds(DialogPtr dialog, const Rect *bounds);
short MacStudioGetControlOpenChestButtonText(DialogPtr dialog, unsigned char *text);
short MacStudioSetControlOpenChestButtonText(DialogPtr dialog, const unsigned char *text);

#define MACSTUDIO_ID_CONTROLRESETBUTTON "ResetButton"
/** Stable-ID accessor set for the Push Button instance 'ResetButton'. */
short MacStudioGetControlResetButtonBounds(DialogPtr dialog, Rect *bounds);
short MacStudioSetControlResetButtonBounds(DialogPtr dialog, const Rect *bounds);
short MacStudioGetControlResetButtonText(DialogPtr dialog, unsigned char *text);
short MacStudioSetControlResetButtonText(DialogPtr dialog, const unsigned char *text);

void AdventureLookClick(AdventureForm form, short item);
void AdventureTakeKeyClick(AdventureForm form, short item);
void AdventureOpenChestClick(AdventureForm form, short item);
void AdventureResetClick(AdventureForm form, short item);

void MacStudioUserControlClicked(AdventureForm form, const char *controlId, short item);

#endif
