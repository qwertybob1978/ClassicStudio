#ifndef CMS_CPP_LINK_HPP
#define CMS_CPP_LINK_HPP

/* Two machines, one game: the connect screen and the lockstep exchange of the two-machine editions,
 * the C++ counterpart of platforms/link/cslink_game.h. The protocol (cslink.c) and the serial
 * drivers (cslink_port.c) are the C library, so a C and a C++ edition can play each other.
 *
 * Include it in one file of a program, after the screen layer (cms_gfx.hpp or retro_game.h).
 * CSLINK_TEST_ROLE (1 host, 2 join) builds a test program that connects without questions. */

extern "C" {
#include "cslink.h"
#include "cslink_port.h"
}
#ifdef __DOS__
#include <time.h>
#endif
#ifdef CSLINK_TEST_ROLE
#include <stdio.h>
#endif

#if RETRO_GRAPHICS
/* The event codes of retro_game.h, as retro_gfx_game.h declares them. */
#ifndef RETRO_REDRAW
#define RETRO_REDRAW 256
#define RETRO_QUIT 257
#endif
#endif

namespace cms
{

/** The connect screen's text. A game without a character layer (the 1-bit Mars Conquest) derives.
 */
class LinkScreen
{
  public:
    virtual void clear()
    {
#if RETRO_GRAPHICS
        retro_gfx_clear(0);
#else
        retro_clear();
#endif
    }
    virtual void text(int column, int row, const char *line)
    {
#if RETRO_GRAPHICS
        retro_gfx_text((unsigned char)column, (unsigned char)row, 1, line);
#else
        retro_text((unsigned char)column, (unsigned char)row, line);
#endif
    }
    virtual void show()
    {
#if RETRO_GRAPHICS
        retro_gfx_present();
#else
        retro_wait_frame();
#endif
    }
    virtual int key()
    {
#if RETRO_GRAPHICS
        return retro_gfx_poll_key();
#else
        return retro_poll_key();
#endif
    }
};

/** It has no constructor, so it can live in static storage: set() first. */
class Link
{
  public:
    void set(LinkScreen &screen, unsigned char game, unsigned char version)
    {
        screen_ = &screen;
        game_ = game;
        version_ = version;
        active_ = false;
    }
    /** True while two machines play; false when this machine plays alone. */
    bool active() const
    {
        return active_;
    }
    bool host() const
    {
        return session_.role == CSLINK_HOST;
    }
    unsigned char role() const
    {
        return session_.role;
    }
    /** The host's setting, the same on both machines. */
    unsigned char options() const
    {
        return session_.options;
    }
    int state() const
    {
        return cslink_state(&session_);
    }
    unsigned errors() const
    {
        return session_.errors;
    }
    /** Whether this machine has offered its value of the current step. */
    bool offered() const
    {
        return session_.have_local != 0;
    }
    bool submit(unsigned value, unsigned hash)
    {
        return cslink_submit(&session_, value, hash) != 0;
    }
    bool result(unsigned &mine, unsigned &theirs)
    {
        return cslink_result(&session_, &mine, &theirs) != 0;
    }

    void pump()
    {
        int byte;
        while ((byte = cslink_port_get()) >= 0) {
            cslink_receive(&session_, (unsigned char)byte);
        }
    }

    /* The library counts its timeouts in fiftieths of a second. On the other machines a waiting
     * loop waits for the screen, so one call is one tick. The DOS loop does not: there the ticks
     * come from the clock. */
    void tick()
    {
#ifdef __DOS__
        clock_t now = clock();
        clock_t step = (clock_t)(CLOCKS_PER_SEC / 50);
        unsigned long due;
        if (!step) {
            step = 1;
        }
        due = ticking_ ? (unsigned long)(now - last_) / (unsigned long)step : 1UL;
        if (!due) {
            return;
        }
        /* A long gap (the game drew a frame) counts as a few ticks only. */
        if (due > 5UL || !ticking_) {
            if (due > 5UL) {
                due = 5UL;
            }
            last_ = now;
        } else {
            last_ += (clock_t)due * step;
        }
        ticking_ = true;
        while (due--) {
            cslink_frame(&session_);
        }
#else
        cslink_frame(&session_);
#endif
    }

    void end()
    {
        if (!active_) {
            return;
        }
        cslink_close(&session_);
        cslink_port_close();
        active_ = false;
    }

    /** Shows why the link ended until a key is pressed. */
    void report()
    {
        screen_->clear();
        screen_->text(0, 2, problem());
#ifndef CSLINK_TEST_ROLE
        screen_->text(0, 4, "PRESS A KEY");
        screen_->show();
        while (!screen_->key()) {
            screen_->show();
        }
#else
        screen_->show();
#endif
    }

