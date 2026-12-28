/* Flip Fields on two machines: the host plays dark, the guest light, each on their own screen. Play
 * is turn based: only the keys of the player whose turn it is count, and both machines apply them,
 * so the two boards stay the same. The game itself is that of one machine; this file puts the link
 * between its keys and the keyboard. */
#include "program.hpp"
#include "cms_link.hpp"

namespace
{

const int GAME_ID = 3;

/* Keys travel as their place in this list, never as character codes: machines differ. */
const char KEYS[] = "wsadheWSADHE \r\nmMpPnN";

class Linked
{
  public:
    void set(cms::LinkScreen &screen, flip::Session &session, flip::Program &program)
    {
        link_.set(screen, GAME_ID, 1);
        session_ = &session;
        program_ = &program;
        started_ = false;
        shown_ = false;
#ifdef CSLINK_TEST_ROLE
        wait_ = 0;
#endif
    }

    /** The key the session gets next, from this machine or from the other; 0 for none. */
    int poll_key();

    void end()
    {
        link_.end();
    }

#ifdef CSLINK_TEST_ROLE
    void log();
#endif

  private:
    unsigned hash() const;
    /** Whose keys count now: the menu and the end of a game belong to the host. */
    int owner() const
    {
        const flip::Game &game = session_->game();
        if (session_->menu_open() || game.finished()) {
            return CSLINK_HOST;
        }
        return game.turn() == flip::DARK ? CSLINK_HOST : CSLINK_JOIN;
    }
    static unsigned code(int key);
    bool useful(int key) const;

    cms::Link link_;
    flip::Session *session_;
    flip::Program *program_;
    bool started_, shown_;
#ifdef CSLINK_TEST_ROLE
    unsigned wait_;
#endif
};

unsigned Linked::hash() const
{
    const flip::Game &game = session_->game();
    unsigned h = (unsigned)(game.turn() + ((session_->menu_open() ? 1 : 0) << 4) +
                            ((game.finished() ? 1 : 0) << 5));
    int cell;
    for (cell = 0; cell < flip::CELLS; ++cell) {
        h = cms::Link::hash(h, (unsigned char)game.board().at(cell));
    }
    return cms::Link::hash(h, (unsigned char)session_->cursor());
}

unsigned Linked::code(int key)
{
    unsigned i;
    for (i = 0; KEYS[i]; ++i) {
        if (key == KEYS[i]) {
            return i + 1u;
        }
    }
    return 0;
}

bool Linked::useful(int key) const
{
    bool menu = session_->menu_open();
    switch (key) {
        case 'w':
        case 'W':
        case 's':
        case 'S':
        case 'a':
        case 'A':
        case 'd':
        case 'D':
        case 'h':
        case 'H':
        case ' ':
        case 'e':
        case 'E':
        case '\r':
        case '\n':
        case 'm':
        case 'M':
            return !menu || key == 'h' || key == 'H';
        case 'p':
        case 'P':
        case 'n':
        case 'N':
            return menu;
        default:
            return false;
    }
}

int Linked::poll_key()
{
    unsigned mine = 0, theirs = 0;
    int key;
    if (!started_) {
        started_ = true;
        if (link_.lobby((unsigned char)(session_->hints() ? 1 : 0))) {
            session_->set_hints(link_.options() != 0);
            return 'p'; /* two players, on both machines */
        }
        return RETRO_REDRAW;
    }
#if RETRO_GRAPHICS
    key = retro_gfx_poll_key();
#else
    key = retro_poll_key();
#endif
    if (!link_.active()) {
        return key;
    }
    if (key == 'q' || key == 'Q' || key == RETRO_QUIT || key == RETRO_REDRAW) {
        return key;
    }
    if (!shown_ && !session_->menu_open()) {
        shown_ = true;
        program_->note(link_.host() ? "YOU: DARK" : "YOU: LIGHT");
    }
    if (session_->menu_open()) {
        shown_ = false;
    }
    link_.pump();
    link_.tick();
    if (!link_.offered()) {
        if (owner() == link_.role()) {
#ifdef CSLINK_TEST_ROLE
            /* The test players take the first legal move, one every few frames. */
            if (!session_->menu_open() && !session_->game().finished() && ++wait_ > 3) {
                const flip::Game &game = session_->game();
                int cell, cursor = session_->cursor();
                wait_ = 0;
                for (cell = 0; cell < flip::CELLS; ++cell) {
                    if (game.board().gain(cell, game.turn())) {
                        break;
                    }
                }
                if (cell != cursor) {
                    key = cell % flip::SIZE != cursor % flip::SIZE
                              ? (cell % flip::SIZE > cursor % flip::SIZE ? 'd' : 'a')
                              : (cell > cursor ? 's' : 'w');
                } else {
                    key = ' ';
                }
            } else {
                key = 0;
            }
#endif
            if (useful(key)) {
                mine = code(key);
            }
            if (mine) {
                link_.submit(mine, hash());
            }
        } else {
            link_.submit(0, hash());
        }
    }
    key = 0;
    if (link_.result(mine, theirs)) {
        if (owner() != link_.role()) {
            mine = theirs;
        }
        key = mine && mine < sizeof(KEYS) ? KEYS[mine - 1] : 0;
    } else if (link_.state() != CSL_LINKED) {
        link_.report();
        link_.end();
        return 'q';
    }
#ifdef CSLINK_TEST_ROLE
    if (session_->game().finished()) {
        return 'q';
    }
#endif
    return key;
}

#ifdef CSLINK_TEST_ROLE
void Linked::log()
{
    static cms::LinkLog log;
    const flip::Board &board = session_->game().board();
    int dark = board.count(flip::DARK), light = board.count(flip::LIGHT);
    log.clear();
    log.number("flip dark=", dark);
    log.number(" light=", light);
    log.number(" finished=", (unsigned)(dark + light));
    log.number(" hash=", hash());
    log.number(" link=", link_.state());
    log.number(" errors=", link_.errors());
    log.write();
}
#endif

/* Static memory: too large for the stack of the small targets. */
flip::Session session;
Linked linked;

} // namespace

int main()
{
    flip::Program program; /* small; a global one would need a constructor run before main */
    cms::LinkScreen screen;
    bool running = true;
    if (!program.open()) {
        linked.end();
        return 1;
    }
    linked.set(screen, session, program);
    session.reset(program);
    retro_music(1);
    while (running) {
        int key = linked.poll_key();
        if (!key) {
            retro_wait_frame();
            continue;
        }
        running = session.key(key);
    }
    retro_close();
#ifdef CSLINK_TEST_ROLE
    linked.log();
#endif
    linked.end();
    return 0;
}
