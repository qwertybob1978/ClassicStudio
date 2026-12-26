/* What the two-machine editions of the games share: the connect screen and a blocking lockstep exchange.
 * Include once, from the edition's main.c. Define CSLINK_GAME_ID (and CSLINK_GAME_VERSION when the rules change)
 * before including it. Works on the character layer (retro_game.h) and the graphics layer (RETRO_GRAPHICS).
 *
 * CSLINK_TEST_ROLE (1 host, 2 join) builds a test program that connects without questions; see docs/serial-link.md. */
#ifndef CSLINK_GAME_H
#define CSLINK_GAME_H

#include "cslink.h"
#include "cslink_port.h"
#ifdef __DOS__
#include <time.h>
#endif

#if RETRO_GRAPHICS
#include "retro_gfx.h"
/* The event codes of retro_game.h, as retro_gfx_game.h declares them. */
#ifndef RETRO_REDRAW
#define RETRO_REDRAW 256
#define RETRO_QUIT   257
#endif
/* A game that draws text itself (the native 1-bit Mars Conquest) defines these two before including this file. */
#ifndef LINK_TEXT
#define LINK_TEXT(x, y, s) retro_gfx_text(x, y, 1, s)
#define LINK_CLEAR() retro_gfx_clear(0)
#endif
#define LINK_SHOW() retro_gfx_present()
#define LINK_KEY() retro_gfx_poll_key()
#else
#include "retro_game.h"
#define LINK_TEXT(x, y, s) retro_text(x, y, s)
#define LINK_CLEAR() retro_clear()
#define LINK_SHOW() retro_wait_frame()
#define LINK_KEY() retro_poll_key()
#endif

#ifndef CSLINK_GAME_VERSION
#define CSLINK_GAME_VERSION 1
#endif

#ifdef CSLINK_TEST_ROLE
#ifdef __CBM__
#include <cbm.h>
#else
#include <stdio.h>
#endif
#endif

static CsLink link_session;
static unsigned char link_active; /* 1 while two machines play; 0 = this machine plays alone */

static void link_write(void *context, const unsigned char *data, unsigned char length)
{
    (void)context;
    cslink_port_put(data, length);
}

static void link_pump(void)
{
    int byte;
    while ((byte = cslink_port_get()) >= 0) cslink_receive(&link_session, (unsigned char)byte);
}

/* The library counts its timeouts in fiftieths of a second. On the other machines a waiting loop waits for the screen,
 * so one call is one tick. The DOS loop does not (a fast PC turns it a thousand times a second): there the ticks are
 * taken from the clock. */
static void link_tick(void)
{
#ifdef __DOS__
    static clock_t last;
    static unsigned char started;
    clock_t now = clock();
    clock_t step = (clock_t)(CLOCKS_PER_SEC / 50);
    unsigned long due;
    if (!step) step = 1;
    due = started ? (unsigned long)(now - last) / (unsigned long)step : 1UL;
    if (!due) return;
    /* A long gap (the game drew a frame) counts as a few ticks only: the other machine was not silent all along. */
    if (due > 5UL || !started) {
        if (due > 5UL) due = 5UL;
        last = now;
    } else last += (clock_t)due * step;
    started = 1;
    while (due--) cslink_frame(&link_session);
#else
    cslink_frame(&link_session);
#endif
}

static int link_is_host(void)
{
    return link_session.role == CSLINK_HOST;
}

static void link_end(void)
{
    if (!link_active) return;
    cslink_close(&link_session);
    cslink_port_close();
    link_active = 0;
}

static const char *link_problem(void)
{
    switch (cslink_state(&link_session)) {
    case CSL_LOST: return "THE LINK WAS LOST";
    case CSL_BAD_VERSION: return "THE OTHER GAME DOES NOT MATCH";
    case CSL_DESYNC: return "THE TWO GAMES DISAGREE";
    case CSL_BYE: return "THE OTHER PLAYER LEFT";
    default: return "THE LINK IS CLOSED";
    }
}

/* Shows why the link ended until a key is pressed. */
static void link_report(void)
{
    LINK_CLEAR();
    LINK_TEXT(0, 2, link_problem());
#ifndef CSLINK_TEST_ROLE
    LINK_TEXT(0, 4, "PRESS A KEY");
    LINK_SHOW();
    while (!LINK_KEY()) LINK_SHOW();
#else
    LINK_SHOW();
#endif
}

/* The connect screen. Returns 1 when two machines are linked, 0 to play on this machine alone.
 * `options` is the host's game setting; read link_session.options afterwards. */
