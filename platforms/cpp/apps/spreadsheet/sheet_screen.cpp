#include <string.h>

#include "sheet_screen.hpp"

#include "ss_config.h"
#ifdef SS_SELFTEST
extern "C" {
#include "ss_selftest.h"
}
#endif

namespace spreadsheet
{

namespace
{

bool printable(int key)
{
    return (key >= ' ' && key < 0x80) || (key >= 0xA0 && key < 0x100);
}

void spaces(char *buf, int n)
{
    for (int i = 0; i < n; i++) buf[i] = ' ';
    buf[n] = 0;
}

// Pads or cuts text to exactly n characters.
void fit(char *out, const char *text, int n)
{
    const int length = static_cast<int>(strlen(text));
    for (int i = 0; i < n; i++) out[i] = i < length ? text[i] : ' ';
    out[n] = 0;
}

void put_int(char *out, int value)
{
    char digits[8];
    int n = 0;
    if (value < 0) {
        *out++ = '-';
        value = -value;
    }
    do {
        digits[n++] = static_cast<char>('0' + value % 10);
        value /= 10;
    } while (value != 0);
    while (n > 0) *out++ = digits[--n];
    *out = 0;
}

int to_int(const char *text)
{
    int value = 0;
    while (*text >= '0' && *text <= '9') value = value * 10 + (*text++ - '0');
    return value;
}

void swap(int &a, int &b)
{
    const int t = a;
    a = b;
    b = t;
}

bool parse_range(const char *text, int &c0, int &r0, int &c1, int &r1)
{
    char first[12];
    const char *colon = strchr(text, ':');
    if (colon == 0) {
        if (!ss_parse_ref(text, &c0, &r0)) return false;
        c1 = c0;
        r1 = r0;
        return true;
    }
    if (colon - text > 8) return false;
    memcpy(first, text, static_cast<size_t>(colon - text));
    first[colon - text] = 0;
    if (!ss_parse_ref(first, &c0, &r0) || !ss_parse_ref(colon + 1, &c1, &r1)) return false;
    if (c1 < c0) swap(c0, c1);
    if (r1 < r0) swap(r0, r1);
    return true;
}

bool holds_number(int c, int r)
{
    return ss_kind(c, r) != SS_TEXT && ss_kind(c, r) != SS_EMPTY;
}

} // namespace

void SheetScreen::say(const char *text)
{
    strncpy(message_, text, MAXW);
    message_[MAXW] = 0;
}

void SheetScreen::compute_layout()
{
    int x = number_width_;
    visible_cols_ = 0;
    for (int c = left_c_; c < SS_COLS; c++) {
        const int w = ss_col_width(c);
        if (x + w > width_) break;
        x += w;
        visible_cols_++;
    }
    if (visible_cols_ == 0) visible_cols_ = 1;
    visible_rows_ = height_ - 6;
}

void SheetScreen::fix_scroll()
{
    compute_layout();
    if (cur_c_ < left_c_) left_c_ = cur_c_;
    if (cur_r_ < top_r_) top_r_ = cur_r_;
    if (cur_r_ >= top_r_ + visible_rows_) top_r_ = cur_r_ - visible_rows_ + 1;
    compute_layout();
    while (cur_c_ >= left_c_ + visible_cols_) {
        left_c_++;
        compute_layout();
    }
}

void SheetScreen::draw_cell(int c, int r, int x, int y, bool inverse) const
{
    char text[44], line[44];
    const int w = ss_col_width(c);
    const int right = ss_display(c, r, text, w);
    const int length = static_cast<int>(strlen(text));
    const int pad = w - length;
    if (right) {
        spaces(line, pad);
        strcpy(line + pad, text);
    } else {
        strcpy(line, text);
        spaces(line + length, pad);
    }
    term_at(x, y, line, inverse ? 1 : 0);
}

void SheetScreen::draw_formula_bar(const char *editing) const
{
    char name[8], line[MAXW + 1], body[SS_MAX_INPUT + 2], padded[MAXW + 1];
    ss_cell_name(cur_c_, cur_r_, name);
    if (editing != 0) {
        strncpy(body, editing, SS_MAX_INPUT + 1);
        body[SS_MAX_INPUT + 1] = 0;
    } else {
        ss_source(cur_c_, cur_r_, body, sizeof(body));
    }
    strcpy(line, name);
    strcat(line, ": ");
    strncat(line, body, static_cast<size_t>(width_ - static_cast<int>(strlen(line)) - 1));
    if (editing != 0 && static_cast<int>(strlen(line)) < width_ - 1) strcat(line, "_");
    fit(padded, line, width_);
    term_at(0, 2, padded, 0);
}

void SheetScreen::draw_grid()
{
    char head[MAXW + 1], number[8];
    int c, x;
    compute_layout();
    spaces(head, number_width_);
    term_at(0, 3, head, 1);
    x = number_width_;
    for (c = left_c_; c < left_c_ + visible_cols_; c++) {
        const int w = ss_col_width(c);
        char label[44];
        spaces(label, w);
        label[w / 2] = static_cast<char>('A' + c);
        term_at(x, 3, label, 1);
        x += w;
    }
    if (x < width_) {
        spaces(head, width_ - x);
        term_at(x, 3, head, 1);
    }
    for (int r = top_r_; r < top_r_ + visible_rows_; r++) {
        const int y = 4 + (r - top_r_);
        if (r >= SS_ROWS) {
            spaces(head, width_);
            term_at(0, y, head, 0);
            continue;
        }
        put_int(number, r + 1);
        fit(head, number, number_width_ - 1);
        head[number_width_ - 1] = ' ';
        head[number_width_] = 0;
        term_at(0, y, head, 1);
        x = number_width_;
        for (c = left_c_; c < left_c_ + visible_cols_; c++) {
            draw_cell(c, r, x, y, c == cur_c_ && r == cur_r_);
            x += ss_col_width(c);
        }
        if (x < width_) {
            spaces(head, width_ - x);
            term_at(x, y, head, 0);
        }
    }
}

void SheetScreen::draw_chrome() const
{
    char line[MAXW + 1], title[MAXW + 1];
    strcpy(title, " SHEET - ");
    strcat(title, term_name());
    strcat(title, " - ");
    strcat(title, filename_[0] ? filename_ : "NEW");
    fit(line, title, width_);
    term_at(0, 0, line, 1);
    if (width_ >= 70) {
        fit(line, " /S)AVE /L)OAD /B)LANK /C)LEAR /F)ORMAT /R)EPL /W)IDTH /G)OTO /V)CHART /Q)UIT", width_);
    } else if (width_ >= 30) {
        fit(line, " /S SAVE /L LOAD /F FMT /V CHART /?", width_);
    } else {
        fit(line, "/S SAVE /L LOAD /V BAR", width_);
    }
    term_at(0, 1, line, 0);
}

void SheetScreen::draw_status() const
{
    char line[MAXW + 1];
    fit(line, message_, width_);
    term_at(0, height_ - 2, line, 0);
    if (width_ >= 70) fit(line, " ARROWS MOVE  TYPE TO ENTER  = FORMULA  / COMMANDS  ESC CANCEL", width_);
    else fit(line, narrow(" TYPE=ENTER  /=MENU  ESC=CANCEL", " /=MENU  ESC=CANCEL"), width_);
    term_at(0, height_ - 1, line, 0);
}

void SheetScreen::draw_all()
{
    fix_scroll();
    draw_chrome();
    draw_formula_bar(0);
    draw_grid();
    draw_status();
}

void SheetScreen::prompt(const char *text) const
{
    char line[MAXW + 1];
    fit(line, text, width_);
    term_at(0, height_ - 1, line, 1);
}

// Reads a line at the bottom of the screen; false when cancelled.
bool SheetScreen::ask(const char *question, char *buf, int size) const
{
    int length = static_cast<int>(strlen(buf));
    for (;;) {
        char line[MAXW + 1];
        strcpy(line, question);
        strcat(line, " ");
        strncat(line, buf, static_cast<size_t>(width_ - static_cast<int>(strlen(line)) - 2));
        strcat(line, "_");
        prompt(line);
        const int key = term_key();
        if (key == K_ENTER) return true;
        if (key == K_ESC) return false;
        if ((key == K_BS || key == K_LEFT) && length > 0) {
            buf[--length] = 0;
        } else if (printable(key) && length < size - 1) {
            buf[length++] = static_cast<char>(key);
            buf[length] = 0;
        }
    }
}

void SheetScreen::move_to(int c, int r)
{
    cur_c_ = c < 0 ? 0 : c >= SS_COLS ? SS_COLS - 1 : c;
    cur_r_ = r < 0 ? 0 : r >= SS_ROWS ? SS_ROWS - 1 : r;
}

void SheetScreen::commit(const char *buf)
{
    if (ss_set(cur_c_, cur_r_, buf) == -2) say("OUT OF MEMORY FOR TEXT AND FORMULAS - CLEAR SOME CELLS");
    else message_[0] = 0;
    ss_recalc();
}

// Typing in the formula bar. first is the character that started the entry (or 0 to edit the cell).
void SheetScreen::edit_cell(int first)
{
    char buf[SS_MAX_INPUT + 2];
    int length = 0;
    buf[0] = 0;
    if (first == 0) {
        ss_source(cur_c_, cur_r_, buf, sizeof(buf));
        length = static_cast<int>(strlen(buf));
    } else {
        buf[0] = static_cast<char>(first);
        buf[1] = 0;
        length = 1;
    }
    for (;;) {
        draw_formula_bar(buf);
        const int key = term_key();
        int dc = 0, dr = 0;
        if (key == K_ESC) break;
        if (key == K_ENTER || key == K_DOWN) dr = 1;
        else if (key == K_UP) dr = -1;
        else if (key == K_RIGHT) dc = 1;
        if (dc != 0 || dr != 0) {
            commit(buf);
            move_to(cur_c_ + dc, cur_r_ + dr);
            break;
        }
        if (key == K_BS || key == K_LEFT) {
            if (length > 0) buf[--length] = 0;
        } else if (printable(key) && length < SS_MAX_INPUT) {
            buf[length++] = static_cast<char>(key);
            buf[length] = 0;
        }
    }
}

void SheetScreen::save()
{
    char name[24];
    strcpy(name, filename_[0] ? filename_ : "SHEET");
    if (!ask("SAVE AS:", name, sizeof(name))) return;
    ss_file file = ss_fopen(name, 1);
    if (!ss_fvalid(file)) {
        say("CANNOT OPEN THE FILE FOR WRITING");
        return;
    }
    if (ss_save(file) != 0) {
        say("WRITE ERROR");
    } else {
        strcpy(filename_, name);
        say("SAVED");
    }
    if (ss_fclose(file) != 0) say("WRITE ERROR");
}

void SheetScreen::load()
{
    char name[24];
    strcpy(name, filename_[0] ? filename_ : "SHEET");
    if (!ask("LOAD:", name, sizeof(name))) return;
    ss_file file = ss_fopen(name, 0);
    if (!ss_fvalid(file)) {
        say("FILE NOT FOUND");
        return;
    }
    const int cells = ss_load(file);
    ss_fclose(file);
    if (cells < 0) {
        say("NOT A SHEET FILE");
        return;
    }
    strcpy(filename_, name);
    home();
    say("LOADED");
}

void SheetScreen::format()
{
    char buf[6];
    buf[0] = 0;
    if (!ask(narrow("FORMAT 0-9 DECIMALS OR G FOR GENERAL:", "DECIMALS 0-9 OR G:"), buf, sizeof(buf))) return;
    ss_set_format(cur_c_, cur_r_, buf[0] >= '0' && buf[0] <= '9' ? buf[0] - '0' : SS_FMT_GENERAL);
}

void SheetScreen::width()
{
    char buf[6];
    buf[0] = 0;
    if (!ask("COLUMN WIDTH 3-40:", buf, sizeof(buf))) return;
    ss_set_col_width(cur_c_, to_int(buf));
}

void SheetScreen::go_to()
{
    char buf[10];
    int c, r;
    buf[0] = 0;
    if (!ask("GO TO CELL:", buf, sizeof(buf))) return;
    if (ss_parse_ref(buf, &c, &r)) move_to(c, r);
    else say("NOT A CELL NAME");
}

void SheetScreen::replicate()
{
    char buf[20];
    Range to;
    int count = 0;
    buf[0] = 0;
    if (!ask(narrow("COPY TO (A1 OR B2:B9):", "COPY TO:"), buf, sizeof(buf))) return;
    if (!parse_range(buf, to.c0, to.r0, to.c1, to.r1)) {
        say("NOT A RANGE");
        return;
    }
    for (int r = to.r0; r <= to.r1; r++) {
        for (int c = to.c0; c <= to.c1; c++) {
            if (c != cur_c_ || r != cur_r_) {
                ss_copy(cur_c_, cur_r_, c, r);
                count++;
            }
        }
    }
    ss_recalc();
    put_int(buf, count);
    strcat(buf, " CELLS COPIED");
    say(buf);
}

// The bars of a horizontal chart: the numbers of the range, labelled from the column on its left.
void SheetScreen::draw_bars(const Range &range) const
{
    char line[MAXW + 1], label[12], value[16];
    const int label_width = width_ >= 38 ? 8 : 6, value_width = width_ >= 38 ? 10 : 7;
    const int bar_width = width_ - label_width - value_width - 3;
    const int rows = height_ - 4;
    int n = 0;
    ss_num top = 0;
    int c, r;
    for (r = range.r0; r <= range.r1; r++)
        for (c = range.c0; c <= range.c1; c++)
            if (holds_number(c, r) && ss_value(c, r) > top) top = ss_value(c, r);
    for (r = range.r0; r <= range.r1 && n < rows; r++) {
        for (c = range.c0; c <= range.c1 && n < rows; c++) {
            const int y = 2 + n;
            if (!holds_number(c, r)) continue;
            const ss_num v = ss_value(c, r);
            if (range.c0 > 0 && ss_kind(range.c0 - 1, r) == SS_TEXT) ss_display(range.c0 - 1, r, label, label_width);
            else ss_cell_name(c, r, label);
            fit(line, label, label_width);
            term_at(0, y, line, 0);
            long scaled = 0;
            if (top > 0 && v > 0) {
#ifdef SS_FIXED
                scaled = (v * static_cast<long>(bar_width)) / top;
#else
                scaled = static_cast<long>(v * bar_width / top);
#endif
            }
            int length = static_cast<int>(scaled);
            if (length < 0) length = 0;
            if (length > bar_width) length = bar_width;
            for (int i = 0; i < length; i++) line[i] = '#';
            line[length] = 0;
            term_at(label_width + 1, y, line, 0);
            ss_format_number(v, SS_FMT_GENERAL, value);
            term_at(label_width + 2 + length, y, value, 0);
            n++;
        }
    }
    if (n == 0) term_at(0, 3, " NO NUMBERS IN THAT RANGE", 0);
}

void SheetScreen::chart()
{
    char buf[20], line[MAXW + 1];
    if (!have_chart_) {
        // Default range: the numbers below the heading row of the current column (the last column when on the labels).
        int column = cur_c_ == 0 ? 3 : cur_c_, last = 1;
        if (column >= SS_COLS) column = SS_COLS - 1;
        while (last + 1 < SS_ROWS && ss_kind(column, last + 1) != SS_EMPTY) last++;
        chart_.c0 = chart_.c1 = column;
        chart_.r0 = 1;
        chart_.r1 = last;
    }
    ss_cell_name(chart_.c0, chart_.r0, buf);
    strcat(buf, ":");
    ss_cell_name(chart_.c1, chart_.r1, buf + strlen(buf));
    if (!ask("CHART RANGE:", buf, sizeof(buf))) return;
    Range range;
    if (!parse_range(buf, range.c0, range.r0, range.c1, range.r1)) {
        say("NOT A RANGE");
        return;
    }
    chart_ = range;
    have_chart_ = true;
    term_clear();
    fit(line, " BAR CHART", width_);
    term_at(0, 0, line, 1);
    draw_bars(range);
    prompt(" PRESS ANY KEY");
    term_key();
    term_clear();
}

void SheetScreen::clear_all()
{
    char buf[4];
    buf[0] = 0;
    if (!ask(narrow("CLEAR THE WHOLE SHEET? (Y/N):", "CLEAR ALL? (Y/N):"), buf, sizeof(buf))) return;
    if (buf[0] == 'Y' || buf[0] == 'y') {
        ss_clear_all();
        ss_recalc();
        home();
        filename_[0] = 0;
        say("SHEET CLEARED");
    }
}

// The slash menu; true to quit.
bool SheetScreen::slash_menu()
{
    prompt(width_ >= 70 ? "/ B)LANK C)LEAR E)DIT F)ORMAT G)OTO R)EPLICATE S)AVE L)OAD V)CHART W)IDTH Q)UIT"
                        : width_ >= 30 ? "/ B C E F G R S L V W Q" : "/BCEFGRSLVWQ");
    int key = term_key();
    if (key >= 'a' && key <= 'z') key = key - 'a' + 'A';
    switch (key) {
    case 'B': ss_clear(cur_c_, cur_r_); ss_recalc(); break;
    case 'C': clear_all(); break;
    case 'E': edit_cell(0); break;
    case 'F': format(); break;
    case 'G': go_to(); break;
    case 'R': replicate(); break;
    case 'S': save(); break;
    case 'L': load(); break;
    case 'V': chart(); break;
    case 'W': width(); break;
    case 'Q': return true;
    default: break;
    }
    return false;
}

void SheetScreen::seed_example() const
{
    static const char *const cells[] = {
        "A1", "ITEM", "B1", "QTY", "C1", "PRICE", "D1", "TOTAL",
        "A2", "PENS", "B2", "12", "C2", "1.5", "D2", "=B2*C2",
        "A3", "PAPER", "B3", "5", "C3", "4.25", "D3", "=B3*C3",
        "A4", "INK", "B4", "3", "C4", "9.99", "D4", "=B4*C4",
        "A5", "TOTAL", "D5", "=SUM(D2:D4)",
        "A6", "AVERAGE", "D6", "=AVERAGE(D2:D4)",
        "A7", "LARGEST", "D7", "=MAX(D2:D4)",
        "A8", "BIG ORDER?", "D8", "=IF(D5>50,D5,0)"
    };
    int c, r;
    for (int i = 0; i < static_cast<int>(sizeof(cells) / sizeof(cells[0])); i += 2)
        if (ss_parse_ref(cells[i], &c, &r)) ss_set(c, r, cells[i + 1]);
    for (r = 1; r < 8; r++) ss_set_format(3, r, 2);
    ss_set_col_width(0, width_ >= 38 ? 12 : 8);
    ss_recalc();
}

void SheetScreen::run()
{
    bool quit = false;
    term_init();
    width_ = term_width();
    height_ = term_height();
    if (width_ > MAXW - 1) width_ = MAXW - 1;
    number_width_ = SS_ROWS >= 100 ? 4 : 3;
    home();
    have_chart_ = false;
    filename_[0] = 0;
    ss_init();
    seed_example();
    say(width_ >= 70 ? "WELCOME - TYPE A NUMBER, TEXT OR =FORMULA; / OPENS THE COMMAND MENU"
                     : narrow("WELCOME - TYPE, OR / FOR MENU", "TYPE, OR / FOR MENU"));
#ifdef SS_SELFTEST
    say(ss_selftest());
#endif
    while (!quit) {
        draw_all();
        const int key = term_key();
        message_[0] = 0;
        if (key == K_UP) move_to(cur_c_, cur_r_ - 1);
        else if (key == K_DOWN) move_to(cur_c_, cur_r_ + 1);
        else if (key == K_LEFT) move_to(cur_c_ - 1, cur_r_);
        else if (key == K_RIGHT) move_to(cur_c_ + 1, cur_r_);
        else if (key == K_HOME) move_to(0, 0);
        else if (key == K_ENTER) edit_cell(0);
        else if (key == '/') quit = slash_menu();
        else if (key == K_BS) {
            ss_clear(cur_c_, cur_r_);
            ss_recalc();
        } else if (printable(key)) {
            edit_cell(key);
        }
    }
    term_done();
}

} // namespace spreadsheet
