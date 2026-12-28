#include "ford_engine.h"
#include "ford_data.h"
#include "retro_game.h"
#ifdef RETRO_GRAPHICS
#include "retro_gfx.h"
#include "ford_art.h"
#elif defined(__C64__)
#include <conio.h>
#endif

#include <ctype.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    const char *title, *terrain, *units;
    const char *sides[2];
} FordView;

#include "ford_maps.h"

static FordGame game;
static unsigned char scenario;
static unsigned char mode;
static unsigned char cursor_cell;
static unsigned char selected;
static unsigned char computer_unit;
static unsigned char quit_game;
static char line[33];

#define WORD(id) ford_ui[FORD_UI_##id].line
#define KEYS ford_keys[0]
#define INK ford_colours[0]

#ifdef FORD_LINKED
static void ford_link_open(void);
static int ford_link_poll(int key, unsigned char playing);
static const char *ford_link_role(void);
#endif

#ifdef RETRO_TEST_HOOKS
static const char *test_endings[] = { "company", "guard", "quit" };

static int test_ending(void)
{
    if (game.map && game.winner != FORD_NONE) {
        return game.winner;
    }
    return quit_game ? 2 : -1;
}

static void test_dump(void)
{
    printf("round=%u\nscenario=%u\nwinner=%u\n", game.round, scenario + 1, game.winner);
}
#endif

static void screen_text(unsigned char x, unsigned char y, const char *value)
{
#ifdef RETRO_GRAPHICS
    retro_gfx_text(x, y, INK.text, value);
#else
    retro_text(x, y, value);
#endif
}

static void message(unsigned char y, const char *value)
{
    unsigned char count = 0;
    while (count < 32 && value[count]) {
        ++count;
    }
    memmove(line, value, count);
    memset(line + count, ' ', 32 - count);
    line[32] = 0;
    screen_text(0, y, line);
}

#ifdef RETRO_GRAPHICS
#define INFO_ROW 21
#else
#define INFO_ROW 12
#endif

static void clear_screen(void)
{
#ifdef RETRO_GRAPHICS
    retro_gfx_clear(INK.background);
#else
    retro_clear();
#endif
}

#ifdef RETRO_GRAPHICS
static void define_hex_tiles(void)
{
    unsigned char group, tile, x, y, colour, row;
    unsigned char pixels[64];
    for (group = 0; group <= FORD_TERRAIN_RULES_COUNT; ++group) {
        colour = group == FORD_TERRAIN_RULES_COUNT ? INK.highlight : ford_terrain_rules[group].colour;
        for (tile = 0; tile < 6; ++tile) {
            for (y = 0; y < 8; ++y) {
                row = ford_hex_masks[tile][y];
                for (x = 0; x < 8; ++x) {
                    pixels[y * 8 + x] = row & (128 >> x) ? colour : INK.background;
                }
            }
            retro_gfx_define_tile((unsigned char)(group * 6 + tile), pixels);
        }
    }
}
#endif

static void present(void)
{
#ifdef RETRO_GRAPHICS
    retro_gfx_present();
#else
    retro_wait_frame();
#endif
}

static int poll(void)
{
    int key;
#ifdef RETRO_GRAPHICS
    key = retro_gfx_poll_key();
#else
    key = retro_poll_key();
#endif
    if (key == RETRO_QUIT) {
        return key;
    }
    return key > 0 && key < 256 ? toupper(key) : key;
}

static int matches(int key, const char *binding)
{
    return binding[0] && key == toupper((unsigned char)binding[0]);
}

static int computer_turn(void)
{
    return mode < 2 && game.side == mode;
}

