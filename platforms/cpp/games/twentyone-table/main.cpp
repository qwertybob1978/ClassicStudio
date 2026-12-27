/* Twenty-One Table: the program. The rules are in blackjack.cpp, the keys in session.cpp and the
 * drawing in view.cpp; this file joins them and makes the sounds. */
#include "view.hpp"
#include "session.hpp"
#if RETRO_GRAPHICS
#include "game_sound.h"
#else
#define retro_sfx(id) ((void)0)
#define retro_music(on) ((void)0)
#endif

namespace
{

class Program : public blackjack::Stage
{
  public:
    bool open()
    {
        return view_.open("Twenty-One Table");
    }
    virtual void clear()
    {
        view_.clear();
    }
    virtual void show_menu()
    {
        view_.menu();
        present();
    }
    virtual void show_table(const blackjack::Table &table)
    {
        view_.table(table);
        present();
    }
    virtual void sound(blackjack::Sound which);

  private:
    /* Here and not in the view: retro_sound.h advances the tune with every presented frame. */
    static void present()
    {
#if RETRO_GRAPHICS
        retro_gfx_present();
#endif
    }

    blackjack::View view_;
};

void Program::sound(blackjack::Sound which)
{
#if RETRO_GRAPHICS
    switch (which) {
        case blackjack::DEAL_SOUND:
            retro_sfx(SFX_DEAL);
            break;
        case blackjack::CHIP_SOUND:
            retro_sfx(SFX_CHIP);
            break;
        case blackjack::PUSH_SOUND:
            retro_sfx(SFX_PUSH);
            break;
        case blackjack::BUST_SOUND:
            retro_sfx(SFX_BUST);
            break;
        case blackjack::LOSE_SOUND:
            retro_sfx(SFX_LOSE);
            break;
        case blackjack::WIN_SOUND:
            retro_sfx(SFX_JINGLE_WIN);
            break;
        case blackjack::NATURAL_SOUND:
            retro_sfx(SFX_JINGLE_NATURAL);
            break;
        case blackjack::GOAL_SOUND:
            retro_sfx(SFX_JINGLE_GOAL);
            break;
        case blackjack::BROKE_SOUND:
            retro_sfx(SFX_JINGLE_BROKE);
            break;
        case blackjack::DOUBLE_SOUND:
        case blackjack::NATURAL_SHOWN:
            break;
    }
#else
    /* The text edition beeps for a double down, and at every key while a natural is shown. */
    if (which == blackjack::DOUBLE_SOUND || which == blackjack::NATURAL_SHOWN) {
        retro_beep();
    }
#endif
}

/* Static memory: too large for the stack of the small targets. */
blackjack::Session session;

} // namespace

int main()
{
    Program program; /* small; a global one would need a constructor run before main */
    bool running = true;
    if (!program.open()) {
        return 1;
    }
    session.reset(program);
    retro_music(1);
    while (running) {
        int key = retro_poll_key();
        if (!key) {
            session.idle();
            retro_wait_frame();
            continue;
        }
        running = session.key(key);
    }
    retro_close();
    return 0;
}
