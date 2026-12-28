#ifndef CMS_CPP_FLIP_SESSION_HPP
#define CMS_CPP_FLIP_SESSION_HPP

/* The menu, the cursor, the messages and the keys of Flip Fields. The screen and the sound are
 * behind the Stage interface, so that the tests need neither. */

#include "flip.hpp"

namespace flip
{

class Session;

enum Sound {
    PLACE_SOUND,
    ILLEGAL_SOUND,
    FLIP_SOUND,
    PASS_SOUND,
    WIN_SOUND,
    LOSE_SOUND,
    DRAW_SOUND
};

/** What the session needs from the program around it. */
class Stage
{
  public:
    virtual void clear() = 0;
    virtual void show_menu(const Session &session) = 0;
    virtual void show_game(const Session &session) = 0;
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
    /** One key. False when the player quits. */
    bool key(int key);

    const Game &game() const
    {
        return game_;
    }
    int cursor() const
    {
        return cursor_;
    }
    bool hints() const
    {
        return hints_ != 0;
    }
    /** The two-machine edition takes the host's setting. */
    void set_hints(bool on)
    {
        hints_ = (unsigned char)on;
    }
    bool menu_open() const
    {
        return menu_open_ != 0;
    }
    int start_position() const
    {
        return start_;
    }
    const char *notice() const
    {
        return notice_;
    }

  private:
    void begin(int players, int level);
    void menu_key(int key);
    void computer_turns();
    void move_cursor(int dx, int dy);

    Stage *stage_;
    Game game_;
    Computer computer_;
    const char *notice_;
    unsigned char level_;
    unsigned char start_;
    unsigned char cursor_;
    unsigned char hints_;
    unsigned char menu_open_;
};

} // namespace flip

#endif
