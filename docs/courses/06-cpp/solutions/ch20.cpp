// Chapter 20: tasks and locks. The monitor reads the tasks through an interface; the test is the system.
#include "cpptest.hpp"
#include "fake_backend.hpp"
#include "task_monitor.hpp"

namespace
{

class TwoTasks : public taskman::TaskSystem
{
  public:
    TwoTasks() : reads(0), commands(0)
    {
    }
    virtual int read(taskman::TaskInfo *rows, int capacity, unsigned long &total)
    {
        ++reads;
        total = 1000ul * static_cast<unsigned long>(reads);
        if (capacity < 2) return 0;
        rows[0] = taskman::TaskInfo();
        rows[1] = taskman::TaskInfo();
        return 2;
    }
    virtual bool command(const void *, bool)
    {
        ++commands;
        return true;
    }
    virtual void memory(taskman::Line &)
    {
    }
    virtual void message(const char *)
    {
    }
    int reads;
    int commands;
};

void the_monitor_counts_what_the_system_says()
{
    TwoTasks system;
    taskman::TaskMonitor monitor;
    monitor.refresh(system);
    CHECK_EQ(monitor.count(), 2);
    CHECK_EQ(system.reads, 1);
}

void the_lock_is_released()
{
    pp::FakeBackend backend;
    {
        pp::UiLock lock(backend);
        CHECK_EQ(backend.locks, 1);
    }
    CHECK_EQ(backend.locks, 0);
    CHECK(!backend.unbalanced);
}

} // namespace

int main()
{
    the_monitor_counts_what_the_system_says();
    the_lock_is_released();
    return cpptest::report();
}
