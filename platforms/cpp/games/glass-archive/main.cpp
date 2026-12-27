/* Glass Archive: the program. The rules are in heist.cpp and the drawing in view.cpp. */
#include "view.hpp"

#include "program.hpp"

namespace
{

/* Static memory: too large for the stack of the small targets. */
glass::Heist heist;

} // namespace

int main()
{
    return expedition::run(heist, "Glass Archive", glass::draw);
}
