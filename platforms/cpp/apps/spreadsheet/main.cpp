// The text-mode spreadsheet, C++ edition (Atari ST, Acorn).
#include "sheet_screen.hpp"

int main()
{
    static spreadsheet::SheetScreen screen;

    screen.run();
    return 0;
}
