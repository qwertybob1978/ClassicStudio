#ifndef CMS_PP_EX_MIXER_HPP
#define CMS_PP_EX_MIXER_HPP

/* The model of the colour mixer: three amounts of light, from 0 to 255. */

#include "pp/text.hpp"

namespace mixer
{

typedef pp::Text<39> Line;

class Colour
{
  public:
    enum Part { RED, GREEN, BLUE, PARTS };

    Colour()
    {
        values_[RED] = 32;
        values_[GREEN] = 160;
        values_[BLUE] = 224;
    }

    int part(Part which) const
    {
        return values_[which];
    }
    void set_part(Part which, int value)
    {
        values_[which] = value < 0 ? 0 : value > 255 ? 255 : value;
    }

    /** "R 32  G 160  B 224  #20A0E0" */
    Line describe() const
    {
        static const char names[] = "RGB";
        Line line;

        for (int i = 0; i < PARTS; ++i) {
            line.append(names[i]);
            line.append(' ');
            line.append_number(values_[i]);
            line.append("  ");
        }
        line.append('#');
        for (int i = 0; i < PARTS; ++i) {
            append_hex(line, values_[i]);
        }
        return line;
    }

    /**
     * The nearest of the sixteen colours of the desktop. With mono set, only black or white, by
     * brightness.
     */
    int nearest(bool mono) const
    {
        static const unsigned char table[16][3] = {
            { 0, 0, 0 },     { 128, 0, 0 },   { 0, 128, 0 },   { 128, 128, 0 },
            { 0, 0, 128 },   { 128, 0, 128 }, { 0, 128, 128 }, { 192, 192, 192 },
            { 128, 128, 128 }, { 255, 0, 0 }, { 0, 255, 0 },   { 255, 255, 0 },
            { 0, 0, 255 },   { 255, 0, 255 }, { 0, 255, 255 }, { 255, 255, 255 }
        };
        long best = -1;
        int chosen = 0;

        if (mono) {
            long light = values_[RED] * 30l + values_[GREEN] * 59l + values_[BLUE] * 11l;

            return light >= 12800l ? 15 : 0;
        }
        for (int i = 0; i < 16; ++i) {
            long distance = 0;

            for (int c = 0; c < PARTS; ++c) {
                long d = values_[c] - table[i][c];

                distance += d * d;
            }
            if (best < 0 || distance < best) {
                best = distance;
                chosen = i;
            }
        }
        return chosen;
    }

  private:
    static void append_hex(Line &line, int value)
    {
        static const char digits[] = "0123456789ABCDEF";

        line.append(digits[value / 16]);
        line.append(digits[value % 16]);
    }

    int values_[PARTS];
};

} // namespace mixer

#endif
