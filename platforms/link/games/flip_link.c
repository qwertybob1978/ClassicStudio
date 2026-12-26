/* Flip Fields on two machines: the host plays dark, the guest light, each on their own screen. link_game.h is the
 * unchanged single machine main file. Play is turn based: only the keys of the player whose turn it is count, and
 * both machines apply them, so the two boards stay the same. */
#define CSLINK_GAME_ID 3
#include "cslink_game.h"
#include "table_ui.h"

static int flip_link_poll_key(void);

#if RETRO_GRAPHICS
#include "retro_gfx_game.h"
#undef retro_poll_key
#define retro_poll_key() flip_link_poll_key()
#else
#define retro_poll_key flip_link_poll_key
#endif
#define main link_game_main
#include "link_game.h"
#undef main
#undef retro_poll_key

#if RETRO_GRAPHICS
#define LOCAL_KEY() retro_gfx_poll_key()
#else
#define LOCAL_KEY() retro_poll_key()
#endif

static unsigned char link_started, link_shown;
#ifdef CSLINK_TEST_ROLE
static unsigned int link_test_moves, link_test_wait;
#endif

static unsigned int flip_link_hash(void)
{
    unsigned int h = (unsigned int)(turn + (menu_open << 4) + (finished << 5));
    unsigned char cell;
    for (cell = 0; cell < FLIP_CELLS; ++cell) h = cslink_hash(h, board[cell]);
    h = cslink_hash(h, cursor);
    return h;
}

/* Whose keys count now: the menu and the end of a game belong to the host. */
static unsigned char flip_link_owner(void)
{
    if (menu_open || finished) return CSLINK_HOST;
    return turn == FLIP_DARK ? CSLINK_HOST : CSLINK_JOIN;
}

static int flip_link_useful(int key)
{
    switch (key) {
    case 'w': case 'W': case 's': case 'S': case 'a': case 'A': case 'd': case 'D':
    case 'h': case 'H': case ' ': case 'e': case 'E': case '\r': case '\n': case 'm': case 'M':
        return !menu_open || key == 'h' || key == 'H';
    case 'p': case 'P': case 'n': case 'N':
        return menu_open;
    default:
        return 0;
    }
}

static int flip_link_poll_key(void)
{
    unsigned int mine = 0, theirs;
    int key;
    if (!link_started) {
        link_started = 1;
        if (link_lobby((unsigned char)hints)) {
            hints = link_session.options;
            return 'p'; /* two players, on both machines */
        }
        return RETRO_REDRAW;
    }
    key = LOCAL_KEY();
    if (!link_active) return key;
    if (key == 'q' || key == 'Q' || key == RETRO_QUIT) return key;
    if (key == RETRO_REDRAW) return key;
    if (!link_shown && !menu_open) {
        link_shown = 1;
        ui_line(20, 0, UI_CYAN, link_is_host() ? "YOU: DARK" : "YOU: LIGHT");
        ui_present();
    }
    if (menu_open) link_shown = 0;
    link_pump();
    cslink_frame(&link_session);
    if (link_session.have_local == 0) {
        if (flip_link_owner() == link_session.role) {
#ifdef CSLINK_TEST_ROLE
            /* The test players take the first legal move, one every few frames. */
            if (!menu_open && !finished && ++link_test_wait > 3) {
                unsigned char cell;
                link_test_wait = 0;
                for (cell = 0; cell < FLIP_CELLS; ++cell)
                    if (flip_gain(board, cell, turn)) break;
                if (cell != cursor) key = cell % FLIP_N != cursor % FLIP_N ? (cell % FLIP_N > cursor % FLIP_N ? 'd' : 'a')
                                                                          : (cell > cursor ? 's' : 'w');
                else {
                    key = ' ';
                    ++link_test_moves;
                }
            } else key = 0;
#endif
            if (flip_link_useful(key)) mine = (unsigned int)key;
            if (mine) cslink_submit(&link_session, mine, flip_link_hash());
        } else {
            cslink_submit(&link_session, 0, flip_link_hash());
        }
    }
    key = 0;
    if (cslink_result(&link_session, &mine, &theirs))
        key = (int)(flip_link_owner() == link_session.role ? mine : theirs);
    else if (cslink_state(&link_session) != CSL_LINKED) {
        link_report();
        link_end();
        return 'q';
    }
#ifdef CSLINK_TEST_ROLE
    if (finished) return 'q';
#endif
    return key;
}

int main(void)
{
    int result = link_game_main();
#ifdef CSLINK_TEST_ROLE
    {
        char line[80];
        sprintf(line, "flip dark=%u light=%u finished=%u hash=%u link=%u errors=%u", (unsigned)flip_discs(board, FLIP_DARK),
                (unsigned)flip_discs(board, FLIP_LIGHT), (unsigned)(flip_discs(board, FLIP_DARK) + flip_discs(board, FLIP_LIGHT)),
                flip_link_hash(), (unsigned)cslink_state(&link_session), link_session.errors);
        link_test_log(line);
    }
#endif
    link_end();
    return result;
}
