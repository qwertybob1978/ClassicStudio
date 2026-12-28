/*
 * Built using ClassicStudio, the retro IDE by Maarten Roest (https://github.com/qwertybob1978/ClassicStudio).
 * Licensed under the GNU General Public License v3 (GPLv3). See LICENSE-NOTICE.md.
 */

#include <string.h>

extern "C" {
#include "designer_form.h"
}

#include "pascal_text.hpp"
#include "adventure.hpp"

namespace
{

Adventure game; // zero-filled: no key, the chest shut, as in the C sample

void set_text(AdventureForm form, const char *id, const char *value)
{
    if (value != 0) MacStudioSetControlText(form, id, PascalText(value).bytes());
}

void show(AdventureForm form, const Scene &scene)
{
    set_text(form, "SceneText", scene.scene);
    set_text(form, "InventoryText", scene.inventory);
    set_text(form, "StatusText", scene.status);
}

} // namespace

extern "C" {

void MacStudioFormDidLoad(AdventureForm) {}

void AdventureLookClick(AdventureForm form, short)
{
    show(form, game.look());
}

void AdventureTakeKeyClick(AdventureForm form, short)
{
    show(form, game.take_key());
}

void AdventureOpenChestClick(AdventureForm form, short)
{
    show(form, game.open_chest());
}

void AdventureResetClick(AdventureForm form, short)
{
    show(form, game.reset());
}

void MacStudioUserControlClicked(AdventureForm, const char *, short) {}

} // extern "C"
