/* Mars Conquest: the command desk. The map window, the cursor, the menus, the pointer and the
 * sound; it turns keys and clicks into commands for the World and draws the battle. console.cpp
 * holds the input, sound.cpp the sound, and the drawing is colour.cpp (the 256 x 192 canvas) or
 * mono.cpp (the native 1-bit screens of the Hercules, the compact Macintosh and the Atari ST's
 * monochrome monitor). */
#ifndef CMS_CPP_MARS_CONSOLE_HPP
#define CMS_CPP_MARS_CONSOLE_HPP

#include "world.hpp"
extern "C" {
#include "cfg_mars.h"
}

namespace mars
{

/** Where the screen puts the things that the pointer can click, in pixels. */
struct Layout {
    short cell, map_x, map_y, panel_x, menu_y, menu_end, menu_row_h, radar_x, radar_y, radar_span;
    unsigned char frame_divisor;
};

enum { ORDER_ROWS = 4 };

/** It has no constructor, so it can live in static storage: open() first. */
class Console
{
  public:
    /** What a player sees and has in hand, for the two-machine edition. */
    struct Seat {
        unsigned char cursor_x, cursor_y, view_x, view_y;
        unsigned char menu, choice, placing, store, ctx, armed, alert, note_left;
        unsigned char selection[GROUP_BYTES], groups[4][GROUP_BYTES];
    };

    /** A player's start: the cursor on the side's headquarters, nothing selected. */
    void first_seat(Seat &seat, unsigned char side);
    void save(Seat &seat) const;
    /** The player takes over the desk: world.me() becomes the side. */
    void sit(const Seat &seat, unsigned char side);
    bool overview() const
    {
        return overview_ != 0;
    }
    void set_overview(bool on)
    {
        overview_ = static_cast<unsigned char>(on);
    }
    /** Sets the survey map and draws it when it is on. */
    void show_overview(bool on);
    void clear_screen();
    void toggle_mute();

    /** A line of text on a blank screen (8 x 8 cells), for the connect screen of the link. */
    static void plain_text(int column, int row, const char *text);
    static void plain_clear();

    /** Opens the screen's own parts, after retro_gfx_open(). */
    void open(World &world);
    /** A new mission: cursor on the headquarters, menus closed, music from the start. */
    void start_mission(unsigned char mission);
    /** The keys of one frame: actions of mars.cmcfg and the character typed. */
    void input(unsigned int actions, int key);
    /** After a step of the simulation: its sound and the messages that fade. */
    void after_tick();
    /** The end of a frame: the menu follows the selection, then the changed parts are drawn. */
    void frame(bool dirty);
    void briefing(const char *const *lines);
    /** A jingle, for the ending. */
    void victory_or_defeat(bool defeat);
    void sound_frame();
    void hide_cursor();
    unsigned char frame_divisor() const
    {
        return layout_.frame_divisor;
    }

  private:
    /* console.cpp */
    unsigned char context();
    bool listed(unsigned char type) const;
    unsigned char list_item(unsigned char position) const;
    unsigned char list_position(unsigned char type) const;
    unsigned char list_start(unsigned char number) const;
    void choice_move(int delta);
    void pick_build();
    void place();
    void panel_order(unsigned char row, unsigned int cell);
    void select_drag(unsigned char x, unsigned char y);
    bool pointer_event();
    void center(unsigned char x, unsigned char y);
    void cursor_move(int dx, int dy);
    void file_keys(int key);
    void map_keys(unsigned int actions, int key, unsigned int cell, bool pointer);

    /* sound.cpp */
    const unsigned char *mission_song() const;
    void cue(unsigned char event);
    void start_song();

    /* colour.cpp or mono.cpp */
    void open_screen();
    static Layout screen_layout(unsigned char map_left, unsigned char map_top);
    static unsigned char pointer(short &x, short &y);
    void wipe();
    void clear_view();
    void map_view();
    void panel(bool update);
    void overview_draw();
    unsigned char art_for(unsigned int cell) const;
#ifdef MARS_NATIVE_MONO
    unsigned char kind_at(unsigned char x, unsigned char y) const;
    void mini_cell(short x, short y, unsigned char u, unsigned char row);
    void mini_border(short x, short y, unsigned char left, unsigned char top, unsigned char w,
                     unsigned char h);
    void radar(short x, short y);
    void menu_draw(short x, short y, unsigned char number);
    void status(short x, short y, unsigned char width);
#else
    void radar(short x, short y, unsigned char span);
    void menu_draw(unsigned char col, unsigned char row, unsigned char number);
    void status(unsigned char row, unsigned char color);
#endif

    World *world_;
    Layout layout_;
    const char *note_;
    const unsigned char *song_at_, *fx_at_;
    unsigned char view_x_, view_y_, cursor_x_, cursor_y_, columns_, rows_, map_left_, map_top_;
    unsigned char menu_, choice_, placing_, store_, overview_, ctx_, armed_, note_left_, ctx_type_,
        list_number_;
    unsigned char alert_, mute_, radar_row_, song_wait_, fx_wait_, mission_, dust_;
    unsigned char drag_, drag_x_, drag_y_, buttons_;
#ifdef MARS_NATIVE_MONO
    unsigned short shown_[MARS_VIEW_COLS * MARS_VIEW_ROWS];
    /* What the minimap shows, so that only changed cells are redrawn (no blinking). */
    unsigned char mini_[MARS_SIZE * MARS_SIZE], mini_rect_[4];
#else
    unsigned char shown_[24 * 21];
#endif
};

} // namespace mars

#endif
