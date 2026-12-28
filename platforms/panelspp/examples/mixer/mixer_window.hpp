#ifndef CMS_PP_EX_MIXER_WINDOW_HPP
#define CMS_PP_EX_MIXER_WINDOW_HPP

/* The window of the colour mixer: three sliders, a swatch of the colour and its numbers. */

#include "mixer.hpp"
#include "pp/window.hpp"

namespace mixer
{

/** A framed area in the mixed colour. */
class Swatch : public pp::Canvas
{
  public:
    Swatch(const pp::Rect &bounds, const Colour &colour) : pp::Canvas(bounds), colour_(colour)
    {
    }

    virtual void paint(pp::Painter &painter)
    {
        painter.fill(pp::Rect(0, 0, painter.width(), painter.height()), pp::INK_TEXT);
        painter.fill(pp::Rect(1, 1, painter.width() - 2, painter.height() - 2),
                     colour_.nearest(painter.mono()));
    }

  private:
    const Colour &colour_;
};

class MixerWindow : public pp::Window
{
  public:
    explicit MixerWindow(pp::Backend &backend) : pp::Window(backend), swatch_(0), value_(0)
    {
        for (int i = 0; i < Colour::PARTS; ++i) {
            sliders_[i] = 0;
        }
    }

    bool start()
    {
        static const char *const names[] = { "Red", "Green", "Blue" };

        if (!open("Colour mixer", 232, 104)) {
            return false;
        }
        for (int i = 0; i < Colour::PARTS; ++i) {
            if (add(new pp::Label(4, 6 + i * 16, names[i])) == 0) {
                return false;
            }
            sliders_[i] = add(new pp::Slider(pp::Rect(56, 6 + i * 16, 164, 8), 0, 255));
            if (sliders_[i] == 0) {
                return false;
            }
            sliders_[i]->set_value(colour_.part(static_cast<Colour::Part>(i)));
            if (!sliders_[i]->changed.connect(*this, &MixerWindow::update)) {
                return false;
            }
        }
        swatch_ = add(new Swatch(pp::Rect(4, 58, 224, 26), colour_));
        value_ = add(new pp::Label(4, 90, ""));
        if (swatch_ == 0 || value_ == 0) {
            return false;
        }
        update();
        return true;
    }

  private:
    void update()
    {
        for (int i = 0; i < Colour::PARTS; ++i) {
            colour_.set_part(static_cast<Colour::Part>(i), sliders_[i]->value());
        }
        value_->set_text(colour_.describe().c_str());
        swatch_->invalidate();
    }

    Colour colour_;
    pp::Slider *sliders_[Colour::PARTS];
    Swatch *swatch_;
    pp::Label *value_;
};

} // namespace mixer

#endif
