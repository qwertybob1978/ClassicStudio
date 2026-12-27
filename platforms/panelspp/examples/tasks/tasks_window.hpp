#ifndef CMS_PP_EX_TASKS_WINDOW_HPP
#define CMS_PP_EX_TASKS_WINDOW_HPP

/* The window of the task list: a check box for each task, a bar, a count and Clear. */

#include "pp/window.hpp"
#include "task_list.hpp"

namespace tasks
{

class TasksWindow : public pp::Window
{
  public:
    explicit TasksWindow(pp::Backend &backend) : pp::Window(backend), bar_(0), count_(0)
    {
        for (int i = 0; i < TaskList::CAPACITY; ++i) {
            boxes_[i] = 0;
        }
        list_.add("Read the chapter");
        list_.add("Build the example");
        list_.add("Change one thing");
        list_.add("Write a test");
    }

    bool start()
    {
        if (!open("Tasks", 200, 110)) {
            return false;
        }
        for (int i = 0; i < list_.size(); ++i) {
            boxes_[i] = add(new pp::CheckBox(pp::Rect(4, 4 + i * 16, 192, 14),
                                             list_.at(i).name.c_str(), list_.at(i).done));
            if (boxes_[i] == 0 || !boxes_[i]->toggled.connect(*this, &TasksWindow::update)) {
                return false;
            }
        }
        bar_ = add(new pp::ProgressBar(pp::Rect(4, 72, 192, 8), 0, list_.size()));
        count_ = add(new pp::Label(4, 90, ""));
        pp::Button *clear = add(new pp::Button(pp::Rect(132, 86, 64, 16), "Clear"));

        if (bar_ == 0 || count_ == 0 || clear == 0 ||
            !clear->clicked.connect(*this, &TasksWindow::on_clear)) {
            return false;
        }
        update();
        return true;
    }

  private:
    /** Takes the check marks into the model and shows the count. */
    void update()
    {
        for (int i = 0; i < list_.size(); ++i) {
            list_.set_done(i, boxes_[i]->checked());
        }
        bar_->set_value(list_.done_count());

        pp::Text<pp::Label::CAPACITY> line;
        line.append_number(list_.done_count());
        line.append(" of ");
        line.append_number(list_.size());
        line.append(" done");
        count_->set_text(line.c_str());
    }

    void on_clear()
    {
        for (int i = 0; i < list_.size(); ++i) {
            list_.set_done(i, false);
            boxes_[i]->set_checked(false);
        }
        update();
    }

    TaskList list_;
    pp::CheckBox *boxes_[TaskList::CAPACITY];
    pp::ProgressBar *bar_;
    pp::Label *count_;
};

} // namespace tasks

#endif
