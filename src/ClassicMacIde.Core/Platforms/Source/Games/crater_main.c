#include "crater_engine.h"
#include "crater_art.h"
#include "crater_data.h"
#include "crater_landscape.h"
#include "retro_game.h"
#include "retro_gfx.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#if DUEL_SHELLS_COUNT < 2 || DUEL_SHELLS_COUNT > CRATER_MAX_SHELLS || DUEL_CREWS_COUNT != 4
#error Crater Duel needs two to eight shells and four crews
#endif

#define LAND_Y 174
#define TANK_SLOT_COUNT 4
#define SHOT_SLOT 4
#define IMPACT_TILE 5
#define SHELL_TILE 4
#define IMPACT_FRAMES 9

static CraterMatch game;
static CraterAim aim;
static unsigned char height_cache[CRATER_COLUMNS];
static unsigned char crew_count = 2;
static unsigned char computer_mask = 2;
static unsigned char setup_crew;
static unsigned char generated;
static unsigned char muted;
static unsigned char shop_crew;
static unsigned char selected;
static unsigned char flash;
static unsigned char tone;
static unsigned char finished_screen;
static unsigned char quit_match;
static char line[33];

#ifdef RETRO_TEST_HOOKS
static const char *test_endings[] = { "win", "draw", "quit" };
static int test_ending(void)
{
    if (game.phase != CRATER_FINISHED) return quit_match ? 2 : -1;
    return game.winner == CRATER_DRAW ? 1 : 0;
}

static void test_dump(void)
{
    printf("round=%u\nwinner=%u\n", game.round, game.winner);
}
#endif

static void text(unsigned char y, const char *content)
{
    unsigned char i = 0;
    while (i < 32 && content[i]) {
        ++i;
    }
    memmove(line, content, i);
    memset(line + i, ' ', 32 - i);
    line[32] = 0;
    retro_gfx_text(0, y, duel_colours[0].hud, line);
}

static int key_is(int key, const char *binding)
{
    return key > 0 && key < 256 && binding[0] && toupper(key) == toupper(binding[0]);
}

static int computer(unsigned char crew)
{
    return (computer_mask & (1 << crew)) != 0;
}

static void hide_sprites(void)
{
    unsigned char slot;
    for (slot = 0; slot <= SHOT_SLOT; ++slot) {
        retro_gfx_sprite(slot, 0, 0, RETRO_TRANSPARENT);
    }
}

static void reset_aim(void)
{
    aim.angle = CRATER_ANGLE_COUNT / 2;
    aim.power = 12;
    aim.left = game.crews[game.turn].x >= CRATER_COLUMNS / 2;
    aim.shell = game.crews[game.turn].purchased;
}

static int start_match(void)
{
    CraterRules rules;
    CraterLandscape landscape;
    unsigned char shell;
    rules.width = CRATER_COLUMNS;
    rules.armour = duel_rules[0].armour;
    rules.rounds = duel_rules[0].rounds;
    rules.turn_limit = duel_rules[0].turn_limit;
    rules.starting_credits = duel_rules[0].credits;
    rules.credits_per_damage = duel_rules[0].reward;
    rules.gravity = duel_rules[0].gravity;
    rules.wind_limit = duel_rules[0].wind;
    rules.shell_count = DUEL_SHELLS_COUNT;
    for (shell = 0; shell < rules.shell_count; ++shell) {
        rules.shells[shell].price = duel_shells[shell].price;
        rules.shells[shell].radius = duel_shells[shell].radius;
        rules.shells[shell].damage = duel_shells[shell].damage;
    }
    memcpy(landscape.spawn, crater_spawns, sizeof(landscape.spawn));
    landscape.spawn[crew_count - 1] = crater_spawns[3];
    landscape.base_height = duel_rules[0].base_height;
    landscape.hill_height = duel_rules[0].hill_height;
    landscape.hill_spacing = duel_rules[0].hill_spacing;
    if (!crater_init(&game, &rules, &landscape, generated ? 0 : crater_survey, crew_count,
            duel_rules[0].seed)) {
        return 0;
    }
    finished_screen = 0;
    flash = 0;
    reset_aim();
    return 1;
}

static void setup_screen(void)
{
    unsigned char i;
    hide_sprites();
    retro_gfx_clear(duel_colours[0].sky);
    text(2, duel_text[DUEL_TEXT_title].line);
    for (i = 0; i < crew_count; ++i) {
        sprintf(line, "%c %u %-8.8s %c", i == setup_crew ? '>' : ' ', i + 1,
            duel_crews[i].name, computer(i) ? 'C' : 'H');
        text((unsigned char)(6 + i), line);
    }
    text(12, generated ? duel_text[DUEL_TEXT_generated].line : duel_text[DUEL_TEXT_survey].line);
    text(17, duel_text[DUEL_TEXT_setup].line);
    sprintf(line, "%c SLOT  %c CPU  %c TERRAIN", duel_keys[0].select[0], duel_keys[0].cpu[0],
        duel_keys[0].random[0]);
    text(18, line);
    retro_gfx_present();
}

