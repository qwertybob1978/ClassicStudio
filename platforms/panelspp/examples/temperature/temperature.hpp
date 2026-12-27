#ifndef CMS_PP_EX_TEMPERATURE_HPP
#define CMS_PP_EX_TEMPERATURE_HPP

/* The model of the converter: one temperature, read in three scales. No fractions: tenths. */

namespace temperature
{

/** A temperature. It is kept in whole degrees Celsius and cannot leave its limits. */
class Temperature
{
  public:
    enum { LOWEST = -40, HIGHEST = 120 };

    explicit Temperature(int celsius = 20)
    {
        set_celsius(celsius);
    }

    int celsius() const
    {
        return celsius_;
    }
    /** A value outside the limits becomes the nearer limit. */
    void set_celsius(int celsius)
    {
        celsius_ = celsius < LOWEST ? LOWEST : celsius > HIGHEST ? HIGHEST : celsius;
    }
    /** Fahrenheit times ten: 37 degrees Celsius is 986. */
    int fahrenheit_tenths() const
    {
        return celsius_ * 18 + 320;
    }
    /** The whole part of the Kelvin value; the value is this and .15. */
    int kelvin() const
    {
        return celsius_ + 273;
    }

  private:
    int celsius_;
};

} // namespace temperature

#endif
