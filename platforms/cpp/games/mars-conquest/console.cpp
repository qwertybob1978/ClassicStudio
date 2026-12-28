/* Mars Conquest: keys, the pointer and the menus. */
#include "console.hpp"

#include <string.h>

#include "cms_gfx.hpp"
#include "save.hpp"

#define KEY(action) (actions & (1U << cfg_mars_action_##action))

namespace mars
{

void Console::open(World &world)
{
    world_ = &world;
    note_ = 0;
    song_at_ = fx_at_ = 0;
    view_x_ = view_y_ = cursor_x_ = cursor_y_ = 0;
    menu_ = choice_ = store_ = overview_ = ctx_ = armed_ = note_left_ = ctx_type_ = 0;
    placing_ = NONE;
    list_number_ = alert_ = mute_ = radar_row_ = song_wait_ = fx_wait_ = mission_ = dust_ = 0;
    drag_ = drag_x_ = drag_y_ = buttons_ = 0;
    open_screen();
    layout_ = screen_layout(map_left_, map_top_);
}

void Console::toggle_mute()
{
    mute_ = static_cast<unsigned char>(!mute_);
    if (mute_) {
        retro_gfx_tone(0, 0, 0);
        song_wait_ = 0;
    }
}

void Console::clear_screen()
{
    hide_cursor();
    wipe();
    clear_view();
}

void Console::show_overview(bool on)
{
    overview_ = static_cast<unsigned char>(on);
    if (on) {
        wipe();
        overview_draw();
    }
}

void Console::save(Seat &seat) const
{
    seat.cursor_x = cursor_x_;
    seat.cursor_y = cursor_y_;
    seat.view_x = view_x_;
    seat.view_y = view_y_;
    seat.menu = menu_;
    seat.choice = choice_;
    seat.placing = placing_;
    seat.store = store_;
    seat.ctx = ctx_;
    seat.armed = armed_;
    seat.alert = alert_;
    seat.note_left = note_left_;
    world_->save_selection(seat.selection, seat.groups);
}

void Console::sit(const Seat &seat, unsigned char side)
{
    world_->set_players(true, side);
    cursor_x_ = seat.cursor_x;
    cursor_y_ = seat.cursor_y;
    view_x_ = seat.view_x;
    view_y_ = seat.view_y;
    menu_ = seat.menu;
    choice_ = seat.choice;
    placing_ = seat.placing;
    store_ = seat.store;
    ctx_ = seat.ctx;
    armed_ = seat.armed;
    alert_ = seat.alert;
    note_left_ = seat.note_left;
    world_->load_selection(seat.selection, seat.groups);
    world_->prune_selection(side);
}

void Console::first_seat(Seat &seat, unsigned char side)
{
    const Actor &head = world_->actor(world_->headquarters(side));
    cursor_x_ = head.x;
    cursor_y_ = head.y;
    view_x_ = view_y_ = 0;
    center(cursor_x_, cursor_y_);
    menu_ = store_ = ctx_ = armed_ = alert_ = note_left_ = 0;
    placing_ = NONE;
    choice_ = 1;
    save(seat);
    memset(seat.selection, 0, sizeof(seat.selection));
    memset(seat.groups, 0, sizeof(seat.groups));
}

void Console::start_mission(unsigned char mission)
{
    const World &w = *world_;
    mission_ = mission;
    cursor_x_ = w.actor(w.headquarters(w.me())).x;
    cursor_y_ = w.actor(w.headquarters(w.me())).y;
    center(cursor_x_, cursor_y_);
    menu_ = store_ = overview_ = ctx_ = armed_ = 0;
    drag_ = buttons_ = 0;
    placing_ = NONE;
    choice_ = 1;
    alert_ = dust_ = 0;
    start_song();
    wipe();
}

/* 0 hints, 1 the Castrum (structures), 2 units (orders), 3 a building that trains units. */
unsigned char Console::context()
{
    const World &w = *world_;
    unsigned char i, j, yard = 0, units = 0, maker = 0, type = 0;
    for (i = 0; i < MARS_CAP; ++i) {
        const Actor &a = w.actor(i);
        if (!a.hp || a.team != w.me() || !w.selected(i)) {
            continue;
        }
        if (a.type == MARS_CASTRUM) {
            yard = 1;
        } else if (mars_stats[a.type].speed) {
            units = 1;
        } else if (!maker) {
            for (j = 0; j < TECH_COUNT; ++j) {
                if (!mars_stats[j].structure && j != MARS_RAIDER && j != MARS_DRILL_RIG &&
                    tech_producer[j] == a.type) {
                    maker = 1;
                    type = a.type;
                    break;
                }
            }
        }
    }
    ctx_type_ = type;
    return static_cast<unsigned char>(units ? 2 : yard ? 1 : maker ? 3 : 0);
}

/* The build list follows the context: structures for the Castrum, a building's own units for a
 * barracks, a foundry and the like, and everything when the list was opened by hand. */
bool Console::listed(unsigned char i) const
{
    if (i == MARS_CASTRUM || i == MARS_RAIDER || i == MARS_DRILL_RIG || i >= TECH_COUNT) {
        return false;
    }
    if (ctx_ == 1) {
        return mars_stats[i].structure != 0;
    }
    if (ctx_ == 3) {
        return !mars_stats[i].structure && tech_producer[i] == ctx_type_;
    }
    return true;
}

unsigned char Console::list_item(unsigned char position) const
{
    unsigned char i;
    for (i = 0; i < TECH_COUNT; ++i) {
        if (listed(i) && position-- == 0) {
            return i;
        }
    }
    return NONE;
}

unsigned char Console::list_position(unsigned char type) const
{
    unsigned char i, n = 0;
    for (i = 0; i < type && i < TECH_COUNT; ++i) {
        if (listed(i)) {
            ++n;
        }
    }
    return n;
}

unsigned char Console::list_start(unsigned char number) const
{
    unsigned char pos = list_position(choice_);
    return static_cast<unsigned char>(pos >= number ? pos - number + 1 : 0);
}

void Console::choice_move(int delta)
{
    unsigned char count = 0, pos = list_position(choice_);
    while (list_item(count) != NONE) {
        ++count;
    }
    if (!count) {
        return;
    }
    if (delta > 0) {
        pos = static_cast<unsigned char>(pos + 1 >= count ? 0 : pos + 1);
    } else {
        pos = static_cast<unsigned char>(pos ? pos - 1 : count - 1);
    }
    choice_ = list_item(pos);
}

void Console::pick_build()
{
    World &w = *world_;
    if (!w.available(w.me(), choice_) || mars_stats[choice_].cost > w.side(w.me()).credits) {
        return;
    }
    if (mars_stats[choice_].structure) {
        placing_ = choice_;
    } else if (!w.produce(w.me(), choice_, cursor_x_, cursor_y_)) {
        return;
    }
    menu_ = 0;
}

void Console::place()
{
    if (world_->produce(world_->me(), placing_, cursor_x_, cursor_y_)) {
        placing_ = NONE;
        cue(EVENT_PLACED);
    }
}

/* One row of the unit order panel: Move and Attack wait for the next map click, Harvest and Stop
 * act at once. */
void Console::panel_order(unsigned char row, unsigned int cell)
{
    if (row == 0) {
        armed_ = static_cast<unsigned char>(armed_ == MOVE ? 0 : MOVE);
    } else if (row == 1) {
        armed_ = static_cast<unsigned char>(armed_ == ATTACK ? 0 : ATTACK);
    } else if (row == 2) {
        world_->order(WORK, cell);
        armed_ = 0;
    } else if (row == 3) {
        world_->order(IDLE, cell);
        armed_ = 0;
    }
}

void Console::select_drag(unsigned char x, unsigned char y)
{
    unsigned char left = x < drag_x_ ? x : drag_x_;
    unsigned char right = x > drag_x_ ? x : drag_x_;
    unsigned char top = y < drag_y_ ? y : drag_y_;
    unsigned char bottom = y > drag_y_ ? y : drag_y_;
    world_->select(left, top, right, bottom, false);
}

/* A click or a drag; true when a button changed, so that the keys for the same are ignored. */
bool Console::pointer_event()
{
    World &w = *world_;
    const Layout &at = layout_;
    short x = -1, y = -1;
    unsigned char buttons = pointer(x, y);
    unsigned char pressed = static_cast<unsigned char>(buttons & ~buttons_);
    unsigned char release = static_cast<unsigned char>(buttons_ & ~buttons);
    bool handled = pressed != 0 || release != 0;
    unsigned char col, row, i;
    unsigned int cell;
    buttons_ = buttons;
    if ((pressed & 1) && x >= at.radar_x && x < at.radar_x + at.radar_span && y >= at.radar_y &&
        y < at.radar_y + at.radar_span) {
        cursor_x_ = static_cast<unsigned char>((x - at.radar_x) * w.size() / at.radar_span);
        cursor_y_ = static_cast<unsigned char>((y - at.radar_y) * w.size() / at.radar_span);
        center(cursor_x_, cursor_y_);
    } else if ((pressed & 1) && x >= at.panel_x && y >= at.menu_y && y < at.menu_end) {
        if (!menu_ && !ctx_) {
            menu_ = 1;
        } else if (!menu_ && ctx_ == 2) {
            row = static_cast<unsigned char>((y - at.menu_y) / at.menu_row_h);
            panel_order(row, w.cell(cursor_x_, cursor_y_));
        } else {
            menu_ = 1;
            row = static_cast<unsigned char>((y - at.menu_y) / at.menu_row_h);
            i = list_item(static_cast<unsigned char>(list_start(list_number_) + row));
            if (i != NONE) {
                choice_ = i;
                pick_build();
            }
        }
    } else if (x >= at.map_x && y >= at.map_y && x < at.map_x + columns_ * at.cell &&
               y < at.map_y + rows_ * at.cell) {
        col = static_cast<unsigned char>((x - at.map_x) / at.cell + view_x_);
        row = static_cast<unsigned char>((y - at.map_y) / at.cell + view_y_);
        if (col >= w.size() || row >= w.size()) {
            return handled;
        }
        if (buttons || release) {
            cursor_x_ = col;
            cursor_y_ = row;
        }
        if (pressed & 1) {
            if (placing_ != NONE) {
                place();
            } else if (armed_) {
                w.order(armed_, w.cell(col, row));
                armed_ = 0;
            } else {
                drag_ = 1;
                drag_x_ = col;
                drag_y_ = row;
            }
        }
        if ((release & 1) && drag_) {
            select_drag(col, row);
        }
        if (pressed & 2) {
            cell = w.cell(col, row);
            if (w.occupant(cell) && w.actor((w.occupant(cell) & 127) - 1).team != w.me()) {
                w.order(ATTACK, cell);
            } else {
                w.order(MOVE, cell);
            }
        }
    }
    if (release & 1) {
        drag_ = 0;
    }
    return handled;
}

void Console::center(unsigned char x, unsigned char y)
{
    unsigned char size = world_->size();
    view_x_ = static_cast<unsigned char>(x > columns_ / 2 ? x - columns_ / 2 : 0);
    view_y_ = static_cast<unsigned char>(y > rows_ / 2 ? y - rows_ / 2 : 0);
    if (size > columns_ && view_x_ > size - columns_) {
        view_x_ = static_cast<unsigned char>(size - columns_);
    }
    if (size > rows_ && view_y_ > size - rows_) {
        view_y_ = static_cast<unsigned char>(size - rows_);
    }
    clear_view();
}

void Console::cursor_move(int dx, int dy)
{
    int x = cursor_x_ + dx, y = cursor_y_ + dy;
    if (x >= 0 && x < world_->size()) {
        cursor_x_ = static_cast<unsigned char>(x);
    }
    if (y >= 0 && y < world_->size()) {
        cursor_y_ = static_cast<unsigned char>(y);
    }
    if (cursor_x_ < view_x_ || cursor_x_ >= view_x_ + columns_ || cursor_y_ < view_y_ ||
        cursor_y_ >= view_y_ + rows_) {
        center(cursor_x_, cursor_y_);
    }
}

/* P saves the battle and O loads it. */
void Console::file_keys(int key)
{
    if (key == 80) {
        note_ = SaveFile::save(*world_, cursor_x_, cursor_y_) ? "GAME SAVED                     "
                                                              : "SAVE FAILED - CHECK THE DISK  ";
    } else if (SaveFile::load(*world_, cursor_x_, cursor_y_)) {
        placing_ = NONE;
        armed_ = 0;
        menu_ = 0;
        center(cursor_x_, cursor_y_);
        note_ = "GAME LOADED                    ";
    } else {
        note_ = "NO SAVED GAME FOUND           ";
    }
    note_left_ = 12;
    ctx_ = 0;
    if (key == 79) {
        wipe();
        clear_view();
    }
}

/* Selecting and ordering at the map cursor. */
void Console::map_keys(unsigned int actions, int key, unsigned int cell, bool pointer)
{
    World &w = *world_;
    unsigned char number;
    if (!pointer && KEY(select)) {
        if (placing_ != NONE) {
            place();
        } else if (armed_) {
            w.order(armed_, cell);
            armed_ = 0;
        } else {
            w.select(cursor_x_, cursor_y_, cursor_x_, cursor_y_, false);
        }
    }
    if (KEY(forces)) {
        w.select(0, 0, 0, 0, true);
    }
    if (KEY(attack) || KEY(confirm) || KEY(stop) || KEY(harvest)) {
        armed_ = 0;
    }
    if (KEY(attack)) {
        w.order(ATTACK, cell);
    }
    if (KEY(confirm) && placing_ == NONE) {
        w.order(MOVE, cell);
    }
    if (KEY(stop)) {
        w.order(IDLE, cell);
    }
    if (KEY(harvest)) {
        w.order(WORK, cell);
    }
    if (KEY(store)) {
        store_ = 1;
    }
    if (KEY(group1) || (key >= 50 && key <= 52)) {
        number = static_cast<unsigned char>(KEY(group1) ? 0 : key - 49);
        w.group(number, store_ != 0);
        store_ = 0;
    }
    if (KEY(upgrade)) {
        unsigned char before = w.side(w.me()).upgrade;
        w.research(w.me());
        if (!before && w.side(w.me()).upgrade) {
            cue(EVENT_COMPLETE);
        }
    }
}

void Console::input(unsigned int actions, int key)
{
    World &w = *world_;
    int dx, dy;
    bool pointer = !w.versus() && pointer_event();
    unsigned int cell = w.cell(cursor_x_, cursor_y_);
    if (key == 81 || key == 27) {
        w.leave();
        return;
    }
    if (key == 80 || key == 79) {
        file_keys(key);
        return;
    }
    if (key == 77) {
        toggle_mute();
    }
    if (KEY(overview)) {
        overview_ = static_cast<unsigned char>(!overview_);
        hide_cursor();
        wipe();
        clear_view();
        if (overview_) {
            overview_draw();
        }
    }
    if (KEY(cancel)) {
        menu_ = 0;
        placing_ = NONE;
        armed_ = 0;
    }
    if (KEY(build)) {
        menu_ = static_cast<unsigned char>(!menu_);
        placing_ = NONE;
    }
    if (menu_) {
        if (KEY(up)) {
            choice_move(-1);
        }
        if (KEY(down)) {
            choice_move(1);
        }
        if (!pointer && (KEY(select) || KEY(confirm))) {
            pick_build();
        }
        return;
    }
    dx = (KEY(right) != 0) - (KEY(left) != 0);
    dy = (KEY(down) != 0) - (KEY(up) != 0);
    if (dx || dy) {
        cursor_move(dx, dy);
    }
    if (overview_) {
        if (dx || dy) {
            wipe();
            overview_draw();
        }
        return;
    }
    map_keys(actions, key, cell, pointer);
}

void Console::after_tick()
{
    cue(static_cast<unsigned char>(world_->event()));
    dust_ = static_cast<unsigned char>((world_->ticks() >> 2) & 3);
    if (alert_) {
        --alert_;
    }
    if (note_left_) {
        --note_left_;
    }
}

void Console::frame(bool dirty)
{
    ctx_ = context();
    if (!listed(choice_) && list_item(0) != NONE) {
        choice_ = list_item(0);
    }
    if (!overview_) {
        if (dirty) {
            map_view();
        }
        panel(dirty);
    }
}

} // namespace mars
