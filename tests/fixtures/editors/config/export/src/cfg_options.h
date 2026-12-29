/*
 * Built using ClassicStudio, the retro IDE by Maarten Roest (https://github.com/qwertybob1978/ClassicStudio).
 * Licensed under the GNU General Public License v3 (GPLv3). See LICENSE-NOTICE.md.
 */

#ifndef CMS_cfg_options_H
#define CMS_cfg_options_H
#include "retro_input.h"
enum {
    cfg_options_action_up = 0,
    cfg_options_action_down = 1,
    cfg_options_action_fire = 2
};
#define cfg_options_setting_speed 0
#define cfg_options_setting_points 1
#define cfg_options_setting_two_players 2
extern const RetroCfg cfg_options;
extern unsigned short cfg_options_values[3];
#endif
