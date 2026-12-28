#include "crater_engine.h"

#include <assert.h>
#include <string.h>

static CraterMatch game;
static CraterRules rules = { 96, 20, 2, 8, 4, 2, 24, 0, 3,
    { { 8, 35, 0 }, { 14, 55, 10 }, { 20, 45, 50 } } };
static CraterLandscape terrain = { { 16, 25, 55, 80 }, 10, 25, 16 };
static unsigned char survey[96];

static void finish_shot(void)
{
    unsigned int ticks;
    for (ticks = 0; ticks < 1500 && game.phase == CRATER_FLIGHT; ++ticks) {
        crater_step(&game);
    }
    assert(game.phase != CRATER_FLIGHT);
}

static void test_flight_and_turns(void)
{
    CraterAim aim = { 0, 11, 0, 0 };
    assert(crater_init(&game, &rules, &terrain, survey, 4, 73));
    assert(!crater_fire(&game, (CraterAim){ CRATER_ANGLE_COUNT, 1, 0, 0 }));
    assert(crater_fire(&game, aim));
    assert(!crater_fire(&game, aim));
    crater_step(&game);
    assert(game.shot.x == 4756 && game.shot.y == 3760);
    assert(game.shot.dx == 660 && game.shot.dy == 152);
    finish_shot();
    assert(game.impact_x != CRATER_NO_SITE);
    assert(game.round == 0 && game.turn > 0);

    assert(crater_init(&game, &rules, &terrain, survey, 4, 73));
    game.wind = -11;
    assert(crater_fire(&game, aim));
    crater_step(&game);
    assert(game.shot.dx == 649);
}

static void test_crater_shop_and_match(void)
{
    CraterAim aim = { 0, 1, 0, 0 };
    assert(crater_init(&game, &rules, &terrain, survey, 2, 73));
    assert(!crater_buy(&game, 0, 1));
    assert(crater_fire(&game, aim));
    game.shot.x = 24 * 256L;
    game.shot.y = 14 * 256L;
    game.shot.dx = 4 * 256L;
    game.shot.dy = -4 * 256L;
    crater_step(&game);
    assert(game.impact_x == 24);
    assert(game.crews[1].armour == 0);
    assert(game.ground[25] < survey[25] && game.crews[1].y == game.ground[25]);
    assert(game.ground[1] == survey[1]);
    assert(game.crews[0].credits == 44);
    assert(game.phase == CRATER_SHOP && game.round_winner == 0);
    assert(!crater_buy(&game, 0, 2));
    assert(crater_buy(&game, 0, 1));
    assert(!crater_buy(&game, 0, 1));
    assert(crater_next_round(&game));
    assert(game.crews[0].credits == 34 && game.crews[0].purchased == 1);
    assert(game.crews[1].armour == rules.armour && game.turn == 1);
    assert(!crater_fire(&game, (CraterAim){ 0, 1, 1, 1 }));
    assert(crater_fire(&game, (CraterAim){ 0, 1, 1, 0 }));
    game.shot.x = 25 * 256L;
    game.shot.y = 10 * 256L;
    game.shot.dx = 0;
    game.shot.dy = 0;
    crater_step(&game);
    assert(game.crews[1].credits == 4);
    assert(game.phase == CRATER_FINISHED && game.winner == 0);
    assert(!crater_next_round(&game));
}

static void test_draw_and_generation(void)
{
    CraterRules one_turn = rules;
    unsigned char saved[96];
    one_turn.turn_limit = 1;
    one_turn.rounds = 1;
    assert(crater_init(&game, &one_turn, &terrain, 0, 2, 13));
    memcpy(saved, game.ground, sizeof(saved));
    assert(crater_init(&game, &one_turn, &terrain, 0, 2, 13));
    assert(!memcmp(saved, game.ground, sizeof(saved)));
    assert(crater_fire(&game, (CraterAim){ 0, 12, 1, 0 }));
    game.shot.x = 0;
    crater_step(&game);
    assert(game.impact_x == CRATER_NO_SITE);
    assert(game.phase == CRATER_FINISHED && game.winner == CRATER_DRAW);
}

static void test_computer_and_bad_content(void)
{
    CraterLandscape invalid = terrain;
    CraterAim aim;
    int shots;
    invalid.spawn[1] = invalid.spawn[0] + 1;
    assert(!crater_init(&game, &rules, &invalid, survey, 2, 13));
    assert(!crater_init(&game, &rules, &terrain, survey, 1, 13));
    survey[0] = 128;
    assert(!crater_init(&game, &rules, &terrain, survey, 2, 13));
    survey[0] = 10;

    assert(crater_init(&game, &rules, &terrain, survey, 4, 13));
    for (shots = 0; shots < 2 * rules.turn_limit && game.phase != CRATER_FINISHED; ++shots) {
        if (game.phase == CRATER_SHOP) {
            assert(crater_next_round(&game));
        }
        aim = crater_computer_aim(&game);
        assert(crater_fire(&game, aim));
        finish_shot();
    }
    assert(game.phase == CRATER_FINISHED);
}

int main(void)
{
    memset(survey, 10, sizeof(survey));
    test_flight_and_turns();
    test_crater_shop_and_match();
    test_draw_and_generation();
    test_computer_and_bad_content();
    return 0;
}