static int prepare_match(void)
{
    int key;
    setup_screen();
    for (;;) {
        key = retro_gfx_poll_key();
        if (key_is(key, duel_keys[0].quit)) {
            quit_match = 1;
            return 0;
        }
        if (key == RETRO_QUIT) return 0;
        if (key_is(key, duel_keys[0].confirm)) {
            if (start_match()) return 1;
            text(20, duel_text[DUEL_TEXT_invalid].line);
            retro_gfx_present();
            continue;
        }
        if (key_is(key, duel_keys[0].random)) {
            generated = !generated;
        } else if (key_is(key, duel_keys[0].select)) {
            setup_crew = (setup_crew + 1) % crew_count;
        } else if (key_is(key, duel_keys[0].cpu)) {
            computer_mask ^= 1 << setup_crew;
        } else if (key >= '2' && key <= '4') {
            crew_count = (unsigned char)(key - '0');
            setup_crew = 0;
        } else if (key != RETRO_REDRAW) {
            retro_gfx_present();
            continue;
        }
        setup_screen();
    }
}

static void draw_ground(void)
{
    unsigned short x = 0;
    while (x < CRATER_COLUMNS) {
        unsigned char height = game.ground[x];
        unsigned char old = height_cache[x];
        unsigned short next = x + 1;
        if (height == old) {
            ++x;
            continue;
        }
        while (next < CRATER_COLUMNS && game.ground[next] == height && height_cache[next] == old) {
            ++next;
        }
        if (old != 255 && old > height) {
            retro_gfx_fill(x * 2, LAND_Y - old, (next - x) * 2, old - height, duel_colours[0].sky);
        }
        retro_gfx_fill(x * 2, LAND_Y - height, (next - x) * 2, height + 1, duel_colours[0].subsoil);
        retro_gfx_fill(x * 2, LAND_Y - height, (next - x) * 2, 1, duel_colours[0].ridge);
        memset(&height_cache[x], height, next - x);
        x = next;
    }
}

static void draw_tanks(void)
{
    unsigned char crew;
    for (crew = 0; crew < crew_count; ++crew) {
        const CraterCrew *tank = &game.crews[crew];
        retro_gfx_sprite(crew, tank->x * 2 - 4, LAND_Y - tank->y - 7,
            tank->armour ? crew : RETRO_TRANSPARENT);
    }
}

static void begin_field(void)
{
    hide_sprites();
    retro_gfx_clear(duel_colours[0].sky);
    memset(height_cache, 255, sizeof(height_cache));
    draw_ground();
    draw_tanks();
}

static void draw_aim(void)
{
    const CraterCrew *tank = &game.crews[game.turn];
    sprintf(line, "R%u %-8.8s HP%03u WIND%+03d", game.round + 1,
        duel_crews[game.turn].name, tank->armour, game.wind);
    text(0, line);
    sprintf(line, "%c%02u  P%02u  %-8.8s  $%04u", aim.left ? '<' : '>',
        15 + (aim.angle * 15 + 1) / 2, aim.power, duel_shells[aim.shell].name, tank->credits);
    text(1, line);
    sprintf(line, "%c%c%c%c: AIM  %c/%c: POWER", duel_keys[0].left[0], duel_keys[0].right[0],
        duel_keys[0].rise[0], duel_keys[0].lower[0], duel_keys[0].less[0], duel_keys[0].more[0]);
    text(22, line);
    sprintf(line, "%-5.5s FIRE  %c SHELL  %c QUIT", duel_text[DUEL_TEXT_confirm].line,
        duel_keys[0].select[0], duel_keys[0].quit[0]);
    text(23, line);
}

static void draw_shop(void)
{
    const CraterCrew *tank = &game.crews[shop_crew];
    hide_sprites();
    retro_gfx_clear(duel_colours[0].sky);
    text(3, duel_text[DUEL_TEXT_shop].line);
    sprintf(line, "%-8.8s  $%04u", duel_crews[shop_crew].name, tank->credits);
    text(6, line);
    sprintf(line, "> %-12.12s  $%03u", duel_shells[selected].name, duel_shells[selected].price);
    text(10, line);
    sprintf(line, "%c SHELL  %-5.5s BUY  %c PASS", duel_keys[0].select[0],
        duel_text[DUEL_TEXT_confirm].line, duel_keys[0].pass[0]);
    text(18, line);
}

static void shop_next(void)
{
    while (++shop_crew < crew_count && computer(shop_crew)) {
        unsigned char shell = game.rules.shell_count;
        while (--shell && !crater_buy(&game, shop_crew, shell)) { }
    }
    selected = 1;
    if (shop_crew == crew_count) {
        crater_next_round(&game);
        reset_aim();
        begin_field();
        draw_aim();
    } else {
        draw_shop();
    }
}

static void shop_input(int key)
{
    if (key_is(key, duel_keys[0].select)) {
        selected = selected + 1 == game.rules.shell_count ? 1 : selected + 1;
        draw_shop();
    } else if (key_is(key, duel_keys[0].confirm) && crater_buy(&game, shop_crew, selected)) {
        shop_next();
    } else if (key_is(key, duel_keys[0].pass)) {
        shop_next();
    }
}

