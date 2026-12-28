// The text terminal of the word processor: the VT52 console of TOS on the Atari ST, or ANSI/VT100 (the PC test).
#ifndef CMS_WP_TERMINAL_HPP
#define CMS_WP_TERMINAL_HPP

#include "wp_config.h" // WP_TERM_VT52

namespace wordprocessor
{

class Terminal
{
  public:
    enum { COLS = 80 };
    // Attribute bits: 1 bold, 2 italic, 4 underline, 8 reverse. TOS has reverse video only.
    enum { PLAIN = 0, REVERSE = 8 };

    // No constructor: open() before the first use, close() at the end.
    void open();
    void close();

    void put(char c);
    void print(const char *text);
    void number(unsigned int n);
    void goto_xy(unsigned int x, unsigned int y);
    void clear_eol();
    void clear_screen();
    void set_attr(unsigned char attr);
    void reset_attr();
    // A key; the cursor keys arrive as the WordStar control keys.
    int read_key();

  private:
#ifndef WP_TERM_VT52
    void escape(const char *text);
#endif

    unsigned char attr_now_;
#ifdef WP_TERM_VT52
    short rez_, paper_, ink_;
#endif
};

} // namespace wordprocessor

#endif
