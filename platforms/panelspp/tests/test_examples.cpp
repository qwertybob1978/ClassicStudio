/* Tests of the examples: the models alone, then the windows on the fake backend. */
#include "calculator_window.hpp"
#include "check.hpp"
#include "clock_window.hpp"
#include "control_window.hpp"
#include "deck_window.hpp"
#include "fake_backend.hpp"
#include "files_window.hpp"
#include "link_window.hpp"
#include "mixer_window.hpp"
#include "sheet_window.hpp"
#include "stopwatch_window.hpp"
#include "taskman_window.hpp"
#include "tasks_window.hpp"
#include "temperature_window.hpp"
#include "tracker_window.hpp"

namespace
{

static void test_stopwatch_model()
{
    stopwatch::Stopwatch watch;

    CHECK(!watch.lap(5));
    watch.toggle(1000);
    CHECK(watch.elapsed(1500) == 500);
    watch.toggle(2000);
    CHECK(watch.elapsed(9999) == 1000);
    watch.toggle(3000);
    for (int i = 1; i <= 4; ++i) {
        CHECK(watch.lap(3000 + i * 100ul));
    }
    CHECK(watch.laps() == 3);
    CHECK(watch.lap_time(0) == 1200 && watch.lap_time(2) == 1400);
    CHECK(watch.lap_time(3) == 0);
    watch.reset();
    CHECK(!watch.running() && watch.elapsed(5000) == 0 && watch.laps() == 0);
}

static void test_stopwatch_window()
{
    pp::FakeBackend backend;
    stopwatch::StopwatchWindow window(backend);

    CHECK(window.start());
    CHECK(backend.find("00:00.0") != 0);
    backend.click("Start");
    window.step();
    CHECK(backend.find("Stop") != 0);
    window.step(); /* no event: the clock moves by one tick */
    CHECK(backend.find("00:00.1") != 0);
    backend.click("Lap");
    window.step();
    CHECK(backend.find("Lap 1  00:00.1") != 0);
    backend.click("Reset");
    window.step();
    CHECK(backend.find("Start") != 0 && backend.find("00:00.0") != 0);
}

static long type_keys(calculator::Calculator &model, const char *keys)
{
    while (*keys != '\0') {
        model.press(*keys++);
    }
    return model.display();
}

static void test_calculator_model()
{
    calculator::Calculator model;

    CHECK(type_keys(model, "12+30=") == 42);
    CHECK(type_keys(model, "C9/0=") == 0);
    CHECK(type_keys(model, "C2+3*4=") == 20);
    CHECK(type_keys(model, "C5-+2=") == 7);
    CHECK(type_keys(model, "C1234567890") == 123456789L);
    CHECK(!model.press('z'));
}

static void test_calculator_window()
{
    pp::FakeBackend backend;
    calculator::CalculatorWindow window(backend);

    CHECK(window.start());
    backend.click("7");
    window.step();
    backend.click("*");
    window.step();
    backend.post(pp::Event::KEY, '6');
    window.step();
    backend.post(pp::Event::KEY, 13);
    window.step();
    CHECK(backend.find("42") != 0);
}

static void test_temperature()
{
    CHECK(temperature::Temperature(500).celsius() == 120);
    CHECK(temperature::Temperature(37).fahrenheit_tenths() == 986);

    pp::FakeBackend backend;
    temperature::TemperatureWindow window(backend);

    CHECK(window.start());
    CHECK(backend.find("Fahrenheit  68.0") != 0);
    backend.click("Boiling");
    window.step();
    CHECK(backend.find("Kelvin      373.15") != 0);
    CHECK(backend.slide(-40));
    window.step();
    CHECK(backend.find("Fahrenheit  -40.0") != 0);
}

static void test_tasks()
{
    pp::FakeBackend backend;
    tasks::TasksWindow window(backend);

    CHECK(window.start());
    CHECK(backend.find("0 of 4 done") != 0);
    backend.click("[ ] Write a test");
    window.step();
    CHECK(backend.find("1 of 4 done") != 0);
    backend.click("Clear");
    window.step();
    CHECK(backend.find("0 of 4 done") != 0);
    CHECK(backend.find("[ ] Write a test") != 0);
}

} // namespace

