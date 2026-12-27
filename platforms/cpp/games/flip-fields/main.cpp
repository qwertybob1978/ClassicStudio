/* Flip Fields: the program. The rules are in flip.cpp, the keys in session.cpp and the drawing in
 * view.cpp; this file joins them and makes the sounds. */
#include "view.hpp"
#if RETRO_GRAPHICS
#include "game_sound.h"
#else
#define retro_sfx(id) ((void)0)
#define retro_music(on) ((void)0)
#endif

namespace
{

class Program : public flip::Stage
{
  public:
    bool open()
    {
        return view_.open("Flip Fields");
    }
    virtual void clear()
    {
        view_.clear();
    }
    virtual void show_menu(const flip::Session &session)
    {
        view_.menu(session);
        present();
    }
    virtual void show_game(const flip::Session &session)
    {
        view_.game(session);
        present();
    }
    virtual void sound(flip::Sound which);

  private:
    /* Here and not in the view: retro_sound.h advances the tune with every presented frame. */
    static void present()
    {
#if RETRO_GRAPHICS
        retro_gfx_present();
#endif
    }

    flip::View view_;
};

void Program::sound(flip::Sound which)
{
#if RETRO_GRAPHICS
    switch (which) {
        case flip::PLACE_SOUND:
            retro_sfx(SFX_PLACE);
            break;
        case flip::ILLEGAL_SOUND:
            retro_sfx(SFX_ILLEGAL);
            break;
        case flip::FLIP_SOUND:
            retro_sfx(SFX_FLIP);
            break;
        case flip::PASS_SOUND:
            retro_sfx(SFX_PASS);
            break;
        case flip::WIN_SOUND:
            retro_sfx(SFX_JINGLE_WIN);
            break;
        case flip::LOSE_SOUND:
            retro_sfx(SFX_JINGLE_LOSE);
            break;
        case flip::DRAW_SOUND:
            retro_sfx(SFX_JINGLE_DRAW);
            break;
    }
#else
    /* The text edition only beeps, when the game ends. */
    if (which == flip::WIN_SOUND || which == flip::LOSE_SOUND || which == flip::DRAW_SOUND) {
        retro_beep();
    }
#endif
}

/* Static memory: too large for the stack of the small targets. */
flip::Session session;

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
            retro_wait_frame();
            continue;
        }
        running = session.key(key);
    }
    retro_close();
    return 0;
}
