/* Bellroot Caravan: the program. The rules are in caravan.cpp and the drawing in view.cpp. */
#include "view.hpp"

#include "program.hpp"

namespace
{

/* Static memory: too large for the stack of the small targets. */
bellroot::Caravan caravan;

} // namespace

int main()
{
    return expedition::run(caravan, "Bellroot Caravan", bellroot::draw);
}
