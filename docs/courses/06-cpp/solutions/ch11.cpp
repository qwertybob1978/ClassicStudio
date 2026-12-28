// Chapter 11: composition and the composite pattern.
#include "cpptest.hpp"

namespace
{

class Entry
{
  public:
    Entry() : next(0)
    {
    }
    virtual ~Entry()
    {
    }
    virtual long size() const = 0;
    Entry *next;
};

class File : public Entry
{
  public:
    explicit File(long size) : size_(size)
    {
    }
    virtual long size() const
    {
        return size_;
    }

  private:
    long size_;
};

// A folder is an entry made of entries, which it owns.
class Folder : public Entry
{
  public:
    Folder() : first_(0)
    {
    }
    virtual ~Folder()
    {
        while (first_ != 0) {
            Entry *next_one = first_->next;
            delete first_;
            first_ = next_one;
        }
    }
    void add(Entry *entry) // takes ownership
    {
        if (entry == 0) return;
        entry->next = first_;
        first_ = entry;
    }
    virtual long size() const
    {
        long total = 0;
        for (const Entry *e = first_; e != 0; e = e->next) total += e->size();
        return total;
    }

  private:
    Folder(const Folder &);
    Folder &operator=(const Folder &);
    Entry *first_;
};

void sizes_add_up_through_the_tree()
{
    Folder root;
    Folder *games = new Folder;
    games->add(new File(40000L));
    games->add(new File(30000L));
    root.add(games);
    root.add(new File(5));
    CHECK_EQ(root.size(), 70005L);
    CHECK_EQ(Folder().size(), 0L);
}

} // namespace

int main()
{
    sizes_add_up_through_the_tree();
    return cpptest::report();
}
