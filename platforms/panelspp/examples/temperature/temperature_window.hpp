#ifndef CMS_PP_EX_TEMPERATURE_WINDOW_HPP
#define CMS_PP_EX_TEMPERATURE_WINDOW_HPP

/* The window of the converter: a slider, three lines and three fixed points. */

#include "pp/window.hpp"
#include "temperature.hpp"

namespace temperature
{

class TemperatureWindow : public pp::Window
{
  public:
    explicit TemperatureWindow(pp::Backend &backend)
        : pp::Window(backend), slider_(0), celsius_(0), fahrenheit_(0), kelvin_(0)
    {
    }

    bool start()
    {
        if (!open("Temperature", 200, 90)) {
            return false;
        }
        slider_ =
            add(new pp::Slider(pp::Rect(12, 8, 176, 8), Temperature::LOWEST, Temperature::HIGHEST));
        celsius_ = add(new pp::Label(12, 24, ""));
        fahrenheit_ = add(new pp::Label(12, 36, ""));
        kelvin_ = add(new pp::Label(12, 48, ""));
        pp::Button *freezing = add(new pp::Button(pp::Rect(4, 68, 62, 16), "Freezing"));
        pp::Button *body = add(new pp::Button(pp::Rect(70, 68, 62, 16), "Body"));
        pp::Button *boiling = add(new pp::Button(pp::Rect(136, 68, 62, 16), "Boiling"));

        if (slider_ == 0 || celsius_ == 0 || fahrenheit_ == 0 || kelvin_ == 0 || freezing == 0 ||
            body == 0 || boiling == 0) {
            return false;
        }
        if (!slider_->changed.connect(*this, &TemperatureWindow::on_slide) ||
            !freezing->clicked.connect(*this, &TemperatureWindow::on_freezing) ||
            !body->clicked.connect(*this, &TemperatureWindow::on_body) ||
            !boiling->clicked.connect(*this, &TemperatureWindow::on_boiling)) {
            return false;
        }
        slider_->set_value(temperature_.celsius());
        show();
        return true;
    }

  private:
    /** Writes the three lines from the model. */
    void show()
    {
        typedef pp::Text<pp::Label::CAPACITY> Line;

        Line line("Celsius     ");
        line.append_number(temperature_.celsius());
        celsius_->set_text(line.c_str());

        int tenths = temperature_.fahrenheit_tenths();
        int size = tenths < 0 ? -tenths : tenths;
        line.assign("Fahrenheit  ");
        if (tenths < 0) {
            line.append('-');
        }
        line.append_number(size / 10);
        line.append('.');
        line.append_number(size % 10);
        fahrenheit_->set_text(line.c_str());

        line.assign("Kelvin      ");
        line.append_number(temperature_.kelvin());
        line.append(".15");
        kelvin_->set_text(line.c_str());
    }

    /** A button: move the slider, and the slider's signal does the rest. */
    void choose(int celsius)
    {
        slider_->set_value(celsius);
    }
    void on_slide()
    {
        temperature_.set_celsius(slider_->value());
        show();
    }
    void on_freezing()
    {
        choose(0);
    }
    void on_body()
    {
        choose(37);
    }
    void on_boiling()
    {
        choose(100);
    }

    Temperature temperature_;
    pp::Slider *slider_;
    pp::Label *celsius_;
    pp::Label *fahrenheit_;
    pp::Label *kelvin_;
};

} // namespace temperature

#endif
