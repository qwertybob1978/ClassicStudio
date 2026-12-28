#include <string.h>

#include "editor.hpp"
#ifdef WP_SELFTEST
extern "C" {
#include "wp_selftest.h"
}
#endif

namespace wordprocessor
{

namespace
{

const char *const HELP[] = {
    "WORDSTAR-STYLE COMMANDS",
    "",
    "^S ^D ^E ^X  left right up down     ^A ^F  word left / right",
    "^G delete char   ^Y delete line      Backspace  delete before",
    "^R ^C  page up / down                ^QS ^QD  line start / end",
    "^QR ^QC  top / bottom of document",
    "^QF find   ^L find again   ^QA find and replace (all)",
    "^KS save   ^KD save and exit   ^KX exit   ^KR open a file",
    "^KB ^KK  mark block begin / end   ^KC copy   ^KY delete   ^KV move",
    "^PB bold   ^PY italic   ^PS underline   (type, or mark a block first)",
    "^OL ^OC ^OR  align left / centre / right",
    "",
    "Press any key.",
};

} // namespace

// ---- layout ----

unsigned int Editor::content_end(unsigned int start, unsigned int next) const
{
    unsigned int end = next == WP_NONE ? doc_.len : next;
    if (end > start && doc_.text[end - 1] == '\n') --end;
    return end;
}

unsigned int Editor::row_pad(unsigned int start, unsigned int end) const
{
    unsigned int length = end - start;
    while (length > 0 && doc_.text[start + length - 1] == ' ') --length;
    if (length >= WIDTH) return 0;
    if (doc_.align == WP_CENTER) return (WIDTH - length) / 2;
    if (doc_.align == WP_RIGHT) return WIDTH - length;
    return 0;
}

unsigned int Editor::cursor_row(unsigned int *col) const
{
    return wp_row_of(&doc_, WIDTH, doc_.cursor, col);
}

// ---- drawing ----

void Editor::say(const char *text)
{
    strncpy(message_, text, sizeof(message_) - 1);
    message_[sizeof(message_) - 1] = 0;
}

void Editor::button(const char *label, bool on)
{
    term_.set_attr(on ? Terminal::REVERSE : Terminal::PLAIN);
    term_.put('[');
    term_.print(label);
    term_.put(']');
    term_.set_attr(Terminal::PLAIN);
}

void Editor::draw_chrome()
{
    const unsigned char style = wp_current_style(&doc_);
    term_.goto_xy(0, 0);
    term_.set_attr(Terminal::REVERSE);
    term_.print(" WordStar-style  ^K File  ^Q Search  ^P Style  ^O Format  ^J Help ");
    term_.print(file_name_[0] ? file_name_ : "(untitled)");
    term_.print(doc_.dirty ? " *" : "  ");
    term_.clear_eol();
    term_.set_attr(Terminal::PLAIN);
    term_.goto_xy(0, 1);
    button("^KS Save", false);
    button("^KR Open", false);
    button("^PB Bold", (style & WP_BOLD) != 0);
    button("^PY Ital", (style & WP_ITALIC) != 0);
    button("^PS Undl", (style & WP_UNDERLINE) != 0);
    button("^OL", doc_.align == WP_LEFT);
    button("^OC", doc_.align == WP_CENTER);
    button("^OR", doc_.align == WP_RIGHT);
    button("^QF Find", false);
    term_.clear_eol();
    term_.goto_xy(0, 2);
    for (int i = 0; i < Terminal::COLS - 1; ++i) term_.put(i % 10 == 0 ? '+' : '-');
    term_.clear_eol();
}

void Editor::draw_status()
{
    unsigned int col;
    const unsigned int row = cursor_row(&col);
    term_.goto_xy(0, STATUS_ROW);
    term_.set_attr(Terminal::REVERSE);
    term_.print(" Row ");
    term_.number(row + 1);
    term_.print(" Col ");
    term_.number(col + 1);
    term_.print("  Words ");
    term_.number(wp_word_count(&doc_));
    term_.print("  Chars ");
    term_.number(doc_.len);
    term_.put('/');
    term_.number(doc_.cap);
    term_.print("  ");
    term_.print(message_);
    term_.clear_eol();
    term_.set_attr(Terminal::PLAIN);
    message_[0] = 0;
}

void Editor::draw_text()
{
    unsigned int start = wp_row_start(&doc_, WIDTH, top_row_);
    const unsigned int first = wp_sel_start(&doc_);
    const unsigned int last = wp_sel_end(&doc_);
    for (int y = 0; y < TEXT_ROWS; ++y) {
        term_.goto_xy(0, TEXT_TOP + y);
        term_.set_attr(Terminal::PLAIN);
        if (start == WP_NONE) {
            term_.clear_eol();
            continue;
        }
        const unsigned int next = wp_next_line(&doc_, start, WIDTH);
        const unsigned int end = content_end(start, next);
        for (unsigned int pad = row_pad(start, end); pad > 0; --pad) term_.put(' ');
        for (unsigned int i = start; i < end; ++i) {
            unsigned char attr = static_cast<unsigned char>(wp_style_at(&doc_, i) & 7);
            if (i >= first && i < last) attr = static_cast<unsigned char>(attr | Terminal::REVERSE);
            term_.set_attr(attr);
            // As the C program: a byte below 32 (or, with a signed char, above 127) shows as '?'.
            term_.put(doc_.text[i] < 32 ? '?' : doc_.text[i]);
        }
        term_.set_attr(Terminal::PLAIN);
        term_.clear_eol();
        start = next;
    }
}

void Editor::place_cursor()
{
    unsigned int col;
    const unsigned int row = cursor_row(&col);
    const unsigned int start = wp_row_start(&doc_, WIDTH, row);
    const unsigned int end = content_end(start, wp_next_line(&doc_, start, WIDTH));
    term_.goto_xy(row_pad(start, end) + col, TEXT_TOP + row - top_row_);
}

void Editor::redraw()
{
    unsigned int col;
    const unsigned int row = cursor_row(&col);
    if (row < top_row_) top_row_ = row;
    if (row >= top_row_ + TEXT_ROWS) top_row_ = row - TEXT_ROWS + 1;
    draw_chrome();
    draw_text();
    draw_status();
    place_cursor();
}

void Editor::show_help()
{
    for (unsigned int y = 0; y < sizeof(HELP) / sizeof(HELP[0]); ++y) {
        term_.goto_xy(0, TEXT_TOP + y);
        term_.set_attr(Terminal::PLAIN);
        term_.clear_eol();
        term_.print(HELP[y]);
    }
    term_.read_key();
}

// ---- prompts ----

bool Editor::ask(const char *label, char *out, unsigned int max)
{
    unsigned int length = static_cast<unsigned int>(strlen(out));
    for (;;) {
        term_.goto_xy(0, STATUS_ROW);
        term_.set_attr(Terminal::REVERSE);
        term_.print(label);
        term_.print(out);
        term_.clear_eol();
        term_.set_attr(Terminal::PLAIN);
        const int c = term_.read_key();
        if (c == 13 || c == 10) return true;
        if (c == 27 || c == 3) return false;
        if ((c == 8 || c == 127) && length > 0) {
            out[--length] = 0;
        } else if (c >= 32 && c < 127 && length < max) {
            out[length++] = static_cast<char>(c);
            out[length] = 0;
        }
    }
}

bool Editor::confirm(const char *label)
{
    term_.goto_xy(0, STATUS_ROW);
    term_.set_attr(Terminal::REVERSE);
    term_.print(label);
    term_.print(" (Y/N) ");
    term_.clear_eol();
    term_.set_attr(Terminal::PLAIN);
    const int c = term_.read_key();
    return c == 'y' || c == 'Y';
}

// ---- commands ----

void Editor::save()
{
    if (!file_name_[0] && !ask("Save as: ", file_name_, 30)) return;
    say(wp_save(&doc_, file_name_) ? "Saved" : "Could not save");
}

void Editor::open()
{
    char name[40];
    name[0] = 0;
    if (doc_.dirty && !confirm("Discard changes?")) return;
    if (!ask("Open file: ", name, 30)) return;
    if (wp_load(&doc_, name)) {
        strcpy(file_name_, name);
        top_row_ = 0;
        say("Opened");
    } else {
        say("File not found");
    }
}

void Editor::find(bool again)
{
    if (!again && !ask("Find: ", find_text_, 30)) return;
    if (!find_text_[0]) return;
    unsigned int pos = wp_find(&doc_, find_text_, wp_has_selection(&doc_) ? wp_sel_end(&doc_) : doc_.cursor, 1);
    if (pos == WP_NONE) pos = wp_find(&doc_, find_text_, 0, 1);
    if (pos == WP_NONE) {
        say("Not found");
        return;
    }
    wp_select(&doc_, pos, pos + static_cast<unsigned int>(strlen(find_text_)));
}

void Editor::replace()
{
    if (!ask("Find: ", find_text_, 30)) return;
    if (!ask("Replace with: ", with_text_, 30)) return;
    say(wp_replace_all(&doc_, find_text_, with_text_, 1) ? "Replaced all" : "Not found");
}

void Editor::copy_block(bool remove)
{
    const unsigned int first = wp_sel_start(&doc_);
    const unsigned int last = wp_sel_end(&doc_);
    unsigned int n = last - first;
    if (n == 0) {
        say("No block marked");
        return;
    }
    if (n > sizeof(clip_) - 1) n = sizeof(clip_) - 1;
    memcpy(clip_, doc_.text + first, n);
    clip_[n] = 0;
    if (remove) {
        wp_delete_range(&doc_, first, last);
    } else {
        doc_.anchor = doc_.cursor;
        wp_insert_text(&doc_, clip_);
    }
}

void Editor::delete_line()
{
    unsigned int col;
    const unsigned int start = wp_row_start(&doc_, WIDTH, cursor_row(&col));
    const unsigned int next = wp_next_line(&doc_, start, WIDTH);
    wp_delete_range(&doc_, start, next == WP_NONE ? doc_.len : next);
}

void Editor::page(bool down)
{
    for (int i = 0; i < TEXT_ROWS - 1; ++i) {
        if (down) wp_down(&doc_, WIDTH, 0);
        else wp_up(&doc_, WIDTH, 0);
    }
}

// The letter of a two-key command, typed with or without Control.
int Editor::second_key()
{
    int c = term_.read_key();
    if (c >= 1 && c <= 26) c += 64;
    if (c >= 'a' && c <= 'z') c -= 32;
    return c & 0xFF;
}

// ^K; false to leave the program.
bool Editor::file_command()
{
    switch (second_key()) {
    case 'S': save(); break;
    case 'D': save(); return false;
    case 'X': return doc_.dirty && !confirm("Abandon changes?");
    case 'R': open(); break;
    case 'B':
        block_begin_ = doc_.cursor;
        block_on_ = true;
        say("Block begin");
        break;
    case 'K':
        if (block_on_ && doc_.cursor > block_begin_) wp_select(&doc_, block_begin_, doc_.cursor);
        say("Block end");
        break;
    case 'C': copy_block(false); break;
    case 'Y': copy_block(true); break;
    case 'V':
        copy_block(true);
        wp_insert_text(&doc_, clip_);
        break;
    default: break;
    }
    return true;
}

void Editor::quick_command()
{
    switch (second_key()) {
    case 'S': wp_home(&doc_, WIDTH, 0); break;
    case 'D': wp_end(&doc_, WIDTH, 0); break;
    case 'R': wp_doc_start(&doc_, 0); break;
    case 'C': wp_doc_end(&doc_, 0); break;
    case 'F': find(false); break;
    case 'A': replace(); break;
    default: break;
    }
}

void Editor::style_command()
{
    switch (second_key()) {
    case 'B': wp_toggle_style(&doc_, WP_BOLD); break;
    case 'Y': wp_toggle_style(&doc_, WP_ITALIC); break;
    case 'S': wp_toggle_style(&doc_, WP_UNDERLINE); break;
    default: break;
    }
}

void Editor::align_command()
{
    switch (second_key()) {
    case 'L': wp_set_align(&doc_, WP_LEFT); break;
    case 'C': wp_set_align(&doc_, WP_CENTER); break;
    case 'R': wp_set_align(&doc_, WP_RIGHT); break;
    default: break;
    }
}

bool Editor::handle_key(int key)
{
    switch (key) {
    case 19: wp_left(&doc_, 0); break;          // ^S
    case 4: wp_right(&doc_, 0); break;          // ^D
    case 5: wp_up(&doc_, WIDTH, 0); break;      // ^E
    case 24: wp_down(&doc_, WIDTH, 0); break;   // ^X
    case 1: wp_word_left(&doc_, 0); break;      // ^A
    case 6: wp_word_right(&doc_, 0); break;     // ^F
    case 7: wp_delete(&doc_); break;            // ^G
    case 25: delete_line(); break;              // ^Y
    case 18: page(false); break;                // ^R
    case 3: page(true); break;                  // ^C
    case 8:
    case 127: wp_backspace(&doc_); break;
    case 12: find(true); break;                 // ^L
    case 13: wp_insert(&doc_, '\n'); break;
    case 9: wp_insert_text(&doc_, "    "); break;
    case 10: show_help(); break;                // ^J
    case 11: return file_command();             // ^K
    case 17: quick_command(); break;            // ^Q
    case 16: style_command(); break;            // ^P
    case 15: align_command(); break;            // ^O
    default:
        if (key >= 32 && key < 127 && !wp_insert(&doc_, static_cast<char>(key))) say("Document full");
        break;
    }
    return true;
}

void Editor::run()
{
    top_row_ = 0;
    file_name_[0] = find_text_[0] = with_text_[0] = message_[0] = clip_[0] = 0;
    block_on_ = false;
    block_begin_ = 0;
    wp_init(&doc_, text_, styles_, WP_CAPACITY);
    wp_deserialize(&doc_, wp_welcome, static_cast<unsigned int>(strlen(wp_welcome)));
#ifdef WP_SELFTEST
    say(wp_selftest(&doc_, "WPTEST.WPS"));
#endif
    term_.open();
    redraw();
    while (handle_key(term_.read_key())) redraw();
    term_.close();
}

} // namespace wordprocessor