static void draw_cell(unsigned char cell)
{
    const FordView *view = &ford_views[scenario];
    unsigned char row = cell / game.map->columns;
    unsigned char col = cell % game.map->columns;
    unsigned char terrain = game.map->terrain[cell];
    unsigned char unit = game.occupant[cell];
    char glyph = unit == FORD_NONE ? view->terrain[terrain] : view->units[game.units[unit].type];
#ifdef RETRO_GRAPHICS
    unsigned char x = 1 + col * 3 + (row & 1);
    unsigned char y = 3 + row * 2;
    unsigned char group = cell == cursor_cell || (unit != FORD_NONE && unit == selected) ?
        FORD_TERRAIN_RULES_COUNT : terrain;
    unsigned char tile, base = group * 6;
    unsigned char ink = unit == FORD_NONE ? ford_terrain_rules[terrain].colour :
        (game.units[unit].side == FORD_GUARD ? INK.guard : INK.company);
    char mark[2];
    for (tile = 0; tile < 3; ++tile) {
        retro_gfx_tile(x + tile, y, base + tile);
        retro_gfx_tile(x + tile, y + 1, base + tile + 3);
    }
    mark[0] = glyph;
    mark[1] = 0;
    retro_gfx_text(x + 1, y + 1, ink, mark);
#else
    char marker = unit == FORD_NONE ? ' ' : (game.units[unit].side == FORD_GUARD ? '-' : '+');
    char mark[5];
    mark[0] = cell == cursor_cell ? '[' : (cell == game.map->objective ? '(' : ' ');
    mark[1] = glyph;
    mark[2] = unit != FORD_NONE && unit == selected ? '*' : marker;
    mark[3] = cell == cursor_cell ? ']' : (cell == game.map->objective ? ')' : ' ');
    mark[4] = 0;
    screen_text((unsigned char)(col * 4 + ((row & 1) ? 2 : 0)), (unsigned char)(row + 3), mark);
#endif
}

static void draw_status(const char *status)
{
    const FordView *view = &ford_views[scenario];
    unsigned char unit = game.occupant[cursor_cell];
    sprintf(line, "%.16s %.5s %u/%u", view->title, WORD(turn), game.round, game.map->turns);
    message(0, line);
    if (unit == FORD_NONE) {
        message(1, view->sides[game.side]);
    } else {
        sprintf(line, "%.16s %c %.4s %u", view->sides[game.units[unit].side],
            view->units[game.units[unit].type], WORD(hp), game.units[unit].hp);
        message(1, line);
    }
    message(INFO_ROW, status);
}

static void draw_board(void)
{
    unsigned char cell;
    clear_screen();
    for (cell = 0; cell < game.cells; ++cell) {
        draw_cell(cell);
    }
    draw_status(WORD(hold));
    message(INFO_ROW + 1, WORD(controls));
    message(INFO_ROW + 2, WORD(orders));
}

static void draw_menu(void)
{
    unsigned char i;
    clear_screen();
    message(2, WORD(title));
    for (i = 0; i < FORD_SCENARIOS; ++i) {
        sprintf(line, "%c %u %.24s", i == scenario ? '>' : ' ', i + 1, ford_views[i].title);
        message((unsigned char)(4 + i), line);
    }
    message(9, mode == 0 ? WORD(soloGuard) : (mode == 1 ? WORD(soloCompany) : WORD(hotseat)));
#ifdef FORD_LINKED
    if (ford_link_role()) {
        message(9, ford_link_role());
    }
#endif
    message(11, WORD(choose));
    message(12, WORD(start));
}

static void move_cursor(unsigned char direction)
{
    unsigned char next = ford_neighbour(&game, cursor_cell, direction);
    if (next != FORD_NONE) {
        unsigned char previous = cursor_cell;
        cursor_cell = next;
        draw_cell(previous);
        draw_cell(cursor_cell);
        draw_status(selected == FORD_NONE ? WORD(hold) : WORD(select));
    }
}

static void order(void)
{
    unsigned char unit = game.occupant[cursor_cell];
    unsigned char from = selected == FORD_NONE ? cursor_cell : game.units[selected].cell;
    const char *status = WORD(hold);
    if (unit != FORD_NONE && game.units[unit].side == game.side) {
        selected = selected == unit ? FORD_NONE : unit;
        status = selected == FORD_NONE ? WORD(hold) : WORD(select);
    } else if (selected == FORD_NONE) {
        status = WORD(illegal);
    } else if (unit == FORD_NONE ? ford_move(&game, selected, cursor_cell) :
            ford_attack(&game, selected, unit)) {
        if (unit != FORD_NONE) {
            selected = FORD_NONE;
        }
    } else {
        status = WORD(illegal);
    }
    draw_cell(from);
    draw_cell(cursor_cell);
    draw_status(status);
}

