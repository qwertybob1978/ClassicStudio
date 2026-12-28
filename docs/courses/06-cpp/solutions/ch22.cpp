// Chapter 22: a C library behind a C++ class.
#include <stdlib.h>

#include "cpptest.hpp"

// The "C library": in a real program this is a .c file and its header inside extern "C".
extern "C" {
struct stack_c {
    int *items;
    int count;
    int capacity;
};

static stack_c *stack_c_new(int capacity)
{
    stack_c *s = static_cast<stack_c *>(malloc(sizeof(stack_c)));
    if (s == 0) return 0;
    s->items = static_cast<int *>(malloc(static_cast<size_t>(capacity) * sizeof(int)));
    s->count = 0;
    s->capacity = s->items != 0 ? capacity : 0;
    return s;
}

static void stack_c_free(stack_c *s)
{
    if (s != 0) {
        free(s->items);
        free(s);
    }
}
}

namespace
{

class IntStack
{
  public:
    explicit IntStack(int capacity) : stack_(stack_c_new(capacity))
    {
    }
    ~IntStack()
    {
        stack_c_free(stack_);
    }
    bool push(int value)
    {
        if (stack_ == 0 || stack_->count == stack_->capacity) return false;
        stack_->items[stack_->count++] = value;
        return true;
    }
    bool pop(int &value)
    {
        if (stack_ == 0 || stack_->count == 0) return false;
        value = stack_->items[--stack_->count];
        return true;
    }

  private:
    IntStack(const IntStack &);
    IntStack &operator=(const IntStack &);
    stack_c *stack_;
};

void last_in_first_out()
{
    IntStack stack(2);
    int value = 0;
    CHECK(!stack.pop(value));
    CHECK(stack.push(1));
    CHECK(stack.push(2));
    CHECK(!stack.push(3));
    CHECK(stack.pop(value));
    CHECK_EQ(value, 2);
}

} // namespace

int main()
{
    last_in_first_out();
    return cpptest::report();
}
