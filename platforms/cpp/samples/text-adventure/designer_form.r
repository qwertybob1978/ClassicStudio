/*
 * Built using ClassicStudio, the retro IDE by Maarten Roest (https://github.com/qwertybob1978/ClassicStudio).
 * Licensed under the GNU General Public License v3 (GPLv3). See LICENSE-NOTICE.md.
 */

#include "Dialogs.r"

resource 'DLOG' (128) {
    { 32, 24, 316, 488 },
    noGrowDocProc,
    visible,
    goAway,
    0,
    128,
    "Treasure Cave",
    noAutoCenter
};

resource 'DITL' (128) {
    {
        { 36, 12, 56, 450 }, StaticText { enabled, "A brass key lies beside a locked treasure chest." };
        { 72, 12, 92, 450 }, StaticText { enabled, "Inventory: empty" };
        { 106, 12, 126, 450 }, StaticText { enabled, "Take the key, then open the chest." };
        { 162, 12, 186, 92 }, Button { enabled, "Look" };
        { 164, 104, 188, 196 }, Button { enabled, "Take Key" };
        { 162, 208, 186, 308 }, Button { enabled, "Open Chest" };
        { 162, 320, 186, 420 }, Button { enabled, "Start Over" }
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