static void new_turn(void)
{
    unsigned char i;
    selected = FORD_NONE;
    computer_unit = 0;
    for (i = 0; i < game.map->unit_count; ++i) {
        if (game.units[i].hp && game.units[i].side == game.side) {
            cursor_cell = game.units[i].cell;
            break;
        }
    }
}

static void end_turn(void)
{
    unsigned char previous = cursor_cell;
    unsigned char old_selection = selected;
    ford_end_turn(&game);
    new_turn();
    if (old_selection != FORD_NONE) {
        draw_cell(game.units[old_selection].cell);
    }
    draw_cell(previous);
    draw_cell(cursor_cell);
    draw_status(computer_turn() ? WORD(computer) : WORD(hold));
}

static void computer_step(void)
{
    unsigned char i = computer_unit;
    unsigned char target, before;
    while (i < game.map->unit_count &&
        (!game.units[i].hp || game.units[i].side != game.side)) {
        ++i;
    }
    if (i == game.map->unit_count) {
        end_turn();
        return;
    }
    before = game.units[i].cell;
    ford_computer(&game, i);
    computer_unit = i + 1;
    draw_cell(before);
    if (game.units[i].cell != before) {
        draw_cell(game.units[i].cell);
    }
    for (target = 0; target < game.map->unit_count; ++target) {
        if (!game.units[target].hp) {
            draw_cell(game.units[target].cell);
        }
    }
    draw_status(WORD(computer));
}

static void field_keys(int key)
{
    const char *bindings[FORD_DIRECTIONS];
    unsigned char i;
    bindings[0] = KEYS.west;
    bindings[1] = KEYS.east;
    bindings[2] = KEYS.nw;
    bindings[3] = KEYS.ne;
    bindings[4] = KEYS.sw;
    bindings[5] = KEYS.se;
    for (i = 0; i < FORD_DIRECTIONS; ++i) {
        if (matches(key, bindings[i])) {
            move_cursor(i);
            return;
        }
    }
    if (matches(key, KEYS.order)) {
        order();
    } else if (matches(key, KEYS.end)) {
        end_turn();
    }
}

int main(void)
{
    int key;
    unsigned char playing = 0;
    unsigned char ended = 0;
#if defined(__C64__) && !defined(RETRO_GRAPHICS)
    unsigned char old_ink, old_background, old_border;
#endif
#ifdef RETRO_GRAPHICS
    if (retro_gfx_open(WORD(title)) != 0) {
        return 1;
    }
    define_hex_tiles();
#else
    if (!retro_open(WORD(title))) {
        return 1;
    }
#ifdef __C64__
    old_ink = textcolor(INK.text);
    old_background = bgcolor(INK.background);
    old_border = bordercolor(INK.background);
#endif
#endif
#ifdef FORD_LINKED
    ford_link_open();
#endif
    draw_menu();
    for (;;) {
        present();
        key = poll();
#ifdef FORD_LINKED
        key = ford_link_poll(key, playing);
#endif
        if (key == RETRO_QUIT || matches(key, KEYS.quit)) {
            quit_game = key != RETRO_QUIT;
            break;
        }
        if (!playing) {
            if (key >= '1' && key < '1' + FORD_SCENARIOS) {
                scenario = (unsigned char)(key - '1');
                draw_menu();
            } else if (matches(key, KEYS.mode)) {
                mode = (mode + 1) % 3;
                draw_menu();
            } else if (matches(key, KEYS.order)) {
                ford_start(&game, &ford_maps[scenario]);
                new_turn();
                draw_board();
                playing = 1;
                ended = 0;
            }
        } else if (game.winner != FORD_NONE) {
            if (!ended) {
                message(INFO_ROW, game.winner == FORD_COMPANY ? WORD(companyWin) : WORD(guardWin));
                message(INFO_ROW + 1, WORD(again));
                message(INFO_ROW + 2, "");
                ended = 1;
            } else if (matches(key, KEYS.order)) {
                playing = 0;
                draw_menu();
            }
        } else if (key == RETRO_REDRAW) {
            draw_board();
        } else if (computer_turn()) {
            computer_step();
        } else if (key) {
            field_keys(key);
        }
    }
#ifdef RETRO_GRAPHICS
    retro_gfx_close();
#else
    retro_close();
#ifdef __C64__
    textcolor(old_ink);
    bgcolor(old_background);
    bordercolor(old_border);
#endif
#endif
    return 0;
}
