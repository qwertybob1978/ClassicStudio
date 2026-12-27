/* The rules of HCM. */
#include "museum.hpp"

#include "hcm_data.h"
#include "hcm_rooms.scene.h"

/* Rooms are the scenes of hcm_rooms.cmscene; every topic is a scene item (one notebook entry); the
 * tables of hcm.cmdata hold media, computers, places, cases and the per-case leads that replace the
 * generic text of a topic. */
#if HCM_ROOMS_ITEMS > 32 || HCM_ROOMS_SCENES != PLACES_COUNT
#error Keep at most 32 topics and one places row per scene.
#endif
#if CASES_COUNT < 1 || CASES_COUNT > 5 || MEDIA_COUNT > 8 || MACHINES_COUNT > 9
#error HCM supports up to five cases, eight media and nine computers.
#endif

namespace hcm
{

int cases()
{
    return CASES_COUNT;
}

int places()
{
    return PLACES_COUNT;
}

int machines()
{
    return MACHINES_COUNT;
}

int media()
{
    return MEDIA_COUNT;
}

int items()
{
    return HCM_ROOMS_ITEMS;
}

int full_minutes()
{
    return tuning[0].minutes;
}

const char *case_title(int file)
{
    return ::cases[file].title;
}

const char *case_brief(int file)
{
    return ::cases[file].brief;
}

int case_machine(int file)
{
    return ::cases[file].machine;
}

int case_medium(int file)
{
    return ::cases[file].medium;
}

const char *place_title(int room)
{
    return ::places[room].title;
}

const char *machine_label(int machine)
{
    return ::machines[machine].label;
}

const char *medium_label(int medium)
{
    return ::media[medium].label;
}

const char *item_name(int item)
{
    return hcm_rooms_item_names[item];
}

void Museum::start()
{
    int i;
    page_ = TITLE;
    back_ = TITLE;
    ending_ = RUNNING;
    case_ = room_ = minutes_ = note_ = notes_page_ = 0;
    machine_ = medium_ = computer_ = 0;
    remote_ = false;
    for (i = 0; i < MACHINE_LIMIT; ++i) {
        looked_[i] = 0;
    }
    seen_ = 0;
    ticks_ = 0;
    message_ = "";
    answer_.clear();
}

int Museum::collected_count() const
{
    int n = 0;
    unsigned long mask = seen_;
    while (mask) {
        n += (int)(mask & 1);
        mask >>= 1;
    }
    return n;
}

const char *Museum::item_text(int item) const
{
    int i;
    for (i = 0; i < LEADS_COUNT; ++i) {
        if (leads[i].scenario == case_ && leads[i].topic == item) {
            return leads[i].text;
        }
    }
    return hcm_rooms_item_text[item];
}

void Museum::arrive(int room)
{
    room_ = room;
    message_ = ::places[room].intro;
}

void Museum::open_case(int file)
{
    int i;
    case_ = file;
    page_ = BRIEF;
    minutes_ = tuning[0].minutes;
    seen_ = 0;
    note_ = 0;
    notes_page_ = 0;
    ending_ = RUNNING;
    for (i = 0; i < MACHINES_COUNT; ++i) {
        looked_[i] = 0;
    }
    arrive(HCM_ROOMS_START);
}

/* Takes minutes off the clock; when they run out the museum closes. */
bool Museum::spend(int cost)
{
    if (minutes_ > cost) {
        minutes_ -= cost;
        return true;
    }
    minutes_ = 0;
    ending_ = CLOSED;
    page_ = RESULT;
    return false;
}

/* Topic hotspots of this room: the scene hotspots that take an item. */
int Museum::topic_spot(int menu_index) const
{
    int spot, n = 0;
    for (spot = 0; spot < HCM_ROOMS_HOTSPOTS; ++spot) {
        if (hcm_rooms_hot_scene[spot] != room_ || hcm_rooms_hot_take[spot] == HCM_ROOMS_NONE) {
            continue;
        }
        if (n++ == menu_index) {
            return spot;
        }
    }
    return -1;
}

int Museum::topics() const
{
    int n = 0;
    while (topic_spot(n) >= 0) {
        ++n;
    }
    return n;
}

const char *Museum::topic_name(int n) const
{
    return hcm_rooms_hot_names[topic_spot(n)];
}

bool Museum::topic_done(int n) const
{
    return collected(hcm_rooms_hot_take[topic_spot(n)]);
}

bool Museum::topic_locked(int n) const
{
    int needs = hcm_rooms_hot_needs[topic_spot(n)];
    return needs != HCM_ROOMS_NONE && !collected(needs);
}

bool Museum::topic(int n)
{
    int spot = topic_spot(n);
    int clue, needs;
    if (spot < 0) {
        return false;
    }
    clue = hcm_rooms_hot_take[spot];
    needs = hcm_rooms_hot_needs[spot];
    if (needs != HCM_ROOMS_NONE && !collected(needs)) {
        message_ = hcm_rooms_hot_look[spot];
        return true;
    }
    /* Talking takes longer than looking. */
    if (spend(hcm_rooms_hot_use[spot][0] == 't' ? tuning[0].talk : tuning[0].examine)) {
        seen_ |= 1ul << clue;
        note_ = clue;
        message_ = item_text(clue);
    }
    return true;
}

bool Museum::travel(int key)
{
    int spot;
    for (spot = 0; spot < HCM_ROOMS_HOTSPOTS; ++spot) {
        if (hcm_rooms_hot_scene[spot] != room_ || hcm_rooms_hot_goto[spot] == HCM_ROOMS_NONE) {
            continue;
        }
        if (hcm_rooms_hot_names[spot][0] != key) {
            continue;
        }
        if (spend(tuning[0].travel)) {
            arrive(hcm_rooms_hot_goto[spot]);
            page_ = ROOM;
        }
        return true;
    }
    return false;
}

int Museum::exhibit(int n) const
{
    int m;
    for (m = 0; m < MACHINES_COUNT; ++m) {
        if (::machines[m].era == room_ && n-- == 0) {
            return m;
        }
    }
    return -1;
}

/* Asks about the computer on the page; a new answer costs a minute and is noted. */
void Museum::answer(int fact)
{
    const machines_row &row = ::machines[machine_];
    int i;
    bool first = true;
    if (!asked(machine_, fact)) {
        if (remote_) {
            message_ = "Not examined yet. Visit the exhibit to find out.";
            return;
        }
        if (!spend(tuning[0].ask)) {
            return;
        }
        looked_[machine_] = (unsigned char)(looked_[machine_] | (1 << fact));
    }
    answer_.clear();
    if (fact == SPECS) {
        unsigned short year = row.year;
        char digits[5];
        digits[0] = (char)('0' + year / 1000);
        digits[1] = (char)('0' + year / 100 % 10);
        digits[2] = (char)('0' + year / 10 % 10);
        digits[3] = (char)('0' + year % 10);
        digits[4] = 0;
        answer_.add(digits);
        answer_.add(". ");
        answer_.add(row.specs);
    } else if (fact == TAKES) {
        answer_.add("Takes: ");
        for (i = 0; i < MEDIA_COUNT; ++i) {
            if (!(row.accepts & (1u << i))) {
                continue;
            }
            if (!first) {
                answer_.add(", ");
            }
            answer_.add(::media[i].label);
            first = false;
        }
        answer_.add(".");
    } else {
        answer_.add(row.ports);
    }
    message_ = answer_.text();
}

void Museum::open_exhibit(int machine, bool remote)
{
    back_ = page_;
    machine_ = machine;
    remote_ = remote;
    message_ = "Ask what you want to know. Each new answer costs a minute.";
    page_ = EXHIBIT;
}

/* The one attempt. */
void Museum::attach()
{
    if (!spend(tuning[0].attach)) {
        return;
    }
    bool good_medium = medium_ == ::cases[case_].medium;
    bool good_machine = computer_ == ::cases[case_].machine;
    ending_ = good_medium && good_machine ? WIN
              : good_medium               ? WRONG_MACHINE
              : good_machine              ? WRONG_MEDIA
                                          : WRONG_PAIR;
    page_ = RESULT;
}

bool Museum::step_room(int key, int number)
{
    if (key == 'g') {
        page_ = MAP;
    } else if (key == 'n') {
        page_ = NOTES;
        notes_page_ = note_ / 6;
    } else if (key == 'a') {
        page_ = MEDIA;
    } else if (key == 'c' && exhibit(0) >= 0) {
        page_ = COMPUTERS;
    } else if (number >= 0 && number < 9) {
        return topic(number);
    } else {
        return false;
    }
    return true;
}

bool Museum::step_notes(int key, int number)
{
    if (key == 'b') {
        page_ = ROOM;
    } else if (key == 'c') {
        page_ = MACHINE_NOTES;
    } else if (key == 'n' && (notes_page_ + 1) * 6 < HCM_ROOMS_ITEMS) {
        ++notes_page_;
    } else if (key == 'p' && notes_page_) {
        --notes_page_;
    } else if (number >= 0 && number < 6 && notes_page_ * 6 + number < HCM_ROOMS_ITEMS) {
        note_ = notes_page_ * 6 + number;
    } else {
        return false;
    }
    return true;
}

bool Museum::step(int key)
{
    int number = key - '1';
    int m;

    if (key == 'r') {
        page_ = TITLE;
        ending_ = RUNNING;
        return true;
    }
    switch (page_) {
        case TITLE:
            if (key == ' ' || key == '\r') {
                number = (int)(ticks_ % CASES_COUNT);
            }
            if (number >= 0 && number < CASES_COUNT) {
                open_case(number);
                return true;
            }
            return false;
        case BRIEF:
            page_ = ROOM;
            return true;
        case ROOM:
            return step_room(key, number);
        case MAP:
            if (key == 'b') {
                page_ = ROOM;
                return true;
            }
            return travel(key);
        case COMPUTERS:
            if (key == 'b') {
                page_ = ROOM;
            } else if (number >= 0 && (m = exhibit(number)) >= 0) {
                open_exhibit(m, false);
            } else {
                return false;
            }
            return true;
        case EXHIBIT:
            if (key == 'b') {
                page_ = back_;
            } else if (number >= 0 && number < FACTS) {
                answer(number);
            } else {
                return false;
            }
            return true;
        case NOTES:
            return step_notes(key, number);
        case MACHINE_NOTES:
            if (key == 'b') {
                page_ = NOTES;
            } else if (number >= 0 && number < MACHINES_COUNT) {
                open_exhibit(number, true);
            } else {
                return false;
            }
            return true;
        case MEDIA:
            if (key == 'b') {
                page_ = ROOM;
            } else if (number >= 0 && number < MEDIA_COUNT) {
                medium_ = number;
                page_ = MACHINE;
            } else {
                return false;
            }
            return true;
        case MACHINE:
            if (key == 'b') {
                page_ = MEDIA;
            } else if (number >= 0 && number < MACHINES_COUNT) {
                computer_ = number;
                page_ = CONFIRM;
            } else {
                return false;
            }
            return true;
        case CONFIRM:
            if (key == 'b') {
                page_ = MACHINE;
            } else if (key == 'y' || key == '\r') {
                attach();
            } else {
                return false;
            }
            return true;
        default:
            return false;
    }
}

} // namespace hcm
