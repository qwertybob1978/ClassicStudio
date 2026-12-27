/* Floodplain Signals: the program. The rules are in campaign.cpp and the drawing in view.cpp. */
#include "view.hpp"

#include "program.hpp"

namespace
{

/* Static memory: too large for the stack of the small targets. */
floodplain::Campaign campaign;

} // namespace

int main()
{
    return expedition::run(campaign, "Floodplain Signals", floodplain::draw);
}
