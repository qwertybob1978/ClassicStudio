#ifndef CMS_PP_TEXT_HPP
#define CMS_PP_TEXT_HPP

/* A string with a fixed capacity: no heap, no overflow. */

#include <string.h>

namespace pp
{

/** Text of at most Capacity characters. What does not fit is cut off. */
template <int Capacity> class Text
{
  public:
    Text()
    {
        clear();
    }
    explicit Text(const char *text)
    {
        assign(text);
    }

    const char *c_str() const
    {
        return data_;
    }
    int length() const
    {
        return length_;
    }
    bool empty() const
    {
        return length_ == 0;
    }
    bool equals(const char *text) const
    {
        return strcmp(data_, text == 0 ? "" : text) == 0;
    }

    void clear()
    {
        length_ = 0;
        data_[0] = '\0';
    }
    /** Keeps the first length characters. */
    void truncate(int length)
    {
        if (length >= 0 && length < length_) {
            length_ = length;
            data_[length_] = '\0';
        }
    }
    void assign(const char *text)
    {
        clear();
        append(text);
    }
    void append(const char *text)
    {
        if (text == 0) {
            return;
        }
        while (*text != '\0' && length_ < Capacity) {
            data_[length_++] = *text++;
        }
        data_[length_] = '\0';
    }
    void append(char character)
    {
        if (character != '\0' && length_ < Capacity) {
            data_[length_++] = character;
            data_[length_] = '\0';
        }
    }
    /** Appends text filled with spaces on the right to at least width characters. */
    void append_left(const char *text, int width)
    {
        int start = length_;

        append(text);
        while (length_ - start < width && length_ < Capacity) {
            append(' ');
        }
    }
    /** Appends a number filled with spaces on the left to at least width characters. */
    void append_right(long value, int width)
    {
        Text<12> digits;

        digits.append_number(value);
        for (int i = digits.length(); i < width; ++i) {
            append(' ');
        }
        append(digits.c_str());
    }
    /** Appends a whole number, padded with zeros to at least min_digits digits. */
    void append_number(long value, int min_digits = 1)
    {
        char digits[12];
        int count = 0;
        /* Work with the negative value: the most negative long has no positive twin. */
        long rest = value < 0 ? value : -value;

        do {
            digits[count++] = static_cast<char>('0' - rest % 10);
            rest /= 10;
        } while (rest != 0);
        while (count < min_digits && count < 11) {
            digits[count++] = '0';
        }
        if (value < 0) {
            append('-');
        }
        while (count > 0) {
            append(digits[--count]);
        }
    }

  private:
    char data_[Capacity + 1];
    int length_;
};

} // namespace pp

#endif
