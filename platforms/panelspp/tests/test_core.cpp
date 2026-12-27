/* Tests of the PanelsPP classes, run on the PC and under DOS. */
#include <limits.h>
#include "check.hpp"
#include "fake_backend.hpp"
#include "pp/window.hpp"

namespace
{

struct Counter {
    Counter() : count(0)
    {
    }
    void up()
    {
        ++count;
    }
    int count;
};

static void test_text()
{
    pp::Text<5> text("abc");

    text.append("defg");
    CHECK_TEXT(text.c_str(), "abcde");
    text.clear();
    text.append_number(7, 2);
    CHECK_TEXT(text.c_str(), "07");
    pp::Text<24> number;
    number.append_number(-305);
    CHECK_TEXT(number.c_str(), "-305");
    number.clear();
    number.append_number(LONG_MIN);
    CHECK(number.length() >= 11 && number.c_str()[0] == '-');
}

static void test_list()
{
    pp::List<int, 2> list;

    CHECK(list.add(1));
    CHECK(list.add(2));
    CHECK(!list.add(3));
    CHECK(list.remove_at(0));
    CHECK(!list.remove_at(5));
    CHECK(list.size() == 1 && list.at(0) == 2);
}

static void test_signal()
{
    Counter first, second;
    pp::Signal signal;

    signal.emit();
    CHECK(signal.connect(first, &Counter::up));
    CHECK(signal.connect(second, &Counter::up));
    signal.emit();
    CHECK(first.count == 1 && second.count == 1);
    signal.disconnect_all();
    signal.emit();
    CHECK(first.count == 1);
}

static void test_window()
{
    pp::FakeBackend backend;
    Counter clicks, toggles, ticks;
    pp::Window window(backend);

    CHECK(window.open("Test", 100, 50));
    pp::Label *label = window.add(new pp::Label(1, 2, "hello"));
    pp::Button *button = window.add(new pp::Button(pp::Rect(0, 10, 40, 12), "Go"));
    pp::CheckBox *box = window.add(new pp::CheckBox(pp::Rect(0, 24, 60, 12), "Loud"));

    CHECK(label != 0 && button != 0 && box != 0);
    button->clicked.connect(clicks, &Counter::up);
    box->toggled.connect(toggles, &Counter::up);

    label->set_text("hello");
    CHECK(backend.find("hello")->changes == 0); /* nothing changed: nothing to draw */
    label->set_text("bye");
    CHECK(backend.find("bye") != 0);

    CHECK(backend.click("Go"));
    CHECK(window.step());
    CHECK(clicks.count == 1);

    button->set_enabled(false);
    backend.click("Go");
    window.step();
    CHECK(clicks.count == 1);

    CHECK(backend.click("[ ] Loud"));
    window.step();
    CHECK(box->checked() && toggles.count == 1);
    CHECK(backend.find("[x] Loud") != 0);

    window.tick.connect(ticks, &Counter::up);
    window.set_tick_interval(100);
    window.step();
    CHECK(ticks.count == 1);

    backend.post(pp::Event::CLOSE);
    CHECK(!window.step());
    CHECK(backend.locks == 0 && !backend.unbalanced);
}

static void test_failure()
{
    pp::FakeBackend backend;
    pp::Window window(backend);

    CHECK(window.add(new pp::Label(0, 0, "early")) == 0); /* not open yet */
    CHECK(window.open("Test", 10, 10));
    backend.fail_create = true;
    CHECK(window.add(new pp::Label(0, 0, "no room")) == 0);
}

} // namespace

int main()
{
    test_text();
    test_list();
    test_signal();
    test_window();
    test_failure();
    return check_report();
}
