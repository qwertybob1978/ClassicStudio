/* Kiln Circuit: the program. The rules are in bout.cpp and the drawing in view.cpp. */
#include "view.hpp"

/* V mutes: M chooses the mode here. */
#define RETRO_SOUND_MUTE_KEY 'v'
#include "program.hpp"

namespace
{

/* Static memory: too large for the stack of the small targets. */
kiln::Bout bout;

} // namespace

int main()
{
    return expedition::run(bout, "Kiln Circuit", kiln::draw);
}
