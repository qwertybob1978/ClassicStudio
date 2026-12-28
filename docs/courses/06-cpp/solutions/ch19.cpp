// Chapter 19: lists and fixed containers, using the task list of PanelsPP.
#include "cpptest.hpp"
#include "pp/list.hpp"
#include "task_list.hpp"

namespace
{

void a_full_list_says_so()
{
    tasks::TaskList list;
    for (int i = 0; i < tasks::TaskList::CAPACITY; ++i) CHECK(list.add("work"));
    CHECK(!list.add("too much"));
    CHECK(list.set_done(1, true));
    CHECK(!list.set_done(99, true));
    CHECK_EQ(list.done_count(), 1);
}

void any_index_is_safe()
{
    pp::List<int, 3> numbers;
    numbers.add(5);
    CHECK_EQ(numbers.at(0), 5);
    CHECK(!numbers.remove_at(1));
    CHECK(numbers.remove_at(0));
    CHECK_EQ(numbers.size(), 0);
}

} // namespace

int main()
{
    a_full_list_says_so();
    any_index_is_safe();
    return cpptest::report();
}
