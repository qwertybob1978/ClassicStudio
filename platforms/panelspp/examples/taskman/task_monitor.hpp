#ifndef CMS_PP_EX_TASK_MONITOR_HPP
#define CMS_PP_EX_TASK_MONITOR_HPP

/*
 * The model of the Task Manager: the tasks of the system in the order they were made, the share of
 * the processor each had since the last look, and the one that is selected.
 */

#include "pp/text.hpp"

namespace taskman
{

/** What the system tells about one task. */
struct TaskInfo {
    const void *id;       /* the system's handle: the same for the life of the task */
    unsigned long number; /* order of creation */
    pp::Text<11> name;
    int state; /* 0 running, 1 ready, 2 blocked, 3 stopped, 4 ended */
    unsigned priority;
    unsigned long run_time; /* all the time it has had */
    unsigned stack_free;
    bool idle; /* the task that runs when nothing else does */
};

typedef pp::Text<63> Line;

/** The system, as the Task Manager needs it. */
class TaskSystem
{
  public:
    virtual ~TaskSystem()
    {
    }

    /** Fills rows with at most capacity tasks and gives the run time of all. Returns how many. */
    virtual int read(TaskInfo *rows, int capacity, unsigned long &total) = 0;
    /** Ends (end true) or brings to the front the program of a task. False: a system task. */
    virtual bool command(const void *id, bool end) = 0;
    /** The line about memory. */
    virtual void memory(Line &line) = 0;
    /** Says that something cannot be done. */
    virtual void message(const char *text) = 0;
};

class TaskMonitor
{
  public:
    enum { ROWS = 11 };

    TaskMonitor() : count_(0), previous_total_(0), span_(0), idle_share_(0), selected_(0)
    {
        for (int i = 0; i < ROWS; ++i) {
            last_id_[i] = 0;
            last_time_[i] = 0;
            used_[i] = 0;
        }
    }

    /** Looks at the system again. */
    void refresh(TaskSystem &system)
    {
        unsigned long total = 0;

        count_ = system.read(rows_, ROWS, total);
        for (int i = 1; i < count_; ++i) {
            TaskInfo item = rows_[i];
            int j = i;

            for (; j > 0 && rows_[j - 1].number > item.number; --j) {
                rows_[j] = rows_[j - 1];
            }
            rows_[j] = item;
        }
        span_ = total - previous_total_;
        previous_total_ = total;
        for (int i = 0; i < count_; ++i) {
            unsigned long before = 0;

            for (int j = 0; j < ROWS; ++j) {
                if (last_id_[j] == rows_[i].id) {
                    before = last_time_[j];
                }
            }
            used_[i] = rows_[i].run_time - before;
            if (rows_[i].idle && span_ != 0) {
                idle_share_ = used_[i] / (span_ / 100ul + 1ul);
            }
        }
        for (int i = 0; i < ROWS; ++i) {
            last_id_[i] = i < count_ ? rows_[i].id : 0;
            last_time_[i] = i < count_ ? rows_[i].run_time : 0;
        }
    }

    int count() const
    {
        return count_;
    }
    const TaskInfo &task(int row) const
    {
        return rows_[row];
    }
    /** Per cent of the processor since the look before. */
    unsigned long share(int row) const
    {
        return span_ != 0 && row >= 0 && row < count_ ? used_[row] / (span_ / 100ul + 1ul) : 0;
    }
    unsigned long busy() const
    {
        return idle_share_ > 100 ? 0ul : 100ul - idle_share_;
    }
    const void *selected() const
    {
        return selected_;
    }
    /** The row of the selected task, or -1. */
    int selected_row() const
    {
        for (int i = 0; i < count_; ++i) {
            if (rows_[i].id == selected_) {
                return i;
            }
        }
        return -1;
    }
    void select(int row)
    {
        if (row >= 0 && row < count_) {
            selected_ = rows_[row].id;
        }
    }
    /** One up (step -1) or down (step 1), going round at the ends. */
    void move(int step)
    {
        if (count_ == 0) {
            return;
        }
        int row = selected_row() + step;

        if (row < 0) {
            row = count_ - 1;
        }
        if (row >= count_) {
            row = 0;
        }
        selected_ = rows_[row].id;
    }

    /** The text of a row, empty past the last task. */
    Line row_text(int row) const
    {
        static const char *const states[] = {"running", "ready", "blocked",
                                             "stopped", "ended", "?"};
        Line line;

        if (row < 0 || row >= count_) {
            return line;
        }
        const TaskInfo &info = rows_[row];

        line.append(info.id == selected_ ? '>' : ' ');
        line.append_left(info.name.c_str(), 11);
        line.append(' ');
        line.append_left(states[info.state < 0 || info.state > 4 ? 5 : info.state], 8);
        line.append(' ');
        line.append_right(static_cast<long>(info.priority), 3);
        line.append(' ');
        line.append_right(static_cast<long>(share(row)), 4);
        line.append(' ');
        line.append_right(static_cast<long>(info.stack_free), 6);
        return line;
    }

    Line load_text() const
    {
        Line line;

        line.append_number(count_);
        line.append(" tasks, processor ");
        line.append_number(static_cast<long>(busy()));
        line.append("% busy");
        return line;
    }

  private:
    TaskInfo rows_[ROWS];
    const void *last_id_[ROWS];
    unsigned long last_time_[ROWS];
    unsigned long used_[ROWS];
    int count_;
    unsigned long previous_total_;
    unsigned long span_;
    unsigned long idle_share_;
    const void *selected_;
};

} // namespace taskman

#endif
