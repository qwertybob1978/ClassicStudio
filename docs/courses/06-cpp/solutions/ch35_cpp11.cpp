// Chapter 35: the Tune of chapter 6 again in C++11, on the PC only.
#include <memory>
#include <vector>

#include "cpptest.hpp"

namespace
{

struct Note {
    int pitch;
};

class Tune
{
  public:
    void add(int pitch)
    {
        notes_.emplace_back(new Note{pitch});
    }
    void clear() noexcept
    {
        notes_.clear();
    }
    long pitches() const
    {
        long total = 0;
        for (const auto &note : notes_) total += note->pitch;
        return total;
    }
    std::size_t length() const
    {
        return notes_.size();
    }

  private:
    std::vector<std::unique_ptr<Note>> notes_; // owns: no destructor to write, no copying
};

void nothing_to_delete()
{
    Tune tune;
    tune.add(60);
    tune.add(64);
    CHECK_EQ(static_cast<long>(tune.length()), 2);
    CHECK_EQ(tune.pitches(), 124);
    tune.clear();
    CHECK_EQ(static_cast<long>(tune.length()), 0);
}

} // namespace

int main()
{
    nothing_to_delete();
    return cpptest::report();
}