static void test_clock()
{
    CHECK_TEXT(wallclock::Clock::time_text(0).c_str(), "00:00:00");
    CHECK_TEXT(wallclock::Clock::time_text(86400ul + 3723ul).c_str(), "01:02:03");

    pp::FakeBackend backend;
    wallclock::ClockWindow window(backend);

    backend.time = 500;
    backend.seconds_of_day = 45296;
    CHECK(window.start());
    CHECK(backend.find("12:34:56") != 0 && backend.find("up 0 s") != 0);
    backend.seconds_of_day = 45298;
    window.step();
    window.step();
    window.step();
    window.step();
    CHECK(backend.find("12:34:58") != 0 && backend.find("up 2 s") != 0);
}

static void test_mixer()
{
    mixer::Colour colour;

    CHECK_TEXT(colour.describe().c_str(), "R 32  G 160  B 224  #20A0E0");
    colour.set_part(mixer::Colour::RED, 999);
    colour.set_part(mixer::Colour::GREEN, -1);
    CHECK(colour.part(mixer::Colour::RED) == 255 && colour.part(mixer::Colour::GREEN) == 0);
    CHECK(colour.nearest(false) == pp::FUCHSIA);
    CHECK(colour.nearest(true) == pp::BLACK);

    pp::FakeBackend backend;
    mixer::MixerWindow window(backend);

    CHECK(window.start());
    CHECK(backend.find("R 32  G 160  B 224  #20A0E0") != 0);
    CHECK(backend.slide(255));
    window.step();
    CHECK(backend.find("R 255  G 160  B 224  #FFA0E0") != 0);
}

/** A system of three tasks whose times the test sets. */
class FakeTasks : public taskman::TaskSystem
{
  public:
    FakeTasks() : total(0), ended(0), shown(0), messages(0)
    {
        times[0] = times[1] = times[2] = 0;
    }

    virtual int read(taskman::TaskInfo *rows, int capacity, unsigned long &sum)
    {
        static const char *const names[] = {"clock", "Shell", "IDLE"};
        static const unsigned long numbers[] = {3, 1, 2};

        CHECK(capacity >= 3);
        for (int i = 0; i < 3; ++i) {
            rows[i].id = names[i];
            rows[i].number = numbers[i];
            rows[i].name.assign(names[i]);
            rows[i].state = 2;
            rows[i].priority = 1;
            rows[i].run_time = times[i];
            rows[i].stack_free = 100;
            rows[i].idle = i == 2;
        }
        sum = total;
        return 3;
    }
    virtual bool command(const void *id, bool end)
    {
        if (id == 0) {
            return false;
        }
        ++(end ? ended : shown);
        return true;
    }
    virtual void memory(taskman::Line &line)
    {
        line.assign("Free 100K");
    }
    virtual void message(const char *text)
    {
        (void)text;
        ++messages;
    }

    unsigned long times[3];
    unsigned long total;
    int ended;
    int shown;
    int messages;
};

static void test_task_manager()
{
    FakeTasks system;
    taskman::TaskMonitor monitor;

    monitor.refresh(system);
    CHECK(monitor.count() == 3);
    CHECK_TEXT(monitor.task(0).name.c_str(), "Shell");
    system.total = 1000;
    system.times[0] = 100;
    system.times[2] = 660;
    monitor.refresh(system);
    CHECK(monitor.share(2) == 9);
    CHECK(monitor.busy() == 40);
    CHECK_TEXT(monitor.row_text(2).c_str(), " clock       blocked    1    9    100");
    CHECK_TEXT(monitor.row_text(3).c_str(), "");
    CHECK(monitor.selected_row() == -1);
    monitor.move(1);
    CHECK(monitor.selected_row() == 0);
    monitor.move(-1);
    CHECK(monitor.selected_row() == 2);
    CHECK_TEXT(monitor.load_text().c_str(), "3 tasks, processor 40% busy");

    pp::FakeBackend backend;
    taskman::TaskManagerWindow window(backend, system);

    CHECK(window.start());
    backend.click("End task");
    window.step();
    CHECK(system.messages == 1);
    backend.post_at(pp::Event::CLICK, 10, taskman::TaskManagerWindow::LIST_Y + 1);
    window.step();
    backend.post(pp::Event::KEY, taskman::TaskManagerWindow::KEY_ENTER);
    window.step();
    CHECK(system.shown == 1);
    backend.post(pp::Event::KEY, taskman::TaskManagerWindow::KEY_DELETE);
    window.step();
    CHECK(system.ended == 1);
}

