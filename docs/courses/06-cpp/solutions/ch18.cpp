// Chapter 18: painting on a canvas, and a timer. The painter is a fake that counts.
#include "cpptest.hpp"
#include "fake_backend.hpp"
#include "pp/window.hpp"

namespace
{

class CountingPainter : public pp::Painter
{
  public:
    explicit CountingPainter(bool mono) : lines(0), last_ink(-99), mono_(mono)
    {
    }
    virtual int width() const
    {
        return 100;
    }
    virtual int height() const
    {
        return 100;
    }
    virtual bool mono() const
    {
        return mono_;
    }
    virtual void fill(const pp::Rect &, int)
    {
    }
    virtual void text(int, int, const char *, int)
    {
    }
    virtual void boxed_text(const pp::Rect &, const char *, int)
    {
    }
    virtual void line(int, int, int, int, int ink)
    {
        ++lines;
        last_ink = ink;
    }
    virtual void circle(int, int, int, int)
    {
    }
    virtual void icon(int, int, pp::Icon, int, int)
    {
    }
    int lines;
    int last_ink;

  private:
    bool mono_;
};

// The bar at the bottom grows with the seconds; paint() only reads and draws.
class SecondsBar : public pp::Canvas
{
  public:
    explicit SecondsBar(const pp::Rect &bounds) : pp::Canvas(bounds), seconds_(0)
    {
    }
    void advance()
    {
        seconds_ = (seconds_ + 1) % 60;
        invalidate();
    }
    int seconds() const
    {
        return seconds_;
    }
    virtual void paint(pp::Painter &painter)
    {
        const int length = painter.width() * seconds_ / 60;
        for (int x = 0; x < length; x += 2) {
            painter.line(x, 0, x, painter.height() - 1, painter.mono() ? pp::BLACK : pp::NAVY);
        }
    }

  private:
    int seconds_;
};

void half_a_minute_fills_half()
{
    SecondsBar bar(pp::Rect(0, 0, 100, 10));
    for (int i = 0; i < 30; ++i) bar.advance(); // no window yet: invalidate() does nothing
    CountingPainter colour(false);
    bar.paint(colour);
    CHECK_EQ(colour.lines, 25);
    CHECK_EQ(colour.last_ink, pp::NAVY);
    CountingPainter mono(true);
    bar.paint(mono);
    CHECK_EQ(mono.last_ink, pp::BLACK);
}

} // namespace

int main()
{
    half_a_minute_fills_half();
    return cpptest::report();
}
