#ifndef CMS_CPP_FLIP_PROGRAM_HPP
#define CMS_CPP_FLIP_PROGRAM_HPP

/* The screen and the sounds of Flip Fields, for the file with main() only: the sounds of
 * game_sound.h advance with each frame it presents. */

#include "view.hpp"
#if RETRO_GRAPHICS
#include "game_sound.h"
#else
#define retro_sfx(id) ((void)0)
#define retro_music(on) ((void)0)
#endif

namespace flip
{

class Program : public Stage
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
    virtual void show_menu(const Session &session)
    {
        view_.menu(session);
        present();
    }
    virtual void show_game(const Session &session)
    {
        view_.game(session);
        present();
    }
    virtual void sound(Sound which);
    /** A line beside the title, shown at once: which side this machine plays. */
    void note(const char *text)
    {
        view_.note(text);
        present();
    }

  private:
    /* Here and not in the view: retro_sound.h advances the tune with every presented frame. */
    static void present()
    {
#if RETRO_GRAPHICS
        retro_gfx_present();
#endif
    }

    View view_;
};

inline void Program::sound(Sound which)
{
#if RETRO_GRAPHICS
    switch (which) {
        case PLACE_SOUND:
            retro_sfx(SFX_PLACE);
            break;
        case ILLEGAL_SOUND:
            retro_sfx(SFX_ILLEGAL);
            break;
        case FLIP_SOUND:
            retro_sfx(SFX_FLIP);
            break;
        case PASS_SOUND:
            retro_sfx(SFX_PASS);
            break;
        case WIN_SOUND:
            retro_sfx(SFX_JINGLE_WIN);
            break;
        case LOSE_SOUND:
            retro_sfx(SFX_JINGLE_LOSE);
            break;
        case DRAW_SOUND:
            retro_sfx(SFX_JINGLE_DRAW);
            break;
    }
#else
    /* The text edition only beeps, when the game ends. */
    if (which == WIN_SOUND || which == LOSE_SOUND || which == DRAW_SOUND) {
        retro_beep();
    }
#endif
}

} // namespace flip

#endif