/** A file system of a few entries in memory. */
class FakeFiles : public files::FileSystem
{
  public:
    enum { NODES = 16 };

    FakeFiles() : count(0)
    {
        add("C:\\WORK", files::DIRECTORY);
        add("C:\\WORK\\B.TXT", 0);
        add("C:\\WORK\\SUB", files::DIRECTORY);
        add("C:\\WORK\\SUB\\A.TXT", 0);
        add("C:\\DEST", files::DIRECTORY);
    }

    void add(const char *path, unsigned attribute)
    {
        CHECK(count < NODES);
        paths[count].assign(path);
        bits[count] = attribute;
        ++count;
    }
    int find(const char *path) const
    {
        for (int i = 0; i < count; ++i) {
            if (paths[i].equals(path)) {
                return i;
            }
        }
        return -1;
    }
    bool has(const char *path) const
    {
        return find(path) >= 0;
    }

    virtual bool drive_exists(int drive)
    {
        return drive == 3;
    }
    virtual void current_directory(files::Path &directory)
    {
        directory.assign("C:\\");
    }
    virtual bool find_first(const char *pattern, files::Found &found)
    {
        files::Path folder;

        for (const char *p = pattern; p < pattern + strlen(pattern) - 3; ++p) {
            folder.append(*p);
        }
        memcpy(found.state, folder.c_str(), 60);
        found.state[63] = 0;
        return search(0, found);
    }
    virtual bool find_next(files::Found &found)
    {
        return search(found.state[63] + 1, found);
    }
    virtual bool attributes(const char *path, unsigned &attribute)
    {
        int at = find(path);

        if (at < 0) {
            return false;
        }
        attribute = bits[at];
        return true;
    }
    virtual void canonical(const char *path, files::Path &result)
    {
        result.assign(path);
    }
    virtual bool remove_file(const char *path)
    {
        return erase(path);
    }
    virtual bool remove_directory(const char *path)
    {
        return erase(path);
    }
    virtual bool make_directory(const char *path)
    {
        add(path, files::DIRECTORY);
        return true;
    }
    virtual bool copy_file(const char *source, const char *target, files::CopyProgress &progress)
    {
        if (!has(source) || !progress.keep_going()) {
            return false;
        }
        if (!has(target)) {
            add(target, 0);
        }
        return true;
    }

    files::Path paths[NODES];
    unsigned bits[NODES];
    int count;

  private:
    /* The entry at or after index "from" that lies directly in the folder of the search. */
    bool search(int from, files::Found &found)
    {
        size_t length = strlen(found.state);

        for (int i = from; i < count; ++i) {
            const char *path = paths[i].c_str();
            size_t skip = found.state[length - 1] == '\\' ? length : length + 1;

            if (strncmp(path, found.state, length) == 0 && strlen(path) > skip &&
                strchr(path + skip, '\\') == 0) {
                found.name.assign(path + skip);
                found.attribute = bits[i];
                found.size = 12;
                found.date = (46u << 9) | (7u << 5) | 9u;
                found.state[63] = static_cast<char>(i);
                return true;
            }
        }
        return false;
    }

    bool erase(const char *path)
    {
        int at = find(path);

        if (at < 0) {
            return false;
        }
        for (--count; at < count; ++at) {
            paths[at] = paths[at + 1];
            bits[at] = bits[at + 1];
        }
        return true;
    }
};

