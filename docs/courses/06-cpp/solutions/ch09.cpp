// Chapter 9: virtual functions.
#include "cpptest.hpp"

namespace
{

class Shape
{
  public:
    virtual ~Shape()
    {
    }
    virtual long area() const = 0;
    virtual const char *name() const
    {
        return "shape";
    }
};

class Box : public Shape
{
  public:
    Box(int w, int h) : w_(w), h_(h)
    {
    }
    virtual long area() const
    {
        return static_cast<long>(w_) * h_;
    }
    virtual const char *name() const
    {
        return "box";
    }

  private:
    int w_;
    int h_;
};

class Triangle : public Shape
{
  public:
    Triangle(int base, int height) : base_(base), height_(height)
    {
    }
    virtual long area() const
    {
        return static_cast<long>(base_) * height_ / 2;
    }

  private:
    int base_;
    int height_;
};

long total_area(const Shape *const *shapes, int count)
{
    long total = 0;
    for (int i = 0; i < count; ++i) total += shapes[i]->area();
    return total;
}

void every_shape_can_stand_for_shape()
{
    const Box box(300, 200);
    const Triangle triangle(10, 5);
    const Shape *shapes[2] = {&box, &triangle};

    CHECK_EQ(total_area(shapes, 2), 60025L);
    CHECK_TEXT(shapes[0]->name(), "box");
    CHECK_TEXT(shapes[1]->name(), "shape");
}

} // namespace

int main()
{
    every_shape_can_stand_for_shape();
    return cpptest::report();
}
