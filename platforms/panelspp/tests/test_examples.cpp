/* Tests of the examples: the models alone, then the windows on the fake backend. */
#include "calculator_window.hpp"
#include "check.hpp"
#include "clock_window.hpp"
#include "fake_backend.hpp"
#include "mixer_window.hpp"
#include "stopwatch_window.hpp"
#include "taskman_window.hpp"
#include "tasks_window.hpp"
#include "temperature_window.hpp"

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
        static const char *const names[] = { "clock", "Shell", "IDLE" };
        static const unsigned long numbers[] = { 3, 1, 2 };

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

int main()
{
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
