#ifndef CMS_CPP_BLACKJACK_SESSION_HPP
#define CMS_CPP_BLACKJACK_SESSION_HPP

/* The menu and the keys of Twenty-One Table. The screen and the sound are behind the Stage
 * interface, so that the tests need neither. */

#include "blackjack.hpp"

namespace blackjack
{

enum Sound {
    DEAL_SOUND,
    CHIP_SOUND,
    PUSH_SOUND,
    BUST_SOUND,
    LOSE_SOUND,
    WIN_SOUND,
    NATURAL_SOUND,
    GOAL_SOUND,
    BROKE_SOUND,
    DOUBLE_SOUND, /* a double down was taken: the text edition beeps */
    NATURAL_SHOWN /* a key, with a natural on the table: the text edition beeps */
};

class Stage
{
  public:
    virtual void clear() = 0;
    virtual void show_menu() = 0;
    virtual void show_table(const Table &table) = 0;
    virtual void sound(Sound which) = 0;

  protected:
    ~Stage()
    {
    }
};

class Session
{
  public:
    /** Opens the menu. */
    void reset(Stage &stage);
    /** A frame in which no key came; it seeds the shuffle while the menu is open. */
    void idle()
    {
        if (menu_open_) {
            ++idle_frames_;
        }
    }
    /** One key. False when the player quits. */
    bool key(int key);
    const Table &table() const
    {
        return table_;
    }

  private:
    void play(int key);
    void announce(Phase phase_before, int hand_before, long bet_before);

    Stage *stage_;
    Table table_;
    unsigned long idle_frames_;
    unsigned char menu_open_;
};

} // namespace blackjack

#endif
