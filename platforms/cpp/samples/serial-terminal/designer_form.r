/*
 * Built using ClassicStudio, the retro IDE by Maarten Roest (https://github.com/qwertybob1978/ClassicStudio).
 * Licensed under the GNU General Public License v3 (GPLv3). See LICENSE-NOTICE.md.
 */

#include "Dialogs.r"

resource 'DLOG' (128) {
    { 32, 24, 358, 488 },
    dBoxProc,
    visible,
    noGoAway,
    0,
    128,
    "Serial Terminal Demo",
    centerMainScreen
};

resource 'DITL' (128) {
    {
        { 32, 12, 48, 450 }, StaticText { enabled, "Type a line and press Send. Incoming text appears below." };
        { 60, 16, 200, 454 }, EditText { enabled, "" };
        { 208, 12, 224, 70 }, StaticText { enabled, "Transmit:" };
        { 204, 76, 224, 296 }, EditText { enabled, "" };
        { 204, 312, 228, 380 }, Button { enabled, "Send" };
        { 202, 386, 226, 450 }, Button { enabled, "Clear" };
        { 244, 16, 264, 454 }, StaticText { enabled, "Opening serial port..." }
    }
};

#include "Processes.r"

resource 'SIZE' (-1) {
    reserved,
    acceptSuspendResumeEvents,
    reserved,
    canBackground,
    doesActivateOnFGSwitch,
    backgroundAndForeground,
    dontGetFrontClicks,
    ignoreChildDiedEvents,
    is32BitCompatible,
    notHighLevelEventAware,
    onlyLocalHLEvents,
    notStationeryAware,
    dontUseTextEditServices,
    reserved,
    reserved,
    reserved,
    256 * 1024,
    256 * 1024
};
