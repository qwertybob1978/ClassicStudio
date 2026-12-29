/*
 * Built using ClassicStudio, the retro IDE by Maarten Roest (https://github.com/qwertybob1978/ClassicStudio).
 * Licensed under the GNU General Public License v3 (GPLv3). See LICENSE-NOTICE.md.
 */

/* Static data 241 bytes / 131072 bytes on dos-x86. */
#include "cfg_options.h"
static const char *const cfg_options_choices_0[3] = {
    "Slow",
    "Normal",
    "Fast"
};
static const RetroCfgBinding options_bindings[] = {
    { 1, 0, 0, 87 },
    { 1, 0, 1, 83 },
    { 1, 0, 2, 32 },
    { 2, 0, 0, 272 },
    { 2, 0, 1, 273 },
    { 2, 0, 2, 13 },
    { 1, 1, 0, 5 },
    { 1, 1, 1, 6 },
    { 1, 1, 2, 1 },
    { 2, 2, 0, 5 },
    { 2, 2, 1, 6 },
    { 2, 2, 2, 1 },
};
static const RetroCfgSetting options_settings[] = {
    { "Speed", cfg_options_choices_0, 0U, 2U, 1U, 0 },
    { "Points to win", 0, 1U, 9U, 5U, 1 },
    { "Two players", 0, 0U, 1U, 0U, 2 },
};
unsigned short cfg_options_values[3] = { 1, 5, 0 };
const RetroCfg cfg_options = { options_bindings, options_settings, cfg_options_values, 12, 3, 1, 2, 0, 0, 9600U };
