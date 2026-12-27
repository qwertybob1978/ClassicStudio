/* The pages of HCM. */
#include "view.hpp"

#include "screen.hpp"

namespace hcm
{

namespace
{

const int LINE_WIDTH = 29;

/* Break text at words so every renderer shows all of it. */
void paragraph(const Museum &museum, int row, int end_row, const char *text)
{
    char line[LINE_WIDTH + 1];
    int count, end, i;
    while (*text && row < end_row) {
        count = end = 0;
        while (count < LINE_WIDTH && text[count]) {
            if (text[count] == ' ') {
                end = count;
            }
            ++count;
        }
        if (text[count] && text[count] != ' ' && end) {
            count = end;
        }
        for (i = 0; i < count; ++i) {
            line[i] = text[i];
        }
        line[count] = 0;
        screen::line(museum, row++, INK, line);
        text += count;
        while (*text == ' ') {
            ++text;
        }
    }
}

/* A numbered line of a menu. */
void choice(const Museum &museum, int row, Tone tone, int key, const char *label)
{
    char line[LINE_WIDTH + 1];
    int pos = 2;
    line[0] = (char)key;
    line[1] = ' ';
    while (*label && pos < LINE_WIDTH) {
        line[pos++] = *label++;
    }
    line[pos] = 0;
    screen::line(museum, row, tone, line);
}

void two_digits(char *out, int value)
{
    out[0] = (char)('0' + value / 10);
    out[1] = (char)('0' + value % 10);
}

void header(const Museum &museum)
{
    char head[] = "Notes 00/00  Closing in 00m";
    two_digits(head + 6, museum.collected_count());
    two_digits(head + 9, items());
    two_digits(head + 25, museum.minutes());
    screen::line(museum, 0, ACCENT, head);
}

void title(const Museum &museum)
{
    int i;
    screen::line(museum, 0, ACCENT, "HCM");
    screen::line(museum, 1, INK, "Where in the Museum is my");
    screen::line(museum, 2, INK, "Home Computer?");
    screen::picture(screen::title_picture());
    paragraph(museum, 4, 8,
              "Bob, a Silicon Valley founder, left a crypto wallet on an old medium. Your M5 "
              "Mac and PC cannot read it.");
    for (i = 0; i < cases(); ++i) {
        choice(museum, 8 + i, INK, '1' + i, case_title(i));
    }
#ifdef HCM_HAS_TUNE
    screen::line(museum, 8 + cases(), ACCENT, "Space Random  M Theme  Q Quit");
#else
    screen::line(museum, 8 + cases(), ACCENT, "Space Random        Q Quit");
#endif
    screen::line(museum, 14, MUTED, "A homage to HomeComputerMuseum");
    screen::side(0, ACCENT, "A fan game for");
    screen::side(1, INK, "HomeComputer");
    screen::side(2, INK, "Museum.");
    screen::side(4, MUTED, "Find Bob's");
    screen::side(5, MUTED, "medium and");
    screen::side(6, MUTED, "its computer");
    screen::side(7, MUTED, "before closing");
}

void brief(const Museum &museum)
{
    screen::line(museum, 1, ACCENT, case_title(museum.file()));
    screen::picture(screen::title_picture());
    paragraph(museum, 2, 8, case_brief(museum.file()));
    paragraph(museum, 8, 11,
              "Visit the galleries, the shop, library, repair area and cafe. Ask, read and test.");
    screen::line(museum, 13, ACCENT, "Space  Start looking");
    screen::side(0, ACCENT, "Your task:");
    screen::side(2, INK, "1 Find medium");
    screen::side(3, INK, "2 Find machine");
    screen::side(4, INK, "3 Attach them");
    screen::side(6, MUTED, "One attempt.");
}

void room(const Museum &museum)
{
    int n, row = 6;
    char line[LINE_WIDTH + 1];
    screen::line(museum, 1, INK, place_title(museum.room()));
    screen::picture(museum.room());
    paragraph(museum, 2, 6, museum.message());
    for (n = 0; n < museum.topics(); ++n) {
        const char *name = museum.topic_name(n);
        int i = 0;
        while (name[i] && i < 26) {
            line[i] = name[i];
            ++i;
        }
        while (i < 27) {
            line[i++] = ' ';
        }
        line[27] = museum.topic_done(n) ? '*' : ' ';
        line[28] = 0;
        screen::line(museum, row++, museum.topic_locked(n) ? MUTED : INK, line);
    }
    if (museum.exhibit(0) >= 0) {
        screen::line(museum, 10, INK, "C Computers on show");
    }
    screen::line(museum, 11, INK, "G Go to another room");
    screen::line(museum, 12, ACCENT, "N Notebook   A Attach media");
    screen::line(museum, 13, MUTED, "R Title      Q Quit");
    screen::side(0, ACCENT, place_title(museum.room()));
    screen::side(2, INK, "Time left");
    screen::bar(museum.minutes(), full_minutes());
    {
        char notes[] = "00 of 00";
        two_digits(notes, museum.collected_count());
        two_digits(notes + 6, items());
        screen::side(5, MUTED, "Notes found");
        screen::side(6, INK, notes);
    }
}

void map(const Museum &museum)
{
    int i;
    screen::line(museum, 1, INK, "GO TO ANOTHER ROOM");
    for (i = 0; i < places(); ++i) {
        choice(museum, 2 + i, i == museum.room() ? MUTED : INK, '1' + i, place_title(i));
    }
    screen::line(museum, 13, ACCENT, "B Back");
}

void computers(const Museum &museum)
{
    int i;
    screen::line(museum, 1, INK, "COMPUTERS ON SHOW");
    for (i = 0; i < 3 && museum.exhibit(i) >= 0; ++i) {
        choice(museum, 2 + i, INK, '1' + i, machine_label(museum.exhibit(i)));
    }
    paragraph(museum, 6, 10, "Pick a computer to look at its specs, the media it takes and its ports.");
    screen::line(museum, 13, ACCENT, "B Back");
}

void exhibit(const Museum &museum)
{
    int machine = museum.machine();
    screen::line(museum, 1, INK, machine_label(machine));
    screen::picture(screen::machine_picture() + machine);
    paragraph(museum, 2, 6, museum.message());
    choice(museum, 6, museum.asked(machine, SPECS) ? MUTED : INK, '1', "Specs and year");
    choice(museum, 7, museum.asked(machine, TAKES) ? MUTED : INK, '2', "What media does it take?");
    choice(museum, 8, museum.asked(machine, PORTS) ? MUTED : INK, '3', "Ports, sound and video");
    screen::line(museum, 13, ACCENT, "B Back");
    screen::side(0, ACCENT, machine_label(machine));
    screen::side(2, INK, museum.asked(machine, SPECS) ? "[x] Specs" : "[ ] Specs");
    screen::side(3, INK, museum.asked(machine, TAKES) ? "[x] Media" : "[ ] Media");
    screen::side(4, INK, museum.asked(machine, PORTS) ? "[x] Ports" : "[ ] Ports");
}

void notebook(const Museum &museum)
{
    int i, first = museum.notes_page() * 6;
    char heading[] = "NOTEBOOK  page 0/0";
    heading[15] = (char)('1' + museum.notes_page());
    heading[17] = (char)('0' + (items() + 5) / 6);
    screen::line(museum, 1, INK, heading);
    for (i = 0; i < 6 && first + i < items(); ++i) {
        char line[LINE_WIDTH + 1];
        int at = 3, j = 0;
        const char *name = museum.collected(first + i) ? item_name(first + i) : "[uncollected]";
        line[0] = first + i == museum.note() ? '>' : ' ';
        line[1] = (char)('1' + i);
        line[2] = ' ';
        while (name[j] && at < LINE_WIDTH) {
            line[at++] = name[j++];
        }
        line[at] = 0;
        screen::line(museum, 2 + i, INK, line);
    }
    paragraph(museum, 8, 12,
              museum.collected(museum.note()) ? museum.item_text(museum.note())
                                              : "This page is empty.");
    screen::line(museum, 12, ACCENT, "1-6 Read  N Next  P Prev");
    screen::line(museum, 13, MUTED, "C Computer notes  B Back");
}

void machine_notes(const Museum &museum)
{
    int i;
    screen::line(museum, 1, INK, "COMPUTER NOTES");
    for (i = 0; i < machines(); ++i) {
        char line[LINE_WIDTH + 1];
        int at = 0;
        const char *label = machine_label(i);
        while (*label && at < 18) {
            line[at++] = *label++;
        }
        while (at < 19) {
            line[at++] = ' ';
        }
        line[at++] = museum.asked(i, SPECS) ? 'S' : '-';
        line[at++] = museum.asked(i, TAKES) ? 'M' : '-';
        line[at++] = museum.asked(i, PORTS) ? 'P' : '-';
        line[at] = 0;
        choice(museum, 2 + i, museum.visited(i) ? INK : MUTED, '1' + i, line);
    }
    screen::line(museum, 12, MUTED, "S specs M media P ports");
    screen::line(museum, 13, ACCENT, "B Back");
}

void pick_medium(const Museum &museum)
{
    int i;
    screen::line(museum, 1, INK, "ATTACH / SELECT MEDIUM");
    for (i = 0; i < media(); ++i) {
        choice(museum, 2 + i, INK, '1' + i, medium_label(i));
    }
    screen::line(museum, 13, ACCENT, "B Back to the room");
}

void pick_machine(const Museum &museum)
{
    int i;
    screen::line(museum, 1, INK, "ATTACH / SELECT COMPUTER");
    for (i = 0; i < machines(); ++i) {
        choice(museum, 2 + i, INK, '1' + i, machine_label(i));
    }
    screen::line(museum, 13, ACCENT, "B Back to the media");
}

void confirm(const Museum &museum)
{
    screen::line(museum, 1, INK, "ATTACH MEDIUM TO COMPUTER");
    screen::picture(screen::medium_picture() + museum.medium());
    screen::line(museum, 2, ACCENT, medium_label(museum.medium()));
    screen::line(museum, 3, INK, machine_label(museum.computer()));
    paragraph(museum, 4, 7, "One attempt only. Check your pair against the notebook.");
    screen::line(museum, 13, ACCENT, "Y Attach     B Back");
    screen::side(0, ACCENT, "Medium:");
    screen::side(1, INK, medium_label(museum.medium()));
    screen::side(3, ACCENT, "Computer:");
    screen::side(4, INK, machine_label(museum.computer()));
}

/* What became of the attempt. */
void verdict(const Museum &museum, Sentence &text)
{
    text.clear();
    if (museum.ending() == CLOSED) {
        text.add("The last bell rings. The curator locks the bench and files your notebook.");
        return;
    }
    text.add("The ");
    text.add(machine_label(museum.computer()));
    text.add(" and the ");
    text.add(medium_label(museum.medium()));
    switch (museum.ending()) {
        case WIN:
            text.add(" fit. The wallet key glows on screen. Bob's note: Keep these machines running.");
            break;
        case WRONG_MACHINE:
            text.add(": the medium is right but that is not Bob's computer. The tape is returned.");
            break;
        case WRONG_MEDIA:
            text.add(": the computer is right but not the medium. Bob's package stays sealed.");
            break;
        default:
            text.add(" do not match Bob's package. The curator returns it to its sleeve.");
            break;
    }
}

void result(const Museum &museum)
{
    static const char *const heads[] = {"WALLET RECOVERED", "WRONG PAIR", "WRONG MEDIUM",
                                        "WRONG COMPUTER", "MUSEUM CLOSED"};
    static Sentence text; /* not on the small stack */
    screen::line(museum, 1, ACCENT, heads[museum.ending()]);
    screen::picture(screen::machine_picture() + museum.computer());
    verdict(museum, text);
    paragraph(museum, 2, 8, text.text());
    if (museum.ending() != WIN) {
        text.clear();
        text.add("Answer: ");
        text.add(machine_label(case_machine(museum.file())));
        text.add(" + ");
        text.add(medium_label(case_medium(museum.file())));
        paragraph(museum, 10, 13, text.text());
    } else {
        screen::line(museum, 10, MUTED, "Case solved.");
    }
    screen::line(museum, 13, ACCENT, "R Title      Q Quit");
}

} // namespace

void draw(const Museum &museum)
{
    screen::clear();
    if (museum.page() == TITLE) {
        title(museum);
        return;
    }
    header(museum);
    switch (museum.page()) {
        case BRIEF:
            brief(museum);
            break;
        case ROOM:
            room(museum);
            break;
        case MAP:
            map(museum);
            break;
        case COMPUTERS:
            computers(museum);
            break;
        case EXHIBIT:
            exhibit(museum);
            break;
        case NOTES:
            notebook(museum);
            break;
        case MACHINE_NOTES:
            machine_notes(museum);
            break;
        case MEDIA:
            pick_medium(museum);
            break;
        case MACHINE:
            pick_machine(museum);
            break;
        case CONFIRM:
            confirm(museum);
            break;
        case RESULT:
            result(museum);
            break;
        default:
            break;
    }
}

} // namespace hcm
