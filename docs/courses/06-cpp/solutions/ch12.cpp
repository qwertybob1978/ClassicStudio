// Chapter 12: templates.
#include "cpptest.hpp"

namespace
{

// The last Size values, without the heap.
template <class T, int Size> class Ring
{
  public:
    Ring() : next_(0), count_(0)
    {
    }
    void add(const T &value)
    {
        items_[next_] = value;
        next_ = (next_ + 1) % Size;
        if (count_ < Size) ++count_;
    }
    int size() const
    {
        return count_;
    }
    // age 0 is the newest.
    const T &newest(int age) const
    {
        if (age < 0 || age >= count_) age = 0;
        return items_[(next_ + Size - 1 - age) % Size];
    }

  private:
    T items_[Size];
    int next_;
    int count_;
};

template <class T> T clamp_to(T value, T low, T high)
{
    return value < low ? low : high < value ? high : value;
}

template <class T> void check_ring(T a, T b, T c)
{
    Ring<T, 2> ring;
    ring.add(a);
    CHECK_EQ(ring.size(), 1);
    ring.add(b);
    ring.add(c);
    CHECK_EQ(ring.size(), 2);
    CHECK(ring.newest(0) == c);
    CHECK(ring.newest(1) == b);
}

} // namespace

int main()
{
    check_ring<int>(1, 2, 3); // the same cases for several types
    check_ring<char>('a', 'b', 'c');
    check_ring<long>(100000L, 2L, -3L);
    CHECK_EQ(clamp_to(12, 0, 10), 10);
    CHECK_EQ(clamp_to(-1L, 0L, 10L), 0L);
    return cpptest::report();
}
