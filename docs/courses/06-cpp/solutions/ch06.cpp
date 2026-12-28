// Chapter 6: new, delete and who owns what. Leaks are counted.
#include "cpptest.hpp"

namespace
{

int live_notes = 0;

class Note
{
  public:
    explicit Note(int pitch) : next(0), pitch_(pitch)
    {
        ++live_notes;
    }
    ~Note()
    {
        --live_notes;
    }
    int pitch() const
    {
        return pitch_;
    }
    Note *next;

  private:
    int pitch_;
};

// The tune owns its notes: add() takes ownership, the destructor deletes.
class Tune
{
  public:
    Tune() : first_(0), last_(0), length_(0)
    {
    }
    ~Tune()
    {
        clear();
    }
    bool add(int pitch)
    {
        Note *note = new Note(pitch);
        if (note == 0) return false;
        if (last_ == 0) first_ = note;
        else last_->next = note;
        last_ = note;
        ++length_;
        return true;
    }
    void clear()
    {
        while (first_ != 0) {
            Note *next = first_->next;
            delete first_;
            first_ = next;
        }
        last_ = 0;
        length_ = 0;
    }
    int length() const
    {
        return length_;
    }

  private:
    Tune(const Tune &); // chapter 7 says why
    Tune &operator=(const Tune &);

    Note *first_;
    Note *last_;
    int length_;
};

void the_tune_frees_its_notes()
{
    {
        Tune tune;
        CHECK(tune.add(60));
        CHECK(tune.add(64));
        CHECK_EQ(tune.length(), 2);
        CHECK_EQ(live_notes, 2);
        tune.clear();
        CHECK_EQ(live_notes, 0);
        tune.add(67);
    }
    CHECK_EQ(live_notes, 0);
}

} // namespace

int main()
{
    the_tune_frees_its_notes();
    return cpptest::report();
}