static void test_file_manager()
{
    static FakeFiles disk;
    static pp::FakeBackend backend;
    static files::FilesWindow window(backend, disk);

    CHECK(window.start());
    CHECK(window.model().count() == 2);
    CHECK_TEXT(window.model().row_text(0).c_str(), "DEST              <folder>");
    CHECK_TEXT(window.model().status(), "2 items");
    /* Into WORK: folders come first. */
    backend.post(pp::Event::KEY, files::FilesWindow::KEY_DOWN);
    backend.post(pp::Event::KEY, files::FilesWindow::KEY_ENTER);
    window.step();
    window.step();
    CHECK_TEXT(window.model().directory(), "C:\\WORK");
    CHECK_TEXT(window.model().row_text(1).c_str(), "B.TXT                12  09-07-26");
    /* Copy SUB, paste it into DEST. */
    backend.click_icon(pp::ICON_COPY);
    window.step();
    CHECK_TEXT(window.model().status(), "Copied SUB: open a folder and Paste");
    backend.click_icon(pp::ICON_PASTE);
    window.step();
    CHECK_TEXT(window.model().status(), "It is in this folder already");
    backend.click_icon(pp::ICON_UP);
    backend.post(pp::Event::KEY, files::FilesWindow::KEY_HOME);
    backend.post(pp::Event::KEY, files::FilesWindow::KEY_ENTER);
    backend.click_icon(pp::ICON_PASTE);
    for (int i = 0; i < 4; ++i) {
        window.step();
    }
    CHECK_TEXT(window.model().status(), "Pasted");
    CHECK(disk.has("C:\\DEST\\SUB\\A.TXT"));
    /* Pasting again asks first. */
    backend.click_icon(pp::ICON_PASTE);
    window.step();
    CHECK_TEXT(window.model().status(), "Replace files in SUB?");
    backend.click("No");
    window.step();
    CHECK_TEXT(window.model().status(), "Nothing pasted");
    /* Delete the copy, with all in it. */
    backend.click_icon(pp::ICON_DELETE);
    window.step();
    CHECK_TEXT(window.model().status(), "Delete SUB and all in it?");
    backend.post(pp::Event::KEY, 'y');
    window.step();
    CHECK_TEXT(window.model().status(), "Deleted");
    CHECK(!disk.has("C:\\DEST\\SUB") && !disk.has("C:\\DEST\\SUB\\A.TXT"));
    backend.click_icon(pp::ICON_DRIVE);
    window.step();
    CHECK_TEXT(window.model().row_text(0).c_str(), "Drive C:");
}

/** An engine with three songs that only remembers what it was told. */
class FakeMusic : public deck::MusicEngine
{
  public:
    FakeMusic()
        : attached(false), song(-1), playing(deck::STOPPED), loud(40), again(false), place(0),
          time(0)
    {
    }

    virtual void attach()
    {
        attached = true;
    }
    virtual int count()
    {
        return 3;
    }
    virtual const char *title(int index)
    {
        static const char *const names[] = {"Intro", "March", "Coda"};

        return names[index];
    }
    virtual int current()
    {
        return song;
    }
    virtual bool load(int index)
    {
        song = index;
        return true;
    }
    virtual void play()
    {
        playing = deck::PLAYING;
    }
    virtual void pause()
    {
        playing = playing == deck::PAUSED ? deck::PLAYING : deck::PAUSED;
    }
    virtual void stop()
    {
        playing = deck::STOPPED;
    }
    virtual deck::State state()
    {
        return playing;
    }
    virtual void step(int delta)
    {
        song = (song + delta + 3) % 3;
    }
    virtual void seek(int order)
    {
        place = order;
    }
    virtual int orders()
    {
        return 8;
    }
    virtual int volume()
    {
        return loud;
    }
    virtual void set_volume(int volume)
    {
        loud = volume < 0 ? 0 : volume > 64 ? 64 : volume;
    }
    virtual bool repeat()
    {
        return again;
    }
    virtual void set_repeat(bool repeat)
    {
        again = repeat;
    }
    virtual void listen(deck::Sound &sound)
    {
        sound.order = place;
        sound.level[0] = 40;
        sound.pitch[0] = 50 * 16;
    }
    virtual unsigned long seconds()
    {
        return time;
    }
    virtual const char *message()
    {
        return "";
    }