static void draw_ending(void)
{
    unsigned char i;
    finished_screen = 1;
    hide_sprites();
    retro_gfx_clear(duel_colours[0].sky);
    text(4, game.winner == CRATER_DRAW ? duel_text[DUEL_TEXT_draw].line : duel_text[DUEL_TEXT_win].line);
    if (game.winner != CRATER_DRAW) {
        text(5, duel_crews[game.winner].name);
    }
    for (i = 0; i < crew_count; ++i) {
        sprintf(line, "%-8.8s %u WINS  $%04u", duel_crews[i].name, game.crews[i].wins,
            game.crews[i].credits);
        text((unsigned char)(8 + 2 * i), line);
    }
    text(19, duel_text[DUEL_TEXT_again].line);
}

static void play_effect(unsigned char note)
{
    if (!muted) {
        retro_gfx_tone(0, note, 1);
        tone = duel_effects[0].frames;
    }
}

static void flight_frame(void)
{
    crater_step(&game);
    if (game.phase == CRATER_FLIGHT && game.shot.y / 256 < LAND_Y - 16) {
        retro_gfx_sprite(SHOT_SLOT, (short)(game.shot.x / 128) - 3,
            LAND_Y - (short)(game.shot.y / 256) - 3, SHELL_TILE);
    } else {
        retro_gfx_sprite(SHOT_SLOT, 0, 0, RETRO_TRANSPARENT);
    }
    if (game.phase != CRATER_FLIGHT) {
        if (game.impact_x != CRATER_NO_SITE) {
            flash = IMPACT_FRAMES;
            draw_ground();
            draw_tanks();
            retro_gfx_sprite(SHOT_SLOT, game.impact_x * 2 - 4, LAND_Y - game.impact_y - 4, IMPACT_TILE);
            play_effect(duel_effects[0].impact);
        }
        reset_aim();
        draw_aim();
    }
}

static void aim_input(int key)
{
    if (computer(game.turn)) {
        aim = crater_computer_aim(&game);
        key = (unsigned char)duel_keys[0].confirm[0];
    } else if (key_is(key, duel_keys[0].left)) {
        aim.left = 1;
    } else if (key_is(key, duel_keys[0].right)) {
        aim.left = 0;
    } else if (key_is(key, duel_keys[0].rise) && aim.angle + 1 < CRATER_ANGLE_COUNT) {
        ++aim.angle;
    } else if (key_is(key, duel_keys[0].lower) && aim.angle) {
        --aim.angle;
    } else if (key_is(key, duel_keys[0].less) && aim.power > 1) {
        --aim.power;
    } else if (key_is(key, duel_keys[0].more) && aim.power < CRATER_MAX_POWER) {
        ++aim.power;
    } else if (key_is(key, duel_keys[0].select)) {
        aim.shell = aim.shell ? 0 : game.crews[game.turn].purchased;
    }
    if (key_is(key, duel_keys[0].confirm) && crater_fire(&game, aim)) {
        play_effect(duel_effects[0].fire);
    }
    if (key) {
        draw_aim();
    }
}

int main(void)
{
    unsigned char tile;
    int key;
    if (retro_gfx_open(duel_text[DUEL_TEXT_title].line) != 0) {
        return 1;
    }
    for (tile = 0; tile < CRATER_ART_COUNT; ++tile) {
        retro_gfx_define_tile(tile, crater_art[tile]);
    }
    if (!prepare_match()) {
        retro_gfx_close();
        return 0;
    }
    shop_crew = 255;
    begin_field();
    draw_aim();
    for (;;) {
        key = retro_gfx_poll_key();
        if (key_is(key, duel_keys[0].quit)) {
            quit_match = 1;
            break;
        }
        if (key == RETRO_QUIT) break;
        if (key_is(key, duel_keys[0].mute)) {
            muted = !muted;
            retro_gfx_tone(0, 0, 0);
        }
        if (tone && !--tone) {
            retro_gfx_tone(0, 0, 0);
        }
        if (flash) {
            if (!--flash) {
                retro_gfx_sprite(SHOT_SLOT, 0, 0, RETRO_TRANSPARENT);
            }
        } else if (game.phase == CRATER_AIM) {
            aim_input(key);
        } else if (game.phase == CRATER_FLIGHT) {
            flight_frame();
        } else if (game.phase == CRATER_SHOP) {
            if (shop_crew == 255) {
                shop_next();
            } else {
                shop_input(key);
            }
            if (game.phase == CRATER_AIM) {
                shop_crew = 255;
            }
        } else if (!finished_screen) {
            draw_ending();
        } else if (key_is(key, duel_keys[0].restart)) {
            if (!prepare_match()) {
                break;
            }
            shop_crew = 255;
            begin_field();
            draw_aim();
        }
        retro_gfx_present();
    }
    retro_gfx_tone(0, 0, 0);
    retro_gfx_close();
    return 0;
}
