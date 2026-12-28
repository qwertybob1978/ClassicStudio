// The WordStar-style editor of wp_cpm_main.c as classes. The document (editing, wrapping, searching, styles and the
// file format) is wp_core.c, which stays C.
#ifndef CMS_WP_EDITOR_HPP
#define CMS_WP_EDITOR_HPP

extern "C" {
#include "wp_config.h"
#include "wp_core.h"
}

#include "terminal.hpp"

namespace wordprocessor
{

// One object, in static memory: no constructor, run() sets it up.
class Editor
{
  public:
    void run();

  private:
    enum { TEXT_TOP = 3, TEXT_ROWS = 20, WIDTH = Terminal::COLS - 2, STATUS_ROW = 23 };

    // Layout.
    unsigned int content_end(unsigned int start, unsigned int next) const;
    unsigned int row_pad(unsigned int start, unsigned int end) const;
    unsigned int cursor_row(unsigned int *col) const;
    // Drawing.
    void button(const char *label, bool on);
    void draw_chrome();
    void draw_text();
    void draw_status();
    void place_cursor();
    void redraw();
    void show_help();
    // Prompts.
    bool ask(const char *label, char *out, unsigned int max);
    bool confirm(const char *label);
    void say(const char *text);
    // Commands.
    void save();
    void open();
    void find(bool again);
    void replace();
    void copy_block(bool remove);
    void delete_line();
    void page(bool down);
    int second_key();
    bool file_command();
    void quick_command();
    void style_command();
    void align_command();
    bool handle_key(int key); // false to leave the program

    Terminal term_;
    wp_doc doc_;
    char text_[WP_CAPACITY];
    unsigned char styles_[WP_CAPACITY];
    unsigned int top_row_;
    char file_name_[40];
    char find_text_[32];
    char with_text_[32];
    char message_[40];
    bool block_on_;
    unsigned int block_begin_;
    char clip_[320];
};

} // namespace wordprocessor

#endif
