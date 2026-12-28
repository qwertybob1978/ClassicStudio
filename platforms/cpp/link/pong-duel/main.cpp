/* Pong Duel on two machines: each player has a bat on their own screen; the two run the same game
 * in lockstep. The game is that of one machine; this file puts the link between it and the input.
 */
#include "program.hpp"
#include "cms_link.hpp"

namespace
{

const int GAME_ID = 1;
const unsigned LINK_QUIT = 0x8000u;
const unsigned LINK_PAUSE = 0x4000u;
const unsigned LINK_ACTIONS = 0x3FFFu;

class LinkedPads : public pong::Pads
{
  public:
    void set(cms::LinkScreen &screen, const pong::Match &match)
    {
        link_.set(screen, GAME_ID, 1);
        match_ = &match;
        first_ = second_ = 0;
        key_ = 0;
        quit_ = pause_ = false;
#ifdef CSLINK_TEST_ROLE
        ticks_ = 0;
#endif
    }

    /* The settings load before the first frame: connect here, and let the host's settings count on
     * both sides. */
    virtual void load()
    {
#ifndef CSLINK_TEST_ROLE
        pong::Pads::load();
#else
        retro_options_defaults(&cfg_options);
#endif
        if (link_.lobby((unsigned char)(cfg_options_values[cfg_options_setting_speed] |
                                        (cfg_options_values[cfg_options_setting_points] << 3)))) {
            cfg_options_values[cfg_options_setting_two_players] = 1;
            cfg_options_values[cfg_options_setting_speed] = (unsigned short)(link_.options() & 7);
            cfg_options_values[cfg_options_setting_points] = (unsigned short)(link_.options() >> 3);
        }
    }

    virtual void poll(const pong::Match &match);

    virtual unsigned actions(unsigned char player)
    {
        if (!playing()) {
            return pong::Pads::actions(player);
        }
        return (player == 1 ? first_ : player == 2 ? second_ : 0) & LINK_ACTIONS;
    }
    virtual int key()
    {
        return key_;
    }
    virtual bool quit()
    {
        return playing() ? quit_ : pong::Pads::quit();
    }
    virtual bool pause()
    {
        return playing() ? pause_ : pong::Pads::pause();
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
        return link_.active() && match_->ending() == pong::PLAYING;
    }
    unsigned hash() const;

    cms::Link link_;
    const pong::Match *match_;
    unsigned first_, second_;
    int key_;
    bool quit_, pause_;
#ifdef CSLINK_TEST_ROLE
    unsigned ticks_;
#endif
};

unsigned LinkedPads::hash() const
{
    unsigned h = 0;
    h = cms::Link::hash(h, (unsigned char)match_->ball_x());
    h = cms::Link::hash(h, (unsigned char)match_->ball_y());
    h = cms::Link::hash(h, (unsigned char)match_->horizontal_speed());
    h = cms::Link::hash(h, (unsigned char)match_->vertical_speed());
    h = cms::Link::hash(h, (unsigned char)match_->bat(0));
    h = cms::Link::hash(h, (unsigned char)match_->bat(1));
    h = cms::Link::hash(h, (unsigned char)match_->points(0));
    h = cms::Link::hash(h, (unsigned char)match_->points(1));
    return h;
}

void LinkedPads::poll(const pong::Match &match)
{
    unsigned mine, theirs;
    int key;
    pong::Pads::poll(match);
    key = pong::Pads::key();
    key_ = key;
    if (!playing()) {
#ifdef CSLINK_TEST_ROLE
        if (match.ending() != pong::PLAYING) {
            key_ = pong::QUIT_KEY;
        }
#endif
        return;
    }
    mine = (pong::Pads::actions(1) | pong::Pads::actions(2)) & LINK_ACTIONS;
    if (pong::Pads::quit() || key == pong::QUIT_KEY) {
        mine |= LINK_QUIT;
    }
    if (pong::Pads::pause()) {
        mine |= LINK_PAUSE;
    }
#ifdef CSLINK_TEST_ROLE
    /* Each test machine moves its own bat by a fixed pattern, so both see two moving bats. */
    ++ticks_;
    mine = (ticks_ / (link_.host() ? 9 : 13)) & 1 ? (1U << cfg_options_action_up)
                                                  : (1U << cfg_options_action_down);
#endif
    if (!link_.exchange(mine, hash(), theirs)) {
        link_.report();
        quit_ = true;
        key_ = pong::QUIT_KEY;
        return;
    }
    first_ = link_.host() ? mine : theirs;
    second_ = link_.host() ? theirs : mine;
    quit_ = ((mine | theirs) & LINK_QUIT) != 0;
    pause_ = ((mine | theirs) & LINK_PAUSE) != 0;
    if (quit_) {
        key_ = pong::QUIT_KEY;
    } else if (pause_) {
        key_ = 'P';
    } else if (key == pong::OPTIONS_KEY || key == 'P' || key == pong::QUIT_KEY || key == 27) {
        key_ = 0;
    }
}

#ifdef CSLINK_TEST_ROLE
void LinkedPads::log()
{
    static cms::LinkLog log;
    log.clear();
    log.number("pong ", match_->points(0));
    log.number(":", match_->points(1));
    log.number(" volleys=", match_->volleys());
    log.number(" ticks=", match_->ticks());
    log.number(" hash=", hash());
    log.number(" link=", link_.state());
    log.number(" errors=", link_.errors());
    log.write();
}
#endif

/* Static memory: the programs of the small targets have little stack. */
pong::Match match;

} // namespace

int main()
{
    LinkedPads pads; /* small; a global one would need a constructor run before main */
    cms::LinkScreen screen;
    int result;
    pads.set(screen, match);
    result = pong::run(match, pads);
#ifdef CSLINK_TEST_ROLE
    pads.log();
#endif
    pads.end();
    return result;
}
