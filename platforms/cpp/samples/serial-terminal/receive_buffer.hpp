// The last 255 characters received, as the Pascal string the text field shows. No Toolbox here: tested on a PC.
#ifndef CMS_RECEIVE_BUFFER_HPP
#define CMS_RECEIVE_BUFFER_HPP

#include <string.h>

class ReceiveBuffer
{
  public:
    // No constructor: static storage is zero-filled, which is the empty string.
    void clear() { text_[0] = 0; }
    const unsigned char *bytes() const { return text_; }

    // One byte from the line: CR and LF start a new line, backspace deletes, other controls are dropped.
    void receive(unsigned char value)
    {
        if (value == '\r' || value == '\n') append('\r');
        else if (value == '\b') {
            if (text_[0] > 0) text_[0]--;
        } else if (value >= 0x20 && value <= 0x7e) append(value);
    }

  private:
    void append(unsigned char value)
    {
        if (text_[0] == 255) {
            memmove(text_ + 1, text_ + 2, 254);
            text_[0] = 254;
        }
        text_[++text_[0]] = value;
    }

    unsigned char text_[256];
};

// The bytes to send for a typed line: its characters and a CR, unless it ends in one. Returns the length.
inline long line_to_send(const unsigned char *input, unsigned char *output)
{
    long length = input[0];
    memcpy(output, input + 1, static_cast<size_t>(length));
    if (length > 0 && output[length - 1] != '\r' && length < 255) output[length++] = '\r';
    return length;
}

#endif
