#ifndef CMS_PP_EX_TASK_LIST_HPP
#define CMS_PP_EX_TASK_LIST_HPP

/* The model of the task list: names, and which are done. */

#include "pp/list.hpp"
#include "pp/text.hpp"

namespace tasks
{

struct Task {
    Task() : done(false)
    {
    }

    pp::Text<23> name;
    bool done;
};

class TaskList
{
  public:
    enum { CAPACITY = 4 };

    TaskList() : size_(0)
    {
    }

    bool add(const char *name)
    {
        if (size_ == CAPACITY) {
            return false;
        }
        items_[size_].name.assign(name);
        items_[size_].done = false;
        ++size_;
        return true;
    }
    int size() const
    {
        return size_;
    }
    /** The task at index, which must be from 0 to size() - 1. */
    const Task &at(int index) const
    {
        return items_[index];
    }
    bool set_done(int index, bool done)
    {
        if (index < 0 || index >= size_) {
            return false;
        }
        items_[index].done = done;
        return true;
    }
    int done_count() const
    {
        int count = 0;

        for (int i = 0; i < size_; ++i) {
            if (items_[i].done) {
                ++count;
            }
        }
        return count;
    }

  private:
    Task items_[CAPACITY];
    int size_;
};

} // namespace tasks

#endif
