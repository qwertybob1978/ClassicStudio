/* Tests of the examples: the models alone, then the windows on the fake backend. */
#include "calculator_window.hpp"
#include "check.hpp"
#include "fake_backend.hpp"
#include "stopwatch_window.hpp"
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

int main()
{
    test_stopwatch_model();
    test_stopwatch_window();
    test_calculator_model();
    test_calculator_window();
    test_temperature();
    test_tasks();
    return check_report();
}