    bool attached;
    int song;
    deck::State playing;
    int loud;
    bool again;
    int place;
    unsigned long time;
};

static void test_tune_deck()
{
    FakeMusic music;
    pp::FakeBackend backend;
    deck::DeckWindow window(backend, music);

    CHECK(window.start());
    CHECK(music.attached);
    backend.post(pp::Event::KEY, deck::DeckWindow::KEY_DOWN);
    backend.post(pp::Event::KEY, deck::DeckWindow::KEY_ENTER);
    window.step();
    window.step();
    CHECK(music.song == 1 && music.playing == deck::PLAYING);
    music.time = 75;
    window.step();
    CHECK(window.model().seconds() == 75);
    CHECK(window.model().bar(5) == 40 && window.model().bar(4) == 20 && window.model().bar(9) == 0);
    CHECK_TEXT(deck::Display::tape_label(music).c_str(), "2. March");
    backend.click_icon(pp::ICON_PAUSE);
    window.step();
    CHECK(music.playing == deck::PAUSED);
    backend.click_icon(pp::ICON_PLAY);
    window.step();
    CHECK(music.playing == deck::PLAYING);
    backend.post_at(pp::Event::CLICK, deck::VOLUME_X + 18 + 63, deck::BUTTON_Y + 5);
    window.step();
    CHECK(music.loud == 64);
    /* A click on another song selects it, a second one plays it. */
    backend.post_at(pp::Event::CLICK, 20, deck::LIST_Y + 1 + 2 * deck::ITEM_H);
    window.step();
    CHECK(window.model().chosen() == 2 && music.song == 1);
    backend.post_at(pp::Event::CLICK, 20, deck::LIST_Y + 1 + 2 * deck::ITEM_H);
    window.step();
    CHECK(music.song == 2);
    backend.post(pp::Event::KEY, 'r');
    window.step();
    CHECK(music.again);
}

class FakeSheetHost : public spreadsheet::SheetHost
{
  public:
    FakeSheetHost() : messages(0), open_files(0)
    {
    }
    virtual void message(const char *text)
    {
        (void)text;
        ++messages;
    }
    virtual void begin_file()
    {
        ++open_files;
    }
    virtual void end_file()
    {
        --open_files;
    }

    int messages;
    int open_files;
};

static void keys(pp::FakeBackend &backend, spreadsheet::SheetWindow &window, const char *text)
{
    while (*text != '\0') {
        backend.post(pp::Event::KEY, *text++);
        window.step();
    }
}

static void key(pp::FakeBackend &backend, spreadsheet::SheetWindow &window, int code)
{
    backend.post(pp::Event::KEY, code);
    window.step();
}

