#include <stdio.h>
#include <stdlib.h>

#include "terminal.hpp"

#ifdef WP_TERM_VT52
#include <mint/osbind.h>
#endif

namespace wordprocessor
{

void Terminal::open()
{
#ifdef WP_TERM_VT52
    // 80 columns: medium resolution on a colour monitor; the text cursor on, no line wrap.
    rez_ = static_cast<short>(Getrez());
    paper_ = ink_ = 0;
    if (rez_ == 0) {
        // Medium resolution writes text in colour 3, which the low resolution palette has in yellow.
        Setscreen(reinterpret_cast<void *>(-1L), reinterpret_cast<void *>(-1L), 1);
        paper_ = static_cast<short>(Setcolor(0, -1));
        ink_ = static_cast<short>(Setcolor(3, -1));
        Setcolor(0, 0x777);
        Setcolor(3, 0x000);
    }
    put(27);
    put('w');
    Cursconf(1, 0);
#endif
    clear_screen();
}

void Terminal::close()
{
    reset_attr();
    clear_screen();
#ifdef WP_TERM_VT52
    if (rez_ == 0) {
        Setcolor(0, paper_);
        Setcolor(3, ink_);
        Setscreen(reinterpret_cast<void *>(-1L), reinterpret_cast<void *>(-1L), 0);
    }
#endif
    print("Bye.\r\n");
}

void Terminal::put(char c)
{
#ifdef WP_TERM_VT52
    Cconout(static_cast<unsigned char>(c));
#else
    putchar(c);
#endif
}

void Terminal::print(const char *text)
{
    while (*text) put(*text++);
}

void Terminal::number(unsigned int n)
{
    char digits[11];
    int count = 0;
    do {
        digits[count++] = static_cast<char>('0' + n % 10);
        n /= 10;
    } while (n > 0);
    while (count > 0) put(digits[--count]);
}

#ifdef WP_TERM_VT52

void Terminal::goto_xy(unsigned int x, unsigned int y)
{
    put(27);
    put('Y');
    put(static_cast<char>(y + 32));
    put(static_cast<char>(x + 32));
}

void Terminal::clear_eol()
{
    put(27);
    put('K');
}

void Terminal::clear_screen()
{
    put(27);
    put('E');
}

void Terminal::set_attr(unsigned char attr)
{
    if (attr == attr_now_) return;
    put(27);
    put((attr & REVERSE) ? 'p' : 'q');
    attr_now_ = attr;
}

#else

void Terminal::escape(const char *text)
{
    put(27);
    put('[');
    print(text);
}

void Terminal::goto_xy(unsigned int x, unsigned int y)
{
    put(27);
    put('[');
    number(y + 1);
    put(';');
    number(x + 1);
    put('H');
}

void Terminal::clear_eol()
{
    escape("K");
}

void Terminal::clear_screen()
{
    escape("2J");
    escape("H");
}

void Terminal::set_attr(unsigned char attr)
{
    if (attr == attr_now_) return;
    escape("0m");
    if (attr & 1) escape("1m");
    if (attr & 2) escape("3m");
    if (attr & 4) escape("4m");
    if (attr & REVERSE) escape("7m");
    attr_now_ = attr;
}

#endif

void Terminal::reset_attr()
{
    attr_now_ = 255;
    set_attr(PLAIN);
}

int Terminal::read_key()
{
#if defined(WP_HOST)
    const int c = getchar();
    if (c == EOF) exit(0);
    return c;
#elif defined(WP_TERM_VT52)
    // Keys through the BIOS, so that Ctrl-C and Ctrl-S reach the editor.
    const long key = Bconin(2);
    switch (static_cast<int>((key >> 16) & 0xFF)) {
    case 0x48: return 5;
    case 0x50: return 24;
    case 0x4B: return 19;
    case 0x4D: return 4;
    default: return static_cast<int>(key & 0xFF);
    }
#else
    return getchar();
#endif
}

} // namespace wordprocessor
