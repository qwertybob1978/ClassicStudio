#ifndef CMS_PP_EX_FILE_SYSTEM_HPP
#define CMS_PP_EX_FILE_SYSTEM_HPP

/* What the File Manager needs from the system under it. */

#include "pp/text.hpp"

namespace files
{

enum { MAX_PATH_LENGTH = 128 };

/* The attribute bits of DOS. */
enum { READ_ONLY = 0x01, VOLUME_LABEL = 0x08, DIRECTORY = 0x10 };

typedef pp::Text<MAX_PATH_LENGTH + 15> Path;

/** One entry of a directory, and the state of the search that found it. */
struct Found {
    Found() : attribute(0), size(0), date(0)
    {
        for (int i = 0; i < STATE; ++i) {
            state[i] = 0;
        }
    }

    enum { STATE = 64 };

    char state[STATE]; /* the system's */
    pp::Text<12> name;
    unsigned attribute;
    unsigned long size;
    unsigned date; /* DOS: years after 1980, month, day */
};

/** Told how a long copy goes, and asked whether to go on. */
class CopyProgress
{
  public:
    virtual ~CopyProgress()
    {
    }
    virtual void copying(const char *source) = 0;
    /** Called between two blocks. False: the user gave up. */
    virtual bool keep_going() = 0;
};

class FileSystem
{
  public:
    virtual ~FileSystem()
    {
    }

    /** drive: 1 is A. */
    virtual bool drive_exists(int drive) = 0;
    virtual void current_directory(Path &directory) = 0;
    /** pattern: a folder and "*.*". */
    virtual bool find_first(const char *pattern, Found &found) = 0;
    virtual bool find_next(Found &found) = 0;
    /** True when the path is there; attribute says what it is. */
    virtual bool attributes(const char *path, unsigned &attribute) = 0;
    /** One spelling of a path, so that two spellings of a file compare equal. */
    virtual void canonical(const char *path, Path &result) = 0;
    virtual bool remove_file(const char *path) = 0;
    virtual bool remove_directory(const char *path) = 0;
    virtual bool make_directory(const char *path) = 0;
    /** Copies a file with its date. A copy that fails leaves nothing behind. */
    virtual bool copy_file(const char *source, const char *target, CopyProgress &progress) = 0;
};

} // namespace files

#endif
