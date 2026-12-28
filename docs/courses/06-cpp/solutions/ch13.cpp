// Chapter 13: signals and slots (the observer), tested with a mock that records the order.
#include "cpptest.hpp"

namespace
{

class Listener
{
  public:
    virtual ~Listener()
    {
    }
    virtual void score_changed(int score) = 0;
};

class Score
{
  public:
    enum { MAXIMUM = 4 };

    Score() : points_(0), count_(0)
    {
    }
    bool connect(Listener &listener)
    {
        if (count_ == MAXIMUM) return false;
        listeners_[count_++] = &listener;
        return true;
    }
    // Before a listener ends it must disconnect: the sender only has its address.
    void disconnect(Listener &listener)
    {
        int kept = 0;
        for (int i = 0; i < count_; ++i)
            if (listeners_[i] != &listener) listeners_[kept++] = listeners_[i];
        count_ = kept;
    }
    void add(int points)
    {
        if (points == 0) return;
        points_ += points;
        for (int i = 0; i < count_; ++i) listeners_[i]->score_changed(points_);
    }

  private:
    int points_;
    Listener *listeners_[MAXIMUM];
    int count_;
};

class Recorder : public Listener
{
  public:
    Recorder(char name, char *log) : name_(name), log_(log)
    {
    }
    virtual void score_changed(int)
    {
        const size_t length = strlen(log_);
        log_[length] = name_;
        log_[length + 1] = 0;
    }

  private:
    char name_;
    char *log_;
};

void listeners_are_called_in_order()
{
    char log[16] = "";
    Score score;
    Recorder panel('p', log), sound('s', log);
    CHECK(score.connect(panel));
    CHECK(score.connect(sound));
    score.add(10);
    score.add(0); // nothing changed: nobody is told
    CHECK_TEXT(log, "ps");
    score.disconnect(panel);
    score.add(5);
    CHECK_TEXT(log, "pss");
}

} // namespace

int main()
{
    listeners_are_called_in_order();
    return cpptest::report();
}
