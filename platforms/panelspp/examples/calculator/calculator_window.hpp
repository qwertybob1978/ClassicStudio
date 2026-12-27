#ifndef CMS_PP_EX_CALCULATOR_WINDOW_HPP
#define CMS_PP_EX_CALCULATOR_WINDOW_HPP

/* The window of the calculator: a key button for each key, and the keyboard. */

#include "calculator.hpp"
#include "pp/window.hpp"

namespace calculator
{

/** A button that knows its calculator key and says it when clicked. */
class KeyButton : public pp::Button
{
  public:
    KeyButton(const pp::Rect &bounds, const char *text, Calculator &model, pp::Signal &changed)
        : pp::Button(bounds, text), model_(model), changed_(changed), key_(text[0])
    {
    }

  protected:
    virtual void activate()
    {
        model_.press(key_);
        changed_.emit();
    }

  private:
    Calculator &model_;
    pp::Signal &changed_;
    int key_;
};

class CalculatorWindow : public pp::Window
{
  public:
    enum { KEY_WIDTH = 32, KEY_HEIGHT = 16 };

    explicit CalculatorWindow(pp::Backend &backend) : pp::Window(backend), display_(0)
    {
    }

    bool start()
    {
        static const char layout[] = "789/456*123-C0=+";

        if (!open("Calculator", 4 * KEY_WIDTH + 8, 4 * KEY_HEIGHT + 20)) {
            return false;
        }
        display_ = add(new pp::Label(8, 4, "0"));
        if (display_ == 0 || !changed_.connect(*this, &CalculatorWindow::show)) {
            return false;
        }
        for (int i = 0; i < 16; ++i) {
            char text[2];

            text[0] = layout[i];
            text[1] = '\0';
            pp::Rect bounds(4 + (i % 4) * KEY_WIDTH, 16 + (i / 4) * KEY_HEIGHT, KEY_WIDTH - 2,
                            KEY_HEIGHT - 2);
            if (add(new KeyButton(bounds, text, model_, changed_)) == 0) {
                return false;
            }
        }
        return true;
    }

  protected:
    virtual void key_pressed(int code)
    {
        if (model_.press(code)) {
            show();
        }
    }

  private:
    void show()
    {
        pp::Text<pp::Label::CAPACITY> line;

        line.append_number(model_.display());
        display_->set_text(line.c_str());
    }

    Calculator model_;
    pp::Signal changed_;
    pp::Label *display_;
};

} // namespace calculator

#endif
