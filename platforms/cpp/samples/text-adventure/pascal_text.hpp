// Pascal strings (a length byte and the characters), which the Macintosh controls take. No Toolbox here: tested on a PC.
#ifndef CMS_PASCAL_TEXT_HPP
#define CMS_PASCAL_TEXT_HPP

#include <string.h>

class PascalText
{
  public:
    explicit PascalText(const char *value)
    {
        size_t length = strlen(value);
        if (length > 255) length = 255;
        bytes_[0] = static_cast<unsigned char>(length);
        memcpy(bytes_ + 1, value, length);
    }
    const unsigned char *bytes() const { return bytes_; }

  private:
    unsigned char bytes_[256];
};

#endif
