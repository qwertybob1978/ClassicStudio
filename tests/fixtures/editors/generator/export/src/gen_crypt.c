/*
 * Built using ClassicStudio, the retro IDE by Maarten Roest (https://github.com/qwertybob1978/ClassicStudio).
 * Licensed under the GNU General Public License v3 (GPLv3). See LICENSE-NOTICE.md.
 */

/* Static data 76 bytes / 131072 bytes on dos-x86. */
#include "gen_crypt.h"
static const RetroGenStep crypt_steps[] = {
    { 1, 8, 3, 8, 60, 0, 0 },
    { 2, 0, 1, 0, 0, 0, 0 },
    { 7, 3, 1, 0, 1, 0, 0 },
    { 8, 0, 6, 0, 4, 0, 0 },
    { 8, 1, 3, 0, 4, 0, 0 },
};
static const RetroGenCheck crypt_checks[] = {
    { 1, 0, 0 },
    { 2, 255, 3 },
    { 4, 10, 0 },
};
const RetroGenDoc gen_crypt = { 40, 24, 1, 0, 2, 3, 4, 5, 5, 3, crypt_steps, crypt_checks };
