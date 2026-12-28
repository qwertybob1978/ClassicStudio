/* Pong Duel: the program. The rules are in match.cpp, the drawing in view.cpp and the screen, the
 * sounds and the loop in program.hpp; the key bindings, the joysticks and the options screen are
 * the C library retro_input.h. */
#include "program.hpp"

namespace
{

/* Static memory: the programs of the small targets have little stack. */
pong::Match match;

} // namespace

int main()
{
    pong::Pads pads; /* small; a global one would need a constructor run before main */
    return pong::run(match, pads);
}
