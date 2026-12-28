#ifndef CMS_PP_EX_CONTROL_PANEL_HPP
#define CMS_PP_EX_CONTROL_PANEL_HPP

/*
 * The settings of the desktop: what each row shows and what changing it does. The desktop itself is
 * behind ControlSystem, which the tests replace.
 */

#include "pp/text.hpp"

namespace control
{

typedef pp::Text<63> Line;

/** The values the Control Panel changes, as DWM.CFG keeps them. */
struct Settings {
    Settings()
        : clock12(false), pattern(0), sound(true), scheme(0), desktop(0), music_port(0),
          music_irq(-1), music_dma(-1)
    {
    }

    bool clock12;
    int pattern; /* 0 plain, 1 dots, 2 grey */
    bool sound;
    int scheme;
    int desktop; /* the colour behind the windows, 0 to 15 */
    int music_port;
    int music_irq; /* -1: automatic */
    int music_dma;
    pp::Text<13> music_card; /* a driver of the DOS tracker, or "blaster" */
};

class ControlSystem
{
  public:
    virtual ~ControlSystem()
    {
    }
    virtual void read(Settings &settings) = 0;
    /** Takes the settings over and saves them. */
    virtual void write(const Settings &settings) = 0;
    /** The background changed. */
    virtual void repaint() = 0;
    /** The scheme or the desktop's colour changed: apply it. */
    virtual void recolour() = 0;
    virtual void silence() = 0;
    virtual void next_device() = 0;
    virtual const char *device_name() = 0;
    virtual void test_sound() = 0;
    virtual bool mono() = 0;
    virtual const char *scheme_name(int scheme) = 0;
    virtual int schemes() = 0;
    /** The computer has PC sound cards to choose from. */
    virtual bool has_music_cards() = 0;
    /** Line 0 to 2 about the computer: processor, memory, display. */
    virtual void information(int line, Line &text) = 0;
};

class ControlPanel
{
  public:
    enum Item {
        CLOCK,
        BACKGROUND,
        SOUND,
        DEVICE,
        COLOURS,
        DESKTOP,
        TEST,
        MUSIC_CARD,
        MUSIC_PORT,
        MUSIC_IRQ,
        MUSIC_DMA,
        ITEMS
    };

    explicit ControlPanel(ControlSystem &system) : system_(system), selected_(0)
    {
        system_.read(settings_);
    }

    /** The rows shown: a machine without PC sound cards has no music rows. */
    int items() const
    {
        return system_.has_music_cards() ? ITEMS : MUSIC_CARD;
    }
    int selected() const
    {
        return selected_;
    }
    void select(int item)
    {
        if (item >= 0 && item < items()) {
            selected_ = item;
        }
    }
    void move(int by)
    {
        selected_ = (selected_ + by + items()) % items();
    }
    const Settings &settings() const
    {
        return settings_;
    }

    Line row(int item)
    {
        Line text(item == selected_ ? "> " : "  ");

        switch (item) {
        case CLOCK:
            text.append("Clock        ");
            text.append(settings_.clock12 ? "12 hours" : "24 hours");
            break;
        case BACKGROUND:
            text.append("Background   ");
            text.append(pattern_name(settings_.pattern));
            break;
        case SOUND:
            text.append("Sound        ");
            text.append(settings_.sound ? "on" : "off");
            break;
        case DEVICE:
            text.append("Sound device ");
            text.append(system_.device_name());
            break;
        case COLOURS:
            text.append("Colours      ");
            text.append(system_.mono() ? "black and white"
                                       : system_.scheme_name(settings_.scheme % system_.schemes()));
            break;
        case DESKTOP:
            text.append("Desktop      colour ");
            text.append_number(settings_.desktop);
            break;
        case TEST:
            text.append("Test sound");
            break;
        case MUSIC_CARD:
            text.append("Music card   ");
            text.append(card_name(card()));
            break;
        case MUSIC_PORT:
            text.append("Music port   ");
            if (settings_.music_port != 0) {
                append_hex(text, static_cast<unsigned>(settings_.music_port));
                text.append('h');
            } else {
                text.append("automatic");
            }
            break;
        default:
            text.append(item == MUSIC_IRQ ? "Music IRQ    " : "Music DMA    ");
            {
                int value = item == MUSIC_IRQ ? settings_.music_irq : settings_.music_dma;

                if (value >= 0) {
                    text.append_number(value);
                } else {
                    text.append("automatic");
                }
            }
            break;
        }
        return text;
    }

