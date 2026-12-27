#ifndef CMS_CPP_HCM_MUSEUM_HPP
#define CMS_CPP_HCM_MUSEUM_HPP

/*
 * The rules of HCM, the museum mystery: rooms, topics for the notebook, computers to ask about, the
 * minutes left and the one attempt at attaching a medium. The rooms and tables come from the assets
 * (hcm_rooms.cmscene, hcm.cmdata).
 */

namespace hcm
{

enum Page {
    TITLE,
    BRIEF,
    ROOM,
    MAP,
    COMPUTERS,
    EXHIBIT,
    NOTES,
    MACHINE_NOTES,
    MEDIA,
    MACHINE,
    CONFIRM,
    RESULT
};

enum Ending { RUNNING = -1, WIN, WRONG_PAIR, WRONG_MEDIA, WRONG_MACHINE, CLOSED };

/* What was asked about a computer. */
enum Fact { SPECS = 0, TAKES = 1, PORTS = 2, FACTS = 3 };

const int MACHINE_LIMIT = 9;
const int SENTENCE_LIMIT = 160;

/* A line of text put together from parts; what does not fit is left out. */
class Sentence
{
  public:
    void clear()
    {
        length_ = 0;
        text_[0] = 0;
    }
    void add(const char *part)
    {
        while (*part && length_ < SENTENCE_LIMIT - 1) {
            text_[length_++] = *part++;
        }
        text_[length_] = 0;
    }
    const char *text() const
    {
        return text_;
    }

  private:
    char text_[SENTENCE_LIMIT];
    int length_;
};

/* The names and tables of the assets. */
int cases();
int places();
int machines();
int media();
int items();
int full_minutes();
const char *case_title(int file);
const char *case_brief(int file);
int case_machine(int file);
int case_medium(int file);
const char *place_title(int room);
const char *machine_label(int machine);
const char *medium_label(int medium);
const char *item_name(int item);

class Museum
{
  public:
    void start();
    /** A frame passed; the frame count picks the random case. */
    void tick()
    {
        ++ticks_;
    }
    /** A key, lower case; true when the picture changed. */
    bool step(int key);

    Page page() const
    {
        return page_;
    }
    Ending ending() const
    {
        return ending_;
    }
    int file() const
    {
        return case_;
    }
    int room() const
    {
        return room_;
    }
    int minutes() const
    {
        return minutes_;
    }
    int machine() const
    {
        return machine_;
    }
    int medium() const
    {
        return medium_;
    }
    int computer() const
    {
        return computer_;
    }
    const char *message() const
    {
        return message_;
    }
    /** The notebook entry being read and the page of the notebook. */
    int note() const
    {
        return note_;
    }
    int notes_page() const
    {
        return notes_page_;
    }
    bool collected(int item) const
    {
        return (seen_ & (1ul << item)) != 0;
    }
    int collected_count() const;
    const char *item_text(int item) const;
    bool asked(int machine, int fact) const
    {
        return (looked_[machine] & (1 << fact)) != 0;
    }
    bool visited(int machine) const
    {
        return looked_[machine] != 0;
    }
    /** The nth computer on show in this room, or -1. */
    int exhibit(int n) const;

    /* The topics of this room, in menu order. */
    int topics() const;
    const char *topic_name(int n) const;
    /** The topic's note is in the notebook. */
    bool topic_done(int n) const;
    /** Another note is needed first. */
    bool topic_locked(int n) const;

  private:
    void open_case(int file);
    void arrive(int room);
    bool spend(int cost);
    int topic_spot(int n) const;
    bool topic(int n);
    bool travel(int key);
    void answer(int fact);
    void open_exhibit(int machine, bool remote);
    void attach();
    bool step_room(int key, int number);
    bool step_notes(int key, int number);

    Page page_, back_;
    Ending ending_;
    int case_, room_, minutes_, note_, notes_page_;
    int machine_, medium_, computer_;
    bool remote_;
    unsigned char looked_[MACHINE_LIMIT];
    unsigned long seen_;
    unsigned short ticks_;
    const char *message_;
    Sentence answer_;
};

} // namespace hcm

#endif
