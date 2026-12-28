/* Flip Fields: the program. The rules are in flip.cpp, the keys in session.cpp, the drawing in
 * view.cpp and the screen and sounds in program.hpp; this file joins them. */
#include "program.hpp"

namespace
{

/* Static memory: too large for the stack of the small targets. */
flip::Session session;

} // namespace

int main()
{
    flip::Program program; /* small; a global one would need a constructor run before main */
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
