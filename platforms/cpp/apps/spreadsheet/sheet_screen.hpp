// The text-mode spreadsheet's user interface: the C++ edition of ss_text.c. The numbers, formulas and files are the
// portable engine in sheet.c and the machine is behind ss_term.h; both stay C.
#ifndef CMS_SHEET_SCREEN_HPP
#define CMS_SHEET_SCREEN_HPP

extern "C" {
#include "sheet.h"
#include "ss_term.h"
}

namespace spreadsheet
{

// One object, in static memory: no constructor, run() sets it up.
class SheetScreen
{
  public:
    void run();

  private:
    enum { MAXW = 82 };

    struct Range {
        int c0, r0, c1, r1;
    };

    // Layout.
    void compute_layout();
    void fix_scroll();
    // Drawing.
    void draw_cell(int c, int r, int x, int y, bool inverse) const;
    void draw_formula_bar(const char *editing) const;
    void draw_grid();
    void draw_chrome() const;
    void draw_status() const;
    void draw_all();
    void draw_bars(const Range &range) const;
    // Input.
    void prompt(const char *text) const;
    bool ask(const char *question, char *buf, int size) const;
    void move_to(int c, int r);
    void commit(const char *buf);
    void edit_cell(int first);
    // Commands.
    void save();
    void load();
    void format();
    void width();
    void go_to();
    void replicate();
    void chart();
    void clear_all();
    bool slash_menu();
    void seed_example() const;

    void say(const char *text);
    const char *narrow(const char *wide, const char *small) const
    {
        return width_ >= 38 ? wide : small;
    }
    void home()
    {
        cur_c_ = cur_r_ = left_c_ = top_r_ = 0;
    }

    int width_, height_;
    int cur_c_, cur_r_;   // the selected cell
    int left_c_, top_r_;  // first visible column and row
    int number_width_;    // of the row-number column
    int visible_cols_, visible_rows_;
    Range chart_;
    bool have_chart_;
    char message_[MAXW + 1];
    char filename_[24];
};

} // namespace spreadsheet

#endif