static void test_spreadsheet()
{
    typedef spreadsheet::SheetWindow Sheet;
    FakeSheetHost host;
    pp::FakeBackend backend;
    Sheet window(backend, host);

    CHECK(window.start());
    CHECK(backend.find("A1") != 0 && backend.find("Item") != 0);
    /* D6 is the sum of the three lines. */
    key(backend, window, Sheet::KEY_RIGHT);
    key(backend, window, Sheet::KEY_RIGHT);
    key(backend, window, Sheet::KEY_RIGHT);
    for (int i = 0; i < 5; ++i) {
        key(backend, window, Sheet::KEY_DOWN);
    }
    CHECK(backend.find("D6") != 0 && backend.find("=SUM(D2:D4)") != 0);
    CHECK(ss_to_int(ss_value(3, 5)) == 33);
    /* Type a number over B2 and see the total follow. */
    key(backend, window, Sheet::KEY_HOME);
    key(backend, window, Sheet::KEY_DOWN);
    key(backend, window, Sheet::KEY_RIGHT);
    keys(backend, window, "12x");
    key(backend, window, Sheet::KEY_BACKSPACE);
    CHECK(backend.find("12_") != 0);
    key(backend, window, Sheet::KEY_ENTER);
    CHECK(ss_to_int(ss_value(1, 1)) == 12 && ss_to_int(ss_value(3, 5)) == 34);
    CHECK(window.editor().row() == 2);
    /* Copy the count and paste it lower. */
    key(backend, window, Sheet::KEY_CTRL_C);
    key(backend, window, Sheet::KEY_DOWN);
    key(backend, window, Sheet::KEY_CTRL_V);
    CHECK(ss_to_int(ss_value(1, 3)) == 3);
    /* The sum of the numbers above an empty cell. */
    key(backend, window, Sheet::KEY_DOWN);
    CHECK(backend.click_icon(pp::ICON_SUM));
    window.step();
    CHECK(ss_to_int(ss_value(1, 4)) == 18);
    /* Save, clear, open. */
    key(backend, window, Sheet::KEY_CTRL_S);
    CHECK(backend.find("Save") != 0 && backend.find("SHEET.SHT_") != 0);
    for (int i = 0; i < 9; ++i) {
        key(backend, window, Sheet::KEY_BACKSPACE);
    }
    keys(backend, window, "pp_test.sht");
    key(backend, window, Sheet::KEY_ENTER);
    CHECK(backend.click_icon(pp::ICON_NEW));
    window.step();
    CHECK(ss_kind(0, 0) == SS_EMPTY);
    key(backend, window, Sheet::KEY_CTRL_O);
    key(backend, window, Sheet::KEY_ENTER);
    CHECK(ss_to_int(ss_value(1, 4)) == 18);
    CHECK(host.messages == 0 && host.open_files == 0);
    remove("pp_test.sht");
}

namespace
{

class FakeControl : public control::ControlSystem
{
  public:
    FakeControl() : writes(0), repaints(0), recolours(0), silences(0), tests(0), device(0)
    {
    }
    virtual void read(control::Settings &out)
    {
        out = stored;
    }
    virtual void write(const control::Settings &in)
    {
        stored = in;
        ++writes;
    }
    virtual void repaint()
    {
        ++repaints;
    }
    virtual void recolour()
    {
        ++recolours;
    }
    virtual void silence()
    {
        ++silences;
    }
    virtual void next_device()
    {
        device ^= 1;
    }
    virtual const char *device_name()
    {
        return device ? "Sound Blaster" : "PC speaker";
    }
    virtual void test_sound()
    {
        ++tests;
    }
    virtual bool mono()
    {
        return false;
    }
    virtual const char *scheme_name(int scheme)
    {
        return scheme ? "other" : "standard";
    }
    virtual int schemes()
    {
        return 2;
    }
    virtual bool has_music_cards()
    {
        return true;
    }
    virtual void information(int line, control::Line &text)
    {
        text.assign(line == 0 ? "Processor test" : "more");
    }

    control::Settings stored;
    int writes, repaints, recolours, silences, tests, device;
};

static void test_control_model()
{
    FakeControl system;
    control::ControlPanel panel(system);

    CHECK_TEXT(panel.row(control::ControlPanel::CLOCK).c_str(), "> Clock        24 hours");
    panel.change();
    CHECK_TEXT(panel.row(control::ControlPanel::CLOCK).c_str(), "> Clock        12 hours");
    CHECK(system.stored.clock12 && system.writes == 1);
    panel.move(1);
    panel.change();
    CHECK(system.stored.pattern == 1 && system.repaints == 1);
    panel.move(1);
    panel.change();
    CHECK(!system.stored.sound && system.silences == 1);
    panel.select(control::ControlPanel::TEST);
    panel.change();
    CHECK(system.tests == 1 && system.writes == 3);
    panel.select(control::ControlPanel::COLOURS);
    panel.change();
    CHECK_TEXT(panel.row(control::ControlPanel::COLOURS).c_str(), "> Colours      other");
    CHECK(system.recolours == 1);
    panel.select(control::ControlPanel::MUSIC_CARD);
    panel.change();
    CHECK(system.stored.music_card.equals("sb16"));
    panel.select(control::ControlPanel::MUSIC_PORT);
    panel.change();
    CHECK_TEXT(panel.row(control::ControlPanel::MUSIC_PORT).c_str(), "> Music port   220h");
    panel.select(control::ControlPanel::MUSIC_DMA);
    panel.change();
    CHECK(system.stored.music_dma == 0);
    panel.move(1);
    CHECK(panel.selected() == control::ControlPanel::CLOCK);
}

static void test_control_window()
{
    pp::FakeBackend backend;
    FakeControl system;
    control::ControlWindow window(backend, system);

    CHECK(window.start());
    CHECK(backend.find("> Clock        24 hours") != 0);
    CHECK(backend.find("Processor test") != 0);
}

} // namespace