    /** The connect screen. True when two machines are linked, false to play on this one alone.
     * `options` is the host's game setting; read options() afterwards. */
    bool lobby(unsigned char options)
    {
        unsigned nonce = 1;
        unsigned char wish = 0, port = 1;
        int key;
#ifdef CSLINK_TEST_ROLE
        wish = CSLINK_TEST_ROLE;
        nonce = CSLINK_TEST_ROLE * 1000u;
#else
        for (;;) {
            screen_->clear();
            screen_->text(0, 1, "TWO MACHINES, NULL-MODEM CABLE");
            screen_->text(0, 4, "H  HOST (PLAYER 1)");
            screen_->text(0, 5, "J  JOIN (PLAYER 2)");
            screen_->text(0, 7, "S  PLAY ON THIS MACHINE ONLY");
            screen_->text(0, 9, port == 1 ? "1/2 SERIAL PORT: 1" : "1/2 SERIAL PORT: 2");
            screen_->show();
            do {
                ++nonce; /* the time the player takes makes the two machines differ */
                key = screen_->key();
                if (!key) {
                    screen_->show();
                }
            } while (!key);
            if (key == 'h' || key == 'H') {
                wish = CSLINK_HOST;
            } else if (key == 'j' || key == 'J') {
                wish = CSLINK_JOIN;
            } else if (key == 's' || key == 'S' || key == RETRO_QUIT || key == 'q' || key == 'Q') {
                screen_->clear();
                return false;
            } else if (key == '1' || key == '2') {
                port = (unsigned char)(key - '0');
            }
            if (wish) {
                break;
            }
        }
#endif
        screen_->clear();
        if (cslink_port_open(port, CSLINK_BAUD) != 0) {
            screen_->text(0, 2, "NO SERIAL PORT FOUND");
            screen_->text(0, 4, "PRESS A KEY TO PLAY ALONE");
            screen_->show();
            while (!screen_->key()) {
                screen_->show();
            }
            screen_->clear();
            return false;
        }
        cslink_init(&session_, write, 0, game_, version_, wish, nonce, options);
        active_ = true;
        screen_->text(0, 2, "WAITING FOR THE OTHER MACHINE");
        screen_->text(0, 4, "Q  CANCEL");
        screen_->show();
        while (cslink_state(&session_) == CSL_CONNECTING) {
            pump();
            tick();
            key = screen_->key();
            if (key == 'q' || key == 'Q' || key == RETRO_QUIT) {
                end();
                screen_->clear();
                return false;
            }
            screen_->show();
        }
        if (cslink_state(&session_) != CSL_LINKED) {
            report();
            end();
            screen_->clear();
            return false;
        }
        /* Keep answering for a moment: the peer may still wait for our hello. */
        for (key = 0; key < 4; ++key) {
            pump();
            tick();
            screen_->show();
        }
        screen_->clear();
        return true;
    }

    /** One blocking lockstep step: both machines call it with their own value and get the other's.
     * False when the link ended (state() says why), also when Esc is pressed while waiting. */
    bool exchange(unsigned mine, unsigned hash, unsigned &theirs)
    {
        bool taken = false;
        unsigned own;
        for (;;) {
            pump();
            if (!taken) {
                taken = submit(mine, hash);
            }
            if (taken && result(own, theirs)) {
                return true;
            }
            if (cslink_state(&session_) != CSL_LINKED) {
                return false;
            }
            if (screen_->key() == RETRO_QUIT) {
                return false;
            }
            screen_->show();
            tick();
        }
    }

    static unsigned hash(unsigned so_far, unsigned char byte)
    {
        return cslink_hash(so_far, byte);
    }

  private:
    static void write(void *context, const unsigned char *data, unsigned char length)
    {
        (void)context;
        cslink_port_put(data, length);
    }

    const char *problem() const
    {
        switch (cslink_state(&session_)) {
            case CSL_LOST:
                return "THE LINK WAS LOST";
            case CSL_BAD_VERSION:
                return "THE OTHER GAME DOES NOT MATCH";
            case CSL_DESYNC:
                return "THE TWO GAMES DISAGREE";
            case CSL_BYE:
                return "THE OTHER PLAYER LEFT";
            default:
                return "THE LINK IS CLOSED";
        }
    }

    CsLink session_;
    LinkScreen *screen_;
#ifdef __DOS__
    clock_t last_;
    bool ticking_;
#endif
    unsigned char game_, version_;
    bool active_;
};

#ifdef CSLINK_TEST_ROLE
/** The one line a test build leaves in LINK.LOG, which both machines must agree on. */
class LinkLog
{
  public:
    void clear()
    {
        length_ = 0;
    }
    void number(const char *label, unsigned value)
    {
        char digits[6];
        unsigned char at = 5;
        digits[5] = 0;
        do {
            digits[--at] = (char)('0' + value % 10);
            value /= 10;
        } while (value);
        text(label);
        text(digits + at);
    }
    void write()
    {
        FILE *file = fopen("LINK.LOG", "w");
        line_[length_] = 0;
        if (file) {
            fputs(line_, file);
            fputc('\n', file);
            fclose(file);
        }
    }

  private:
    void text(const char *from)
    {
        while (*from && length_ < sizeof(line_) - 2) {
            line_[length_++] = *from++;
        }
    }

    char line_[112];
    unsigned length_;
};
#endif

} // namespace cms

#endif
