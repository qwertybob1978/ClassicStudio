// Chapter 7: RAII, the rule of three and failure paths.
#include "cpptest.hpp"

namespace
{

// A block of memory that copies itself properly.
class Buffer
{
  public:
    explicit Buffer(int size) : data_(new char[size]), size_(data_ != 0 ? size : 0)
    {
        if (data_ != 0) memset(data_, 0, static_cast<size_t>(size_));
    }
    ~Buffer()
    {
        delete[] data_;
    }
    Buffer(const Buffer &other) : data_(new char[other.size_]), size_(data_ != 0 ? other.size_ : 0)
    {
        if (data_ != 0) memcpy(data_, other.data_, static_cast<size_t>(size_));
    }
    Buffer &operator=(const Buffer &other)
    {
        if (this != &other) {
            char *fresh = new char[other.size_];
            if (fresh != 0) {
                memcpy(fresh, other.data_, static_cast<size_t>(other.size_));
                delete[] data_;
                data_ = fresh;
                size_ = other.size_;
            }
        }
        return *this;
    }
    int size() const
    {
        return size_;
    }
    char &at(int index) // a bad index gets a harmless spare byte
    {
        return index >= 0 && index < size_ ? data_[index] : spare_;
    }

  private:
    char *data_;
    int size_;
    char spare_;
};

// A file that is closed on every way out of the block.
class File
{
  public:
    File(const char *name, const char *mode) : file_(fopen(name, mode))
    {
    }
    ~File()
    {
        if (file_ != 0) fclose(file_);
    }
    bool ok() const
    {
        return file_ != 0;
    }
    FILE *get() const
    {
        return file_;
    }

  private:
    File(const File &);
    File &operator=(const File &);
    FILE *file_;
};

bool save(const char *name, const char *text)
{
    File file(name, "wb");
    if (!file.ok()) return false;
    return fputs(text, file.get()) >= 0;
}

void a_copy_is_independent()
{
    Buffer first(4);
    first.at(0) = 'a';
    Buffer second(first);
    second.at(0) = 'b';
    CHECK_EQ(first.at(0), 'a');
    Buffer third(1);
    third = second;
    third = third;
    CHECK_EQ(third.size(), 4);
    CHECK_EQ(third.at(0), 'b');
}

void a_failure_is_reported()
{
    CHECK(!save("no/such/folder/x.txt", "text"));
    CHECK(save("ch07.tmp", "text"));
    remove("ch07.tmp");
}

} // namespace

int main()
{
    a_copy_is_independent();
    a_failure_is_reported();
    return cpptest::report();
}