namespace
{

class FakeTracker : public tracker::TrackerEngine
{
  public:
    FakeTracker() : song(-1), now(tracker::STOPPED), level_volume(64), sought(0), muted(-1)
    {
    }
    virtual void attach()
    {
    }
    virtual int count()
    {
        return 3;
    }
    virtual const char *title(int index)
    {
        return index == 0 ? "First" : index == 1 ? "Second" : "Third";
    }
    virtual int current()
    {
        return song;
    }
    virtual bool load(int index)
    {
        song = index;
        return true;
    }
    virtual void play()
    {
        now = tracker::PLAYING;
    }
    virtual void pause()
    {
        now = now == tracker::PLAYING ? tracker::PAUSED : tracker::PLAYING;
    }
    virtual void stop()
    {
        now = tracker::STOPPED;
    }
    virtual tracker::State state()
    {
        return now;
    }
    virtual void step(int delta)
    {
        song = (song + delta + 3) % 3;
    }
    virtual void seek(int order)
    {
        sought = order;
    }
    virtual void toggle_mute(int track)
    {
        muted = track;
    }
    virtual int volume()
    {
        return level_volume;
    }
    virtual void set_volume(int volume)
    {
        level_volume = volume;
    }
    virtual unsigned long view(tracker::Position &position)
    {
        position.order = 2;
        position.pattern = 1;
        position.row = 5;
        position.speed = 6;
        position.level[0] = 64;
        return 100;
    }
    virtual unsigned long seconds()
    {
        return 65;
    }
    virtual int tracks()
    {
        return 12;
    }
    virtual int orders()
    {
        return 16;
    }
    virtual const char *track_name(int)
    {
        return "Lead";
    }
    virtual int rows(int)
    {
        return 64;
    }
    virtual void cell(int, int, int, char *text)
    {
        strcpy(text, "C-4 01 ...");
    }
    virtual const char *device()
    {
        return "speaker";
    }
    virtual const char *message()
    {
        return "";
    }

    int song;
    tracker::State now;
    int level_volume, sought, muted;
};

static void test_tracker_model()
{
    FakeTracker engine;
    tracker::TrackerModel model(engine);
    typedef tracker::TrackerModel Model;

    model.key(' '); /* stopped: play */
    CHECK(engine.now == tracker::PLAYING);
    model.key(' ');
    CHECK(engine.now == tracker::PAUSED);
    model.key('s');
    CHECK(engine.now == tracker::STOPPED);
    CHECK(model.listen());
    CHECK(!model.listen());
    model.key('+');
    CHECK(engine.sought == 3);
    model.key('<');
    CHECK(engine.level_volume == 56);
    model.key('3');
    CHECK(engine.muted == 2);
    model.key('0');
    CHECK(engine.muted == 9);
    engine.song = 0;
    CHECK(model.channels_shown() == 6);
    model.key(Model::KEY_RIGHT);
    CHECK(model.first_channel() == 1);
    model.click(tracker::NUMBER_W + tracker::CHANNEL_W + 1, tracker::HEAD_Y);
    CHECK(engine.muted == 2);
    engine.song = 0;
    model.key('l');
    CHECK(model.listing() && model.chosen() == 0);
    model.key(Model::KEY_UP);
    CHECK(model.chosen() == 2);
    model.scroll_list(2);
    CHECK(model.top() == 1);
    model.key(Model::KEY_ENTER);
    CHECK(!model.listing() && engine.song == 2 && engine.now == tracker::PLAYING);
    model.act(tracker::LIST);
    model.click(0, tracker::HEAD_Y + 2 + tracker::ROW_H);
    CHECK(engine.song == 1);
    model.set_width(100);
    CHECK(model.channels_shown() == 1);
}

static void test_tracker_window()
{
    pp::FakeBackend backend;
    FakeTracker engine;
    tracker::TrackerWindow window(backend, engine);

    CHECK(window.start());
    CHECK(engine.song == 0);
    CHECK(window.model().position().row == 5);
}

} // namespace

