#ifndef CMS_PP_EX_TASKMAN_WINDOW_HPP
#define CMS_PP_EX_TASKMAN_WINDOW_HPP

/*
 * The window of the Task Manager. Up/Down (or a click) select, End task (or Delete) closes a
 * program, Switch to (or Enter) brings its window to the front.
 */

#include "pp/window.hpp"
#include "task_monitor.hpp"

namespace taskman
{

class TaskManagerWindow : public pp::Window
{
  public:
    enum { ROW_HEIGHT = 10, LIST_Y = 14, WIDTH = 374, HEIGHT = LIST_Y + 11 * ROW_HEIGHT + 48 };
    enum { KEY_UP = 0x148, KEY_DOWN = 0x150, KEY_DELETE = 0x153, KEY_ENTER = 13 };

    TaskManagerWindow(pp::Backend &backend, TaskSystem &system)
        : pp::Window(backend), system_(system), memory_(0), load_(0)
    {
        for (int i = 0; i < TaskMonitor::ROWS; ++i) {
            rows_[i] = 0;
        }
    }

    bool start()
    {
        if (!open("Task Manager", WIDTH, HEIGHT)) {
            return false;
        }
        if (add(new pp::Label(4, 3, "Task        State    Pri  CPU% Stack")) == 0) {
            return false;
        }
        for (int i = 0; i < TaskMonitor::ROWS; ++i) {
            rows_[i] = add(new pp::Label(4, LIST_Y + i * ROW_HEIGHT, ""));
            if (rows_[i] == 0) {
                return false;
            }
        }
        memory_ = add(new pp::Label(4, LIST_Y + TaskMonitor::ROWS * ROW_HEIGHT + 2, ""));
        load_ = add(new pp::Label(4, LIST_Y + TaskMonitor::ROWS * ROW_HEIGHT + 14, ""));
        pp::Button *end = add(new pp::Button(pp::Rect(4, HEIGHT - 18, 80, 15), "End task"));
        pp::Button *front = add(new pp::Button(pp::Rect(92, HEIGHT - 18, 80, 15), "Switch to"));

        if (memory_ == 0 || load_ == 0 || end == 0 || front == 0 ||
            !end->clicked.connect(*this, &TaskManagerWindow::end_task) ||
            !front->clicked.connect(*this, &TaskManagerWindow::switch_to) ||
            !tick.connect(*this, &TaskManagerWindow::refresh)) {
            return false;
        }
        set_tick_interval(1000);
        refresh();
        return true;
    }

  protected:
    virtual void key_pressed(int code)
    {
        if (code == KEY_UP || code == KEY_DOWN) {
            monitor_.move(code == KEY_UP ? -1 : 1);
            refresh();
        } else if (code == KEY_ENTER) {
            switch_to();
        } else if (code == KEY_DELETE) {
            end_task();
        }
    }

    virtual void mouse_pressed(int x, int y)
    {
        (void)x;
        if (y >= LIST_Y && y < LIST_Y + TaskMonitor::ROWS * ROW_HEIGHT) {
            monitor_.select((y - LIST_Y) / ROW_HEIGHT);
            refresh();
        }
    }

  private:
    void refresh()
    {
        Line line;

        monitor_.refresh(system_);
        for (int i = 0; i < TaskMonitor::ROWS; ++i) {
            rows_[i]->set_text(monitor_.row_text(i).c_str());
        }
        system_.memory(line);
        memory_->set_text(line.c_str());
        load_->set_text(monitor_.load_text().c_str());
    }

    void command(bool end)
    {
        if (!system_.command(monitor_.selected(), end)) {
            system_.message("That task belongs to the system.");
        }
        refresh();
    }
    void end_task()
    {
        command(true);
    }
    void switch_to()
    {
        command(false);
    }

    TaskSystem &system_;
    TaskMonitor monitor_;
    pp::Label *rows_[TaskMonitor::ROWS];
    pp::Label *memory_;
    pp::Label *load_;
};

} // namespace taskman

#endif
