#ifndef CMS_PP_CORE_HPP
#define CMS_PP_CORE_HPP

/* Small types that every part of PanelsPP uses. C++98, for Open Watcom and GCC. */

#include <stddef.h>

namespace pp
{

/**
 * Base for classes that own something and must not be copied. The copy constructor and the
 * assignment are declared and never defined, so a copy does not compile.
 */
class NonCopyable
{
  protected:
    NonCopyable()
    {
    }
    ~NonCopyable()
    {
    }

  private:
    NonCopyable(const NonCopyable &);
    NonCopyable &operator=(const NonCopyable &);
};

/** A position and a size in pixels, inside a window's client area. */
struct Rect {
    Rect() : x(0), y(0), width(0), height(0)
    {
    }
    Rect(int left, int top, int w, int h) : x(left), y(top), width(w), height(h)
    {
    }

    bool operator==(const Rect &other) const
    {
        return x == other.x && y == other.y && width == other.width && height == other.height;
    }
    bool operator!=(const Rect &other) const
    {
        return !(*this == other);
    }

    int x;
    int y;
    int width;
    int height;
};

} // namespace pp

#endif
