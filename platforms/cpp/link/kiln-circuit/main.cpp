/* Kiln Circuit on two machines: one boxer each. The game is that of one machine; this file puts the
 * link between it and the input. */
#include "view.hpp"

/* V mutes: M chooses the mode here. */
#define RETRO_SOUND_MUTE_KEY 'v'
#include "program.hpp"
#include "cms_link.hpp"

namespace
{

const int GAME_ID = 2;
const unsigned LINK_QUIT = 0x8000u;
/* The buttons that act once: each player's E starts, and M and H (settings) belong to the host. */
const unsigned LINK_ACTIONS = 0x7FFFu;

class LinkedPads : public expedition::LocalPads
{
  public:
    void set(cms::LinkScreen &screen, kiln::Bout &bout)
    {
        link_.set(screen, GAME_ID, 1);
        bout_ = &bout;
        first_ = second_ = 0;
        key_ = 0;
        quit_ = false;
#ifdef CSLINK_TEST_ROLE
        ticks_ = 0;
#endif
    }

    void init()
    {
        expedition::LocalPads::init();
        if (link_.lobby((unsigned char)cfg_controls_values[cfg_controls_setting_difficulty])) {
            cfg_controls_values[cfg_controls_setting_opponent] = 1;
        }
    }

    void poll();

    unsigned actions(unsigned char player)
    {
        if (!playing()) {
            return expedition::LocalPads::actions(player);
        }
        return (player == 1 ? first_ : player == 2 ? second_ : 0) & LINK_ACTIONS;
    }
    /* The loop uses the key only for the sound switch, redraws and quitting: those stay local. */
    int key()
    {
        if (!playing()) {
            return key_;
        }
        return key_ == RETRO_REDRAW || key_ == RETRO_SOUND_MUTE_KEY || key_ == 'V' ? key_ : 0;
    }
    bool quit()
    {
        return playing() ? quit_ : expedition::LocalPads::quit();
    }

    void end()
    {
        link_.end();
    }

#ifdef CSLINK_TEST_ROLE
    void log();
#endif

  private:
    bool playing() const
    {
        return link_.active() && bout_->ending() == expedition::PLAYING;
    }
    unsigned hash() const;

    cms::Link link_;
    kiln::Bout *bout_;
    unsigned first_, second_;
    int key_;
    bool quit_;
#ifdef CSLINK_TEST_ROLE
    unsigned ticks_;
#endif
};

unsigned LinkedPads::hash() const
{
    unsigned h = bout_->started() ? 1 : 0;
    int i;
    for (i = 0; i < 2; ++i) {
        const kiln::Fighter &fighter = bout_->fighter(i);
        h = cms::Link::hash(h, (unsigned char)fighter.x);
        h = cms::Link::hash(h, (unsigned char)fighter.hp);
        h = cms::Link::hash(h, (unsigned char)fighter.rounds);
        h = cms::Link::hash(h, (unsigned char)fighter.state);
        h = cms::Link::hash(h, (unsigned char)fighter.frame);
    }
    return h;
}

void LinkedPads::poll()
{
    unsigned mine, theirs;
    int key;
    expedition::LocalPads::poll();
    key = expedition::LocalPads::key();
    key_ = key;
    if (!playing()) {
#ifdef CSLINK_TEST_ROLE
        if (bout_->ending() != expedition::PLAYING) {
            key_ = RETRO_QUIT;
        }
#endif
        return;
    }
    bout_->set_two_players();
    mine = (expedition::LocalPads::actions(1) | expedition::LocalPads::actions(2)) & LINK_ACTIONS;
    if (expedition::LocalPads::quit()) {
        mine |= LINK_QUIT;
    }
#ifdef CSLINK_TEST_ROLE
    ++ticks_;
    mine = 0;
    if (ticks_ == 3) {
        mine = 1U << cfg_controls_action_act;
    } else if (ticks_ % 7 == 0) {
        mine = link_.host() ? (1U << cfg_controls_action_right) : (1U << cfg_controls_action_left);
    } else if (ticks_ % 31 == (link_.host() ? 0u : 5u)) {
        mine = link_.host() ? (1U << cfg_controls_action_kick) : (1U << cfg_controls_action_act);
    }
    if (ticks_ > 2000) {
        mine = LINK_QUIT;
    }
#endif
    if (!link_.exchange(mine, hash(), theirs)) {
        link_.report();
        quit_ = true;
        return;
    }
    first_ = link_.host() ? mine : theirs;
    second_ = link_.host() ? theirs : mine;
    quit_ = ((mine | theirs) & LINK_QUIT) != 0;
}

#ifdef CSLINK_TEST_ROLE
void LinkedPads::log()
{
    static cms::LinkLog log;
    log.clear();
    log.number("kiln ", (unsigned)bout_->fighter(0).rounds);
    log.number(":", (unsigned)bout_->fighter(1).rounds);
    log.number(" hp ", (unsigned)bout_->fighter(0).hp);
    log.number(" ", (unsigned)bout_->fighter(1).hp);
    log.number(" x ", (unsigned)bout_->fighter(0).x);
    log.number(" ", (unsigned)bout_->fighter(1).x);
    log.number(" ticks=", bout_->ticks());
    log.number(" hash=", hash());
    log.number(" link=", (unsigned)link_.state());
    log.number(" errors=", link_.errors());
    log.write();
}
#endif

/* Static memory: too large for the stack of the small targets. */
kiln::Bout bout;

} // namespace

int main()
{
    LinkedPads pads; /* small; a global one would need a constructor run before main */
    cms::LinkScreen screen;
    int result;
    pads.set(screen, bout);
    result = expedition::run(bout, "Kiln Circuit", kiln::draw, pads);
#ifdef CSLINK_TEST_ROLE
    pads.log();
#endif
    pads.end();
    return result;
}
