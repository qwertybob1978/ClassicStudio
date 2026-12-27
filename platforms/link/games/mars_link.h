/* Mars Conquest on two machines: the host leads the legion, the guest the Syndicate, one headquarters against the
 * other (no computer opponent). Both machines simulate the whole battle. Every frame each sends the buttons it
 * pressed; both apply the host's and then the guest's to that player's own cursor, menus and selection.
 * Included by mars_main.c when the project is a two-machine edition (MARS_LINK). */
#ifndef MARS_LINK_H
#define MARS_LINK_H

/* Sent in place of the survey map bit, which each machine handles for itself. */
#define MARS_LINK_QUIT (1U << cfg_mars_action_overview)

/* Frames per simulation tick while two machines play. The editions differ on their own (MARS_FRAME_DIVISOR 4 to 6),
 * but both machines run in lockstep and must tick on the same frame. */
#define MARS_LINK_DIVISOR 5

/* What a player sees and has in hand. */
typedef struct MarsPlayer {
    unsigned char cursor_x, cursor_y, view_x, view_y;
    unsigned char menu, choice, placing, store, ctx, armed, ui_alert, note_left;
    unsigned char selection[MARS_GROUP_BYTES], groups[4][MARS_GROUP_BYTES];
} MarsPlayer;

static MarsPlayer mars_players[2];

static void mars_player_save(MarsPlayer *p)
{
    p->cursor_x = mars_cursor_x; p->cursor_y = mars_cursor_y;
    p->view_x = mars_view_x; p->view_y = mars_view_y;
    p->menu = mars_menu; p->choice = mars_choice; p->placing = mars_placing; p->store = mars_store;
    p->ctx = mars_ctx; p->armed = mars_armed; p->ui_alert = mars_ui_alert; p->note_left = mars_note_left;
    memcpy(p->selection, mars_selection, sizeof(p->selection));
    memcpy(p->groups, mars_groups, sizeof(p->groups));
}

static void mars_player_load(unsigned char side)
{
    MarsPlayer *p = &mars_players[side];
    unsigned char i, g;
    mars_me = side;
    mars_cursor_x = p->cursor_x; mars_cursor_y = p->cursor_y;
    mars_view_x = p->view_x; mars_view_y = p->view_y;
    mars_menu = p->menu; mars_choice = p->choice; mars_placing = p->placing; mars_store = p->store;
    mars_ctx = p->ctx; mars_armed = p->armed; mars_ui_alert = p->ui_alert; mars_note_left = p->note_left;
    memcpy(mars_selection, p->selection, sizeof(mars_selection));
    memcpy(mars_groups, p->groups, sizeof(mars_groups));
    /* The fallen leave every player's selection and groups. */
    for (i = 0; i < MARS_CAP; ++i)
        if (!mars_actors[i].hp || mars_actors[i].team != side) {
            mars_selection[i >> 3] &= (unsigned char)~(1U << (i & 7));
            for (g = 0; g < 4; ++g) mars_groups[g][i >> 3] &= (unsigned char)~(1U << (i & 7));
        }
}

static unsigned int mars_link_hash(void)
{
    unsigned int h = mars_rng;
    unsigned char i;
    h = cslink_hash(h, (unsigned char)mars_ticks);
    for (i = 0; i < 2; ++i) {
        h = cslink_hash(h, (unsigned char)mars_sides[i].credits);
        h = cslink_hash(h, (unsigned char)(mars_sides[i].credits >> 8));
    }
    for (i = 0; i < MARS_CAP; ++i) {
        if (!mars_actors[i].hp) continue;
        h = cslink_hash(h, mars_actors[i].x);
        h = cslink_hash(h, mars_actors[i].y);
        h = cslink_hash(h, (unsigned char)mars_actors[i].hp);
    }
    return h;
}

/* Called once, after the screen is open. */
static void mars_link_connect(void)
{
    mars_versus = (unsigned char)link_lobby(0);
    mars_me = (unsigned char)(mars_versus && !link_is_host());
}

/* While a briefing waits for a key the other machine must still be answered. The test build presses Enter itself. */
static int mars_link_idle(void)
{
    if (!mars_versus) return 0;
    link_pump();
    link_tick();
#ifdef CSLINK_TEST_ROLE
    return 13;
#else
    return 0;
#endif
}

/* The host's choice of battle counts. */
static unsigned char mars_link_mission(unsigned char mission)
{
    unsigned int theirs = 0;
    if (mars_versus && link_exchange(mission, 0, &theirs) && !link_is_host()) mission = (unsigned char)theirs;
    return mission < MARS_MISSIONS ? mission : 0;
}

/* After mars_start(): both players begin at their own headquarters. */
static void mars_link_begin(void)
{
    unsigned char side, mine = mars_me;
    if (!mars_versus) return;
    for (side = 0; side < 2; ++side) {
        mars_me = side;
        mars_cursor_x = mars_x(&mars_actors[mars_heads[side]]);
        mars_cursor_y = mars_y(&mars_actors[mars_heads[side]]);
        mars_view_x = mars_view_y = 0;
        mars_center(mars_cursor_x, mars_cursor_y);
        mars_menu = mars_store = mars_ctx = mars_armed = mars_ui_alert = mars_note_left = 0;
        mars_placing = MARS_NONE;
        mars_choice = 1;
        memset(mars_selection, 0, sizeof(mars_selection));
        memset(mars_groups, 0, sizeof(mars_groups));
        mars_player_save(&mars_players[side]);
    }
    mars_player_load(mine);
}

/* One frame of input. Returns 0 when the battle cannot go on (the link ended). */
static int mars_link_step(unsigned int keys, int key)
{
    unsigned int mine, theirs, inputs[2];
    unsigned char side, self = mars_me, overview = mars_overview;
    if (key == 77) {
        mars_mute = !mars_mute;
        if (mars_mute) { retro_gfx_tone(0, 0, 0); mars_song_wait = 0; }
    }
    mine = keys & (unsigned int)~MARS_LINK_QUIT;
    if (key == 81 || key == 27) mine |= MARS_LINK_QUIT;
#ifdef CSLINK_TEST_ROLE
    mine = mars_link_script();
#endif
    if (!link_exchange(mine, mars_link_hash(), &theirs)) {
        link_report();
        mars_end = MARS_QUIT;
        return 0;
    }
    inputs[self] = mine;
    inputs[1 - self] = theirs;
    if (keys & (1U << cfg_mars_action_overview)) {
        overview = (unsigned char)!overview;
        retro_gfx_sprite(0, 0, 0, 255);
        retro_gfx_clear(0); mars_clear_view();
    }
    mars_player_save(&mars_players[self]);
    for (side = 0; side < 2; ++side) {
        if (inputs[side] & MARS_LINK_QUIT) mars_end = MARS_QUIT;
        mars_player_load(side);
        mars_overview = 0;
        mars_input(inputs[side] & (unsigned int)~MARS_LINK_QUIT, 0);
        /* A held alert or message runs out for both players. */
        mars_player_save(&mars_players[side]);
    }
    mars_player_load(self);
    mars_overview = overview;
    if (overview) { retro_gfx_clear(0); mars_overview_draw(); }
    return mars_end < 0;
}
#endif
