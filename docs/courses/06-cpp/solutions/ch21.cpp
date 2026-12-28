// Chapter 21: files, and errors without exceptions.
#include "cpptest.hpp"

namespace
{

enum Result { OK, CANNOT_OPEN, CANNOT_WRITE, BAD_DATA };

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
    bool close() // writing can fail only when the file is closed
    {
        const bool good = file_ != 0 && fclose(file_) == 0;
        file_ = 0;
        return good;
    }

  private:
    File(const File &);
    File &operator=(const File &);
    FILE *file_;
};

Result save_score(const char *name, long score)
{
    File file(name, "w");
    if (!file.ok()) return CANNOT_OPEN;
    if (fprintf(file.get(), "%ld\n", score) < 0 || !file.close()) return CANNOT_WRITE;
    return OK;
}

// The score is changed only when the whole load worked.
Result load_score(const char *name, long &score)
{
    File file(name, "r");
    if (!file.ok()) return CANNOT_OPEN;
    long value = 0;
    if (fscanf(file.get(), "%ld", &value) != 1 || value < 0) return BAD_DATA;
    score = value;
    return OK;
}

void save_and_load()
{
    long score = -1;
    CHECK_EQ(save_score("ch21.tmp", 1234), OK);
    CHECK_EQ(load_score("ch21.tmp", score), OK);
    CHECK_EQ(score, 1234);
    {
        File file("ch21.tmp", "w");
        CHECK(file.ok());
        fputs("garbage", file.get());
    }
    CHECK_EQ(load_score("ch21.tmp", score), BAD_DATA);
    CHECK_EQ(score, 1234);
    remove("ch21.tmp");
    CHECK_EQ(load_score("ch21.tmp", score), CANNOT_OPEN);
}

} // namespace

int main()
{
    save_and_load();
    return cpptest::report();
}
