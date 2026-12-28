// Chapter 16: a window with a label and two buttons, tested against the fake backend.
#include "cpptest.hpp"
#include "fake_backend.hpp"
#include "pp/window.hpp"

namespace
{

class TallyWindow : public pp::Window
{
  public:
    explicit TallyWindow(pp::Backend &backend) : pp::Window(backend), count_(0), label_(0)
    {
    }
    bool start()
    {
        if (!open("Tally", 120, 60)) return false;
        label_ = add(new pp::Label(8, 4, "0"));
        pp::Button *more = add(new pp::Button(pp::Rect(8, 20, 48, 16), "Add"));
        pp::Button *clear = add(new pp::Button(pp::Rect(60, 20, 48, 16), "Clear"));
        return label_ != 0 && more != 0 && clear != 0 &&
               more->clicked.connect(*this, &TallyWindow::on_add) &&
               clear->clicked.connect(*this, &TallyWindow::on_clear);
    }

  private:
    void on_add()
    {
        ++count_;
        show();
    }
    void on_clear()
    {
        count_ = 0;
        show();
    }
    void show()
    {
        pp::Text<pp::Label::CAPACITY> line;
        line.append_number(count_);
        label_->set_text(line.c_str());
    }

    int count_;
    pp::Label *label_;
};

void the_buttons_change_the_label()
{
    pp::FakeBackend backend;
    TallyWindow window(backend);
    CHECK(window.start());
    CHECK(backend.click("Add"));
    CHECK(window.step());
    CHECK(backend.click("Add"));
    CHECK(window.step());
    CHECK(backend.find("2") != 0);
    CHECK(backend.click("Clear"));
    CHECK(window.step());
    CHECK(backend.find("0") != 0);
}

void no_memory_is_reported()
{
    pp::FakeBackend backend;
    backend.fail_create = true;
    TallyWindow window(backend);
    CHECK(!window.start());
}

} // namespace

int main()
{
    the_buttons_change_the_label();
    no_memory_is_reported();
    return cpptest::report();
}
