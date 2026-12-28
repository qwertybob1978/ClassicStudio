// Chapter 8: inheritance, is-a and has-a.
#include "cpptest.hpp"

namespace
{

class Position
{
  public:
    Position(int x, int y) : x_(x), y_(y)
    {
    }
    int x() const
    {
        return x_;
    }
    int y() const
    {
        return y_;
    }
    void move(int dx, int dy)
    {
        x_ += dx;
        y_ += dy;
    }

  private:
    int x_;
    int y_;
};

// A Sprite has a position (a member) ...
class Sprite
{
  public:
    Sprite(int x, int y) : position_(x, y)
    {
    }
    Position &position()
    {
        return position_;
    }

  private:
    Position position_;
};

// ... and a Ghost is a sprite (inheritance).
class Ghost : public Sprite
{
  public:
    Ghost(int x, int y) : Sprite(x, y), scared_(false)
    {
    }
    void scare()
    {
        scared_ = true;
    }
    int points() const
    {
        return scared_ ? 200 : 0;
    }

  private:
    bool scared_;
};

void nudge(Sprite &sprite)
{
    sprite.position().move(1, 0);
}

void a_ghost_is_a_sprite()
{
    Ghost ghost(3, 4);
    nudge(ghost);
    CHECK_EQ(ghost.position().x(), 4);
    CHECK_EQ(ghost.points(), 0); // class of input: not scared
    ghost.scare();
    CHECK_EQ(ghost.points(), 200); // class of input: scared
    CHECK(sizeof(Ghost) >= sizeof(Sprite));
}

} // namespace

int main()
{
    a_ghost_is_a_sprite();
    return cpptest::report();
}