    /** Changes the selected setting to its next value and saves. */
    void change()
    {
        static const int PORTS[] = {0, 0x220, 0x240, 0x260, 0x280, 0x300, 0x330, 0x530};
        static const int IRQS[] = {-1, 2, 3, 5, 7, 9, 10, 11};
        static const int DMAS[] = {-1, 0, 1, 3};

        switch (selected_) {
        case CLOCK:
            settings_.clock12 = !settings_.clock12;
            break;
        case BACKGROUND:
            settings_.pattern = (settings_.pattern + 1) % 3;
            break;
        case SOUND:
            settings_.sound = !settings_.sound;
            if (!settings_.sound) {
                system_.silence();
            }
            break;
        case DEVICE:
            system_.next_device();
            break;
        case COLOURS:
            settings_.scheme = (settings_.scheme + 1) % system_.schemes();
            break;
        case DESKTOP:
            settings_.desktop = (settings_.desktop + 1) & 15;
            break;
        case MUSIC_CARD:
            settings_.music_card.assign(card_id((card() + 1) % cards()));
            break;
        case MUSIC_PORT:
            settings_.music_port = next_of(PORTS, 8, settings_.music_port);
            break;
        case MUSIC_IRQ:
            settings_.music_irq = next_of(IRQS, 8, settings_.music_irq);
            break;
        case MUSIC_DMA:
            settings_.music_dma = next_of(DMAS, 4, settings_.music_dma);
            break;
        default:
            system_.test_sound();
            return;
        }
        system_.write(settings_);
        if (selected_ == BACKGROUND) {
            system_.repaint();
        } else if (selected_ == COLOURS || selected_ == DESKTOP) {
            system_.recolour();
            system_.read(settings_); /* a scheme brings its own desktop colour */
        }
    }

  private:
    struct Card {
        const char *id;
        const char *name;
    };

    static const Card *card_list(int &count)
    {
        /* The driver ids of the DOS tracker (dossynth.c, dospcm.c), and BLASTER. */
        static const Card CARDS[] = {{"blaster", "BLASTER"},
                                     {"sb16", "Sound Blaster 16"},
                                     {"sbprov2", "Sound Blaster Pro"},
                                     {"sb2.0", "Sound Blaster 2.0"},
                                     {"sb", "Sound Blaster 1.x"},
                                     {"es1371", "Ensoniq PCI"},
                                     {"wss", "Windows Sound Sys"},
                                     {"gus", "Gravis Ultrasound"},
                                     {"opl3", "OPL3 FM"},
                                     {"adlib", "AdLib OPL2"},
                                     {"cms", "Game Blaster"},
                                     {"pssj", "Tandy/PCjr"},
                                     {"ps1", "PS/1 audio"},
                                     {"mmb", "Music Board"},
                                     {"ssi2001", "SSI-2001 SID"},
                                     {"mpu401", "MIDI MPU-401"},
                                     {"speaker-tone", "PC speaker"}};

        count = static_cast<int>(sizeof CARDS / sizeof CARDS[0]);
        return CARDS;
    }
    static int cards()
    {
        int count;

        card_list(count);
        return count;
    }
    static const char *card_id(int index)
    {
        int count;

        return card_list(count)[index].id;
    }
    static const char *card_name(int index)
    {
        int count;

        return card_list(count)[index].name;
    }
    /* The card of the settings; an unknown one counts as the first. */
    int card() const
    {
        for (int i = 0; i < cards(); ++i) {
            if (settings_.music_card.equals(card_id(i))) {
                return i;
            }
        }
        return 0;
    }
    /* The value after this one in a list; the first after the last and for one that is not in it. */
    static int next_of(const int *list, int count, int value)
    {
        for (int i = 0; i < count; ++i) {
            if (list[i] == value) {
                return list[(i + 1) % count];
            }
        }
        return list[0];
    }
    static const char *pattern_name(int pattern)
    {
        static const char *const NAMES[3] = {"plain", "dots", "grey"};

        return NAMES[pattern % 3];
    }
    static void append_hex(Line &text, unsigned value)
    {
        char digits[8];
        int count = 0;

        do {
            digits[count++] = "0123456789ABCDEF"[value % 16];
            value /= 16;
        } while (value != 0 && count < 8);
        while (count > 0) {
            text.append(digits[--count]);
        }
    }

    ControlSystem &system_;
    Settings settings_;
    int selected_;
};

} // namespace control

#endif
