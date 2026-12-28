// Chapter 15: SOLID. A report that depends on interfaces, so it can be tested.
#include <stdio.h>

#include "cpptest.hpp"

namespace
{

class Source
{
  public:
    virtual ~Source()
    {
    }
    virtual int count() const = 0;
    virtual long amount(int index) const = 0;
};

class Sink
{
  public:
    virtual ~Sink()
    {
    }
    virtual void line(const char *text) = 0;
};

// One job: add up and say so. It knows no file and no screen.
void write_total(const Source &source, Sink &sink)
{
    long total = 0;
    for (int i = 0; i < source.count(); ++i) total += source.amount(i);
    char text[40];
    sprintf(text, "TOTAL %ld", total);
    sink.line(text);
}

class Amounts : public Source
{
  public:
    Amounts(const long *values, int count) : values_(values), count_(count)
    {
    }
    virtual int count() const
    {
        return count_;
    }
    virtual long amount(int index) const
    {
        return values_[index];
    }

  private:
    const long *values_;
    int count_;
};

class Memory : public Sink
{
  public:
    Memory()
    {
        text[0] = 0;
    }
    virtual void line(const char *line_text)
    {
        strncpy(text, line_text, sizeof(text) - 1);
        text[sizeof(text) - 1] = 0;
    }
    char text[40];
};

void the_report_needs_no_file()
{
    const long values[] = {100, 250, -50};
    const Amounts source(values, 3);
    Memory sink;
    write_total(source, sink);
    CHECK_TEXT(sink.text, "TOTAL 300");
    write_total(Amounts(values, 0), sink);
    CHECK_TEXT(sink.text, "TOTAL 0");
}

} // namespace

int main()
{
    the_report_needs_no_file();
    return cpptest::report();
}
