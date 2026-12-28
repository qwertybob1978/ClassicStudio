// Chapter 29: the program with planted faults, repaired. Each comment names the fault that was there.
#include "cpptest.hpp"

namespace
{

int live_blocks = 0;

class Names
{
  public:
    enum { CAPACITY = 4, LENGTH = 8 };

    Names() : count_(0)
    {
    }
    ~Names()
    {
        for (int i = 0; i < count_; ++i) { // fault: freed nothing (leak)
            delete[] names_[i];
            --live_blocks;
        }
    }
    bool add(const char *name)
    {
        if (count_ >= CAPACITY) return false; // fault: > instead of >= wrote past the array
        char *copy = new char[LENGTH + 1];
        if (copy == 0) return false;
        ++live_blocks;
        strncpy(copy, name, LENGTH); // fault: strcpy overflowed the block
        copy[LENGTH] = 0;
        names_[count_++] = copy;
        return true;
    }
    const char *at(int index) const
    {
        return index >= 0 && index < count_ ? names_[index] : ""; // fault: <= read past the end
    }

  private:
    Names(const Names &); // fault: the copy deleted the same blocks twice
    Names &operator=(const Names &);
    char *names_[CAPACITY];
    int count_;
};

void repaired()
{
    {
        Names names;
        CHECK(names.add("a very long name"));
        CHECK_TEXT(names.at(0), "a very l");
        CHECK(names.add("b"));
        CHECK(names.add("c"));
        CHECK(names.add("d"));
        CHECK(!names.add("e"));
        CHECK_TEXT(names.at(4), "");
        CHECK_EQ(live_blocks, 4);
    }
    CHECK_EQ(live_blocks, 0);
}

} // namespace

int main()
{
    repaired();
    return cpptest::report();
}