static int link_lobby(unsigned char options)
{
    unsigned int nonce = 1;
    unsigned char wish = 0, port = 1;
    int key;
#ifdef CSLINK_TEST_ROLE
    wish = CSLINK_TEST_ROLE;
    nonce = CSLINK_TEST_ROLE * 1000u;
#else
    for (;;) {
        LINK_CLEAR();
        LINK_TEXT(0, 1, "TWO MACHINES, NULL-MODEM CABLE");
        LINK_TEXT(0, 4, "H  HOST (PLAYER 1)");
        LINK_TEXT(0, 5, "J  JOIN (PLAYER 2)");
        LINK_TEXT(0, 7, "S  PLAY ON THIS MACHINE ONLY");
        LINK_TEXT(0, 9, port == 1 ? "1/2 SERIAL PORT: 1" : "1/2 SERIAL PORT: 2");
        LINK_SHOW();
        do {
            ++nonce; /* the time the player takes makes the two machines differ */
            key = LINK_KEY();
            if (!key) LINK_SHOW();
        } while (!key);
        if (key == 'h' || key == 'H') wish = CSLINK_HOST;
        else if (key == 'j' || key == 'J') wish = CSLINK_JOIN;
        else if (key == 's' || key == 'S' || key == RETRO_QUIT || key == 'q' || key == 'Q') { LINK_CLEAR(); return 0; }
        else if (key == '1' || key == '2') port = (unsigned char)(key - '0');
        if (wish) break;
    }
#endif
    LINK_CLEAR();
    if (cslink_port_open(port, CSLINK_BAUD) != 0) {
        LINK_TEXT(0, 2, "NO SERIAL PORT FOUND");
        LINK_TEXT(0, 4, "PRESS A KEY TO PLAY ALONE");
        LINK_SHOW();
        while (!LINK_KEY()) LINK_SHOW();
        LINK_CLEAR();
        return 0;
    }
    cslink_init(&link_session, link_write, 0, CSLINK_GAME_ID, CSLINK_GAME_VERSION, wish, nonce, options);
    link_active = 1;
    LINK_TEXT(0, 2, "WAITING FOR THE OTHER MACHINE");
    LINK_TEXT(0, 4, "Q  CANCEL");
    LINK_SHOW();
    while (cslink_state(&link_session) == CSL_CONNECTING) {
        link_pump();
        link_tick();
        key = LINK_KEY();
        if (key == 'q' || key == 'Q' || key == RETRO_QUIT) {
            link_end();
            LINK_CLEAR();
            return 0;
        }
        LINK_SHOW();
    }
    if (cslink_state(&link_session) != CSL_LINKED) {
        link_report();
        link_end();
        LINK_CLEAR();
        return 0;
    }
    /* Keep answering for a moment: the peer may still wait for our hello. */
    for (key = 0; key < 4; ++key) {
        link_pump();
        link_tick();
        LINK_SHOW();
    }
    LINK_CLEAR();
    return 1;
}

/* One blocking lockstep step: both machines call it with their own value and get the other's. Returns 0 when the
 * link ended (cslink_state says why), also when Esc is pressed while waiting. */
static int link_exchange(unsigned int mine, unsigned int hash, unsigned int *theirs)
{
    unsigned char taken = 0;
    for (;;) {
        link_pump();
        if (!taken) taken = (unsigned char)cslink_submit(&link_session, mine, hash);
        if (taken && cslink_result(&link_session, 0, theirs)) return 1;
        if (cslink_state(&link_session) != CSL_LINKED) return 0;
        if (LINK_KEY() == RETRO_QUIT) return 0;
        LINK_SHOW();
        link_tick();
    }
}

#ifdef CSLINK_TEST_ROLE
/* The test build ends with one line that both machines must agree on. No printf: the test build of the largest game
 * has to fit a Commodore 64 too. */
static char link_log_line[112];
static unsigned char link_log_length;

static void link_log_text(const char *text)
{
    while (*text && link_log_length < sizeof(link_log_line) - 2) link_log_line[link_log_length++] = *text++;
}

static void link_log_number(const char *label, unsigned int value)
{
    char digits[6];
    unsigned char at = 5;
    digits[5] = 0;
    do {
        digits[--at] = (char)('0' + value % 10);
        value /= 10;
    } while (value);
    link_log_text(label);
    link_log_text(digits + at);
}

static void link_log_write(void)
{
#ifdef __CBM__
    link_log_line[link_log_length++] = '\n';
    if (cbm_open(2, 8, 2, "LINK.LOG,s,w") == 0) {
        cbm_write(2, link_log_line, link_log_length);
        cbm_close(2);
    }
#else
    FILE *file = fopen("LINK.LOG", "w");
    if (file) {
        fputs(link_log_line, file);
        fputc('\n', file);
        fclose(file);
    }
#endif
}
#endif
#endif
