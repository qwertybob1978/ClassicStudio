# Solutions for chapter 9

[Back to the chapter](../09-virtual-functions.md)

## 1. Circle

```cpp
class Circle : public Shape
{
  public:
    explicit Circle(int radius) : radius_(radius)
    {
    }
    virtual long area() const
    {
        return static_cast<long>(radius_) * radius_ * 355 / 113;
    }

  private:
    int radius_;
};
```

## 2. The largest

```cpp
int largest(const Shape *const *shapes, int count)
{
    int best = 0;
    for (int i = 1; i < count; ++i) {
        if (shapes[i]->area() > shapes[best]->area()) best = i;
    }
    return best;
}
```

`count` must be at least 1.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
