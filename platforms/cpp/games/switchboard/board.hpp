#ifndef CMS_CPP_SWITCHBOARD_HPP
#define CMS_CPP_SWITCHBOARD_HPP

/* Switchboard, the rules and the cursor: turn off a 4 x 4 board by toggling a lamp and its
 * neighbours. The start comes from puzzle_level.h. No constructor: call restart() first. */

namespace switchboard
{

const int SIZE = 4;

class Board
{
  public:
    /** The scrambled board, the cursor at the top left. */
    void restart();
    /** Moves the cursor, staying on the board. */
    void move_cursor(int dx, int dy);
    /** Puts the cursor on a lamp. */
    void point(int x, int y);
    /** Toggles under the cursor. True when this move solved the puzzle. */
    bool toggle();

    bool lit(int x, int y) const
    {
        return (lights_ & (1u << (y * SIZE + x))) != 0;
    }
    bool solved() const
    {
        return lights_ == 0;
    }
    int x() const
    {
        return x_;
    }
    int y() const
    {
        return y_;
    }

  private:
    void flip(int x, int y);
    void press(int x, int y);

    unsigned int lights_;
    unsigned char x_;
    unsigned char y_;
};

} // namespace switchboard

#endif