namespace
{

class FakeLink : public link::LinkSystem
{
  public:
    FakeLink() : opened(0), closed(0), baud(0), have_port(true), discarded(0), kept(0)
    {
    }
    virtual bool open_port(int, unsigned long speed)
    {
        baud = speed;
        if (have_port) {
            ++opened;
        }
        return have_port;
    }
    virtual void close_port()
    {
        ++closed;
    }
    virtual bool receive(unsigned char &)
    {
        return false;
    }
    virtual void send(const unsigned char *, unsigned int)
    {
    }
    virtual bool file_create()
    {
        return true;
    }
    virtual bool file_write(const unsigned char *, unsigned int)
    {
        return true;
    }
    virtual bool file_keep(const char *)
    {
        ++kept;
        return true;
    }
    virtual void file_discard()
    {
        ++discarded;
    }
    virtual bool memory_read(unsigned long, unsigned char *, unsigned int)
    {
        return false;
    }
    virtual bool memory_write(unsigned long, const unsigned char *, unsigned int)
    {
        return false;
    }

    int opened, closed;
    unsigned long baud;
    bool have_port;
    int discarded, kept;
};

static void test_link_session()
{
    FakeLink system;
    link::LinkSession session(system);
    const int last = link::LinkSession::LOG_LINES - 1;
    static const unsigned char data[4] = {1, 2, 3, 4};

    CHECK(session.next_speed() && session.speed() == 19200ul);
    CHECK(session.next_port() && session.port() == 2);
    session.toggle();
    CHECK(session.running() && system.opened == 1 && system.baud == 19200ul);
    CHECK_TEXT(session.line(last).c_str(), "COM2 at 19200, 8N1");
    CHECK_TEXT(session.status(), "Listening: connect from the IDE");
    CHECK(!session.next_port() && session.port() == 2);
    session.serve();
    CHECK(session.file_begin("TOOLONGNAME.EXE", 4) == RL_INVALID);
    CHECK(session.file_begin("..\\A.EXE", 4) == RL_INVALID);
    CHECK(session.file_begin("GAME.EXE", 4) == RL_OK);
    CHECK(session.file_write(data, 4) == RL_OK);
    CHECK(session.file_commit() == RL_OK && system.kept == 1);
    CHECK_TEXT(session.line(last).c_str(), "Saved GAME.EXE (4 bytes)");
    CHECK(session.file_begin("B.DAT", 9) == RL_OK);
    session.toggle(); /* stopping throws the half file away */
    CHECK(!session.running() && system.closed == 1 && system.discarded == 1);
    system.have_port = false;
    session.toggle();
    CHECK(!session.running());
    CHECK_TEXT(session.line(last).c_str(), "This computer has no COM2");
}

static void test_link_window()
{
    pp::FakeBackend backend;
    FakeLink system;
    link::LinkWindow window(backend, system);

    CHECK(window.start());
    CHECK(backend.find("COM1") != 0 && backend.find("9600") != 0);
    backend.click("COM1");
    window.step();
    CHECK(backend.find("COM2") != 0);
}

} // namespace

int main()
{
    test_link_session();
    test_link_window();
    test_tracker_model();
    test_tracker_window();
    test_control_model();
    test_control_window();
    test_spreadsheet();
    test_tune_deck();
    test_file_manager();
    test_clock();
    test_mixer();
    test_task_manager();
    test_stopwatch_model();
    test_stopwatch_window();
    test_calculator_model();
    test_calculator_window();
    test_temperature();
    test_tasks();
    return check_report();
}
