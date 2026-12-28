#ifndef CMS_PP_EX_DOS_FILE_SYSTEM_HPP
#define CMS_PP_EX_DOS_FILE_SYSTEM_HPP

/*
 * FileSystem over DOS. DOS is not re-entrant, so every call is made with the kernel's scheduler
 * suspended; a long copy does so block by block and keeps the desktop alive in between.
 */

#include <direct.h>
#include <dos.h>
#include <i86.h>
#include <io.h>
#include <string.h>

#include "file_system.hpp"

#pragma disable_message(389, 716)
extern "C" {
#include "FreeRTOS.h"
#include "task.h"
}
#pragma enable_message(389, 716)

namespace files
{

/** Keeps the other tasks away from DOS for as long as it exists. */
class DosCall
{
  public:
    DosCall()
    {
        vTaskSuspendAll();
    }
    ~DosCall()
    {
        (void)xTaskResumeAll();
    }

  private:
    DosCall(const DosCall &);
    DosCall &operator=(const DosCall &);
};

class DosFileSystem : public FileSystem
{
  public:
    enum { BLOCK = 2048 };

    virtual bool drive_exists(int drive)
    {
        union REGS r;

        r.w.ax = 0x4409; /* is the device remote: fails for a drive there is not */
        r.h.bl = static_cast<unsigned char>(drive);
        {
            DosCall call;
            intdos(&r, &r);
        }
        return !r.w.cflag;
    }

    virtual void current_directory(Path &directory)
    {
        char buffer[MAX_PATH_LENGTH];
        unsigned drive = 0;

        _dos_getdrive(&drive);
        directory.clear();
        directory.append(static_cast<char>('A' + drive - 1));
        directory.append(":\\");
        {
            DosCall call;

            if (getcwd(buffer, sizeof buffer) != 0) {
                directory.assign(buffer);
            }
        }
    }

    virtual bool find_first(const char *pattern, Found &found)
    {
        struct find_t data;
        unsigned error;

        {
            DosCall call;
            error = _dos_findfirst(pattern, _A_NORMAL | _A_RDONLY | _A_HIDDEN | _A_SYSTEM | _A_SUBDIR,
                                   &data);
        }
        return take(error, data, found);
    }

    virtual bool find_next(Found &found)
    {
        struct find_t data;
        unsigned error;

        memcpy(&data, found.state, sizeof data);
        {
            DosCall call;
            error = _dos_findnext(&data);
        }
        return take(error, data, found);
    }

    virtual bool attributes(const char *path, unsigned &attribute)
    {
        DosCall call;

        return _dos_getfileattr(path, &attribute) == 0;
    }

    virtual void canonical(const char *path, Path &result)
    {
        result.assign(path);
#if !defined(__386__) /* the extender does not pass int 21h 60h on */
        char out[MAX_PATH_LENGTH + 16];
        union REGS r;
        struct SREGS s;
        const char __far *from = path;
        char __far *to = out;

        segread(&s);
        s.ds = FP_SEG(from);
        r.w.si = FP_OFF(from);
        s.es = FP_SEG(to);
        r.w.di = FP_OFF(to);
        r.h.ah = 0x60;
        {
            DosCall call;
            intdosx(&r, &r, &s);
        }
        if (!r.w.cflag) {
            result.assign(out);
        }
#endif
    }

    virtual bool remove_file(const char *path)
    {
        DosCall call;

        return unlink(path) == 0;
    }

    virtual bool remove_directory(const char *path)
    {
        DosCall call;

        return rmdir(path) == 0;
    }

    virtual bool make_directory(const char *path)
    {
        DosCall call;

        return mkdir(path) == 0;
    }

    virtual bool copy_file(const char *source, const char *target, CopyProgress &progress)
    {
        static char block[BLOCK];
        int in = 0;
        int out = 0;
        unsigned got = 0;
        unsigned put = 0;
        unsigned date = 0;
        unsigned time = 0;
        unsigned error;
        bool done = true;

        {
            DosCall call;
            error = _dos_open(source, 0, &in);
        }
        if (error != 0) {
            return false;
        }
        {
            DosCall call;

            error = _dos_creat(target, _A_NORMAL, &out);
            if (error != 0) {
                _dos_close(in);
                return false;
            }
        }
        do {
            {
                DosCall call;

                error = _dos_read(in, block, BLOCK, &got);
                if (error == 0 && got != 0) {
                    error = _dos_write(out, block, got, &put);
                }
            }
            if (error != 0 || (got != 0 && put != got)) {
                done = false; /* a full disk writes less than asked */
            } else if (!progress.keep_going()) {
                done = false;
            }
        } while (done && got == BLOCK);

        DosCall call;

        if (_dos_getftime(in, &date, &time) == 0) {
            (void)_dos_setftime(out, date, time);
        }
        _dos_close(in);
        if (_dos_close(out) != 0) {
            done = false;
        }
        if (!done) {
            (void)unlink(target); /* half a file is worse than none */
        }
        return done;
    }

  private:
    static bool take(unsigned error, const struct find_t &data, Found &found)
    {
        if (error != 0) {
            return false;
        }
        memcpy(found.state, &data, sizeof data);
        found.name.assign(data.name);
        found.attribute = static_cast<unsigned char>(data.attrib);
        found.size = data.size;
        found.date = data.wr_date;
        return true;
    }
};

} // namespace files

#endif
