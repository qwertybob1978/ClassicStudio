#ifndef CMS_PP_EX_FILE_MANAGER_HPP
#define CMS_PP_EX_FILE_MANAGER_HPP

/*
 * The model of the File Manager: the list of drives or of a folder, the selection, and copy, paste
 * and delete of files and whole folders. A step that must be confirmed leaves a question; the answer
 * comes back with answer().
 */

#include <ctype.h>
#include <string.h>

#include "file_system.hpp"

namespace files
{

struct Entry {
    Entry() : attribute(0), size(0), date(0)
    {
    }

    pp::Text<12> name;
    unsigned attribute; /* a drive is a folder */
    unsigned long size;
    unsigned date;
};

class FileManager
{
  public:
    enum { MAX_ENTRIES = 400, DEPTH = 16 };
    enum Question { NO_QUESTION, REPLACE, DELETE };

    typedef pp::Text<79> Status;

    explicit FileManager(FileSystem &system)
        : system_(system), count_(0), selected_(0), top_(0), rows_(1), question_(NO_QUESTION),
          progress_(0), stopped_(false), pending_attribute_(0)
    {
    }

    /** Opens the current folder. */
    void start()
    {
        clipboard_.clear();
        question_ = NO_QUESTION;
        system_.current_directory(directory_);
        selected_ = top_ = 0;
        read_directory();
    }

    void set_progress(CopyProgress &progress)
    {
        progress_ = &progress;
    }

    /* The list. */
    int count() const
    {
        return count_;
    }
    const Entry &entry(int index) const
    {
        return entries_[index];
    }
    int selected() const
    {
        return selected_;
    }
    int top() const
    {
        return top_;
    }
    /** The list shows this many rows. */
    void set_rows(int rows)
    {
        rows_ = rows < 1 ? 1 : rows;
        keep_in_view();
    }
    int rows() const
    {
        return rows_;
    }
    bool showing_drives() const
    {
        return directory_.empty();
    }
    const char *directory() const
    {
        return directory_.c_str();
    }
    const char *title() const
    {
        return directory_.empty() ? "Drives" : directory_.c_str();
    }
    const char *status() const
    {
        return status_.c_str();
    }
    void set_status(const char *text)
    {
        status_.assign(text);
    }
    Question question() const
    {
        return question_;
    }
    const char *clipboard() const
    {
        return clipboard_.c_str();
    }

    /** The text of the row of an entry. */
    Status row_text(int index) const
    {
        Status text;

        if (index < 0 || index >= count_) {
            return text;
        }
        const Entry &item = entries_[index];

        if (showing_drives()) {
            text.append("Drive ");
            text.append(item.name.c_str());
        } else if ((item.attribute & DIRECTORY) != 0) {
            text.append_left(item.name.c_str(), 12);
            text.append("      <folder>");
        } else {
            text.append_left(item.name.c_str(), 12);
            text.append(' ');
            text.append_right(static_cast<long>(item.size), 10);
            text.append("  ");
            text.append_number(static_cast<long>(item.date & 31u), 2);
            text.append('-');
            text.append_number(static_cast<long>((item.date >> 5) & 15u), 2);
            text.append('-');
            text.append_number(static_cast<long>((80u + (item.date >> 9)) % 100u), 2);
        }
        return text;
    }

    /* Moving about. */
    void select(int index)
    {
        if (index >= count_) {
            index = count_ - 1;
        }
        selected_ = index < 0 ? 0 : index;
        keep_in_view();
    }
    void open_selected()
    {
        if (selected_ >= count_) {
            return;
        }
        const Entry &item = entries_[selected_];

        if (showing_drives()) {
            directory_.assign(item.name.c_str());
            directory_.append('\\');
        } else if ((item.attribute & DIRECTORY) != 0) {
            if (!join(directory_, directory_.c_str(), item.name.c_str())) {
                status_.assign("The path is too long");
                return;
            }
        } else {
            return;
        }
        selected_ = top_ = 0;
        read_directory();
    }
    void up()
    {
        go_up();
        selected_ = top_ = 0;
        read_directory();
    }
    void drives()
    {
        directory_.clear();
        selected_ = top_ = 0;
        read_directory();
    }
    void page_up()
    {
        select(selected_ - rows_);
    }
    void page_down()
    {
        select(selected_ + rows_);
    }

    /* Copy, paste and delete. */
    void copy()
    {
        Path path;

        if (!selected_path(path)) {
            status_.assign("Select a file or folder");
            return;
        }
        clipboard_.assign(path.c_str());
        status_.assign("Copied ");
        status_.append(name_of(clipboard_.c_str()));
        status_.append(": open a folder and Paste");
    }

    void paste()
    {
        unsigned other = 0;

        if (clipboard_.empty()) {
            status_.assign("Copy something first");
            return;
        }
        if (showing_drives()) {
            status_.assign("Open a drive or folder to paste into");
            return;
        }
        if (!system_.attributes(clipboard_.c_str(), pending_attribute_)) {
            status_.assign("What was copied is not there any more");
            return;
        }
        source_.assign(clipboard_.c_str());
        if (!join(target_, directory_.c_str(), name_of(clipboard_.c_str()))) {
            status_.assign("The path would be too long");
            return;
        }
        system_.canonical(source_.c_str(), from_name_);
        system_.canonical(target_.c_str(), to_name_);
        if (same_start(from_name_.c_str(), to_name_.c_str())) {
            char next = to_name_.c_str()[from_name_.length()];

            if (next == '\0' || next == '\\') {
                status_.assign(next == '\0' ? "It is in this folder already"
                                            : "A folder cannot go into itself");
                return;
            }
        }
        if (system_.attributes(target_.c_str(), other)) {
            if ((other & DIRECTORY) != (pending_attribute_ & DIRECTORY)) {
                status_.assign("Something else has that name here");
                return;
            }
            status_.assign((pending_attribute_ & DIRECTORY) != 0 ? "Replace files in "
                                                                 : "Replace ");
            status_.append(name_of(target_.c_str()));
            status_.append('?');
            question_ = REPLACE;
            return;
        }
        do_paste();
    }

    void remove()
    {
        Path path;

        if (!selected_path(path) || !system_.attributes(path.c_str(), pending_attribute_)) {
            status_.assign("Select a file or folder");
            return;
        }
        source_.assign(path.c_str());
        status_.assign("Delete ");
        status_.append(name_of(path.c_str()));
        status_.append((pending_attribute_ & DIRECTORY) != 0 ? " and all in it?" : "?");
        question_ = DELETE;
    }

    /** The answer to the question. */
    void answer(bool yes)
    {
        Question asked = question_;

        question_ = NO_QUESTION;
        if (asked == REPLACE) {
            if (yes) {
                do_paste();
            } else {
                status_.assign("Nothing pasted");
            }
        } else if (asked == DELETE) {
            if (!yes) {
                status_.assign("Nothing deleted");
                return;
            }
            bool removed = remove_tree(pending_attribute_, 0);

            read_directory();
            status_.assign(removed ? "Deleted" : "Not all deleted: read-only or in use");
        }
    }

    void read_directory()
    {
        count_ = 0;
        if (showing_drives()) {
            for (int drive = 1; drive <= 26; ++drive) {
                if (system_.drive_exists(drive)) {
                    Entry item;

                    item.name.append(static_cast<char>('A' + drive - 1));
                    item.name.append(':');
                    item.attribute = DIRECTORY;
                    insert(item);
                }
            }
            status_.assign("Drives");
        } else {
            Path pattern;
            Found found;
            unsigned attribute = 0;
            bool more = join(pattern, directory_.c_str(), "*.*") &&
                        system_.find_first(pattern.c_str(), found);

            while (more) {
                if (!dots(found) && (found.attribute & VOLUME_LABEL) == 0) {
                    Entry item;

                    item.name.assign(found.name.c_str());
                    item.attribute = found.attribute;
                    item.size = found.size;
                    item.date = found.date;
                    insert(item);
                }
                more = system_.find_next(found);
            }
            if (count_ == 0 && directory_.length() <= 3 &&
                !system_.attributes(directory_.c_str(), attribute)) {
                status_.assign("The drive is not ready");
            } else {
                status_.clear();
                status_.append_number(count_);
                status_.append(count_ == 1 ? " item" : " items");
                if (count_ >= MAX_ENTRIES) {
                    status_.append(" (more not shown)");
                }
            }
        }
        select(selected_);
    }

    static const char *name_of(const char *path)
    {
        const char *slash = strrchr(path, '\\');

        return slash != 0 ? slash + 1 : path;
    }

    /** folder and name with one backslash between; false when the result would be too long. */
    static bool join(Path &path, const char *folder, const char *name)
    {
        size_t length = strlen(folder);
        Path result;

        if (length + strlen(name) + 2 > MAX_PATH_LENGTH) {
            return false;
        }
        result.assign(folder);
        if (length > 0 && folder[length - 1] != '\\') {
            result.append('\\');
        }
        result.append(name);
        path.assign(result.c_str());
        return true;
    }

  private:
    static bool dots(const Found &found)
    {
        return found.name.equals(".") || found.name.equals("..");
    }

    /* True when text begins with start, capitals or not. */
    static bool same_start(const char *start, const char *text)
    {
        while (*start != '\0') {
            if (tolower(static_cast<unsigned char>(*start)) !=
                tolower(static_cast<unsigned char>(*text))) {
                return false;
            }
            ++start;
            ++text;
        }
        return true;
    }

    /* Folders first, then by name. */
    static bool before(const Entry &a, const Entry &b)
    {
        bool a_folder = (a.attribute & DIRECTORY) != 0;
        bool b_folder = (b.attribute & DIRECTORY) != 0;

        if (a_folder != b_folder) {
            return a_folder;
        }
        return strcmp(a.name.c_str(), b.name.c_str()) < 0;
    }

    void insert(const Entry &item)
    {
        int at = count_;

        if (count_ >= MAX_ENTRIES) {
            return;
        }
        while (at > 0 && before(item, entries_[at - 1])) {
            entries_[at] = entries_[at - 1];
            --at;
        }
        entries_[at] = item;
        ++count_;
    }

    void keep_in_view()
    {
        if (selected_ < top_) {
            top_ = selected_;
        }
        if (selected_ >= top_ + rows_) {
            top_ = selected_ - rows_ + 1;
        }
        if (top_ > count_ - rows_) {
            top_ = count_ - rows_;
        }
        if (top_ < 0) {
            top_ = 0;
        }
    }

    void go_up()
    {
        if (directory_.length() <= 3) {
            directory_.clear();
            return;
        }
        const char *path = directory_.c_str();
        const char *slash = strrchr(path, '\\');

        if (slash != 0) {
            Path shorter;
            /* "C:\GAMES" goes up to "C:\", which keeps its backslash. */
            const char *end = slash == path + 2 ? slash + 1 : slash;

            for (const char *p = path; p < end; ++p) {
                shorter.append(*p);
            }
            directory_.assign(shorter.c_str());
        }
    }

    /* The path of the selected file or folder. */
    bool selected_path(Path &path) const
    {
        if (showing_drives() || selected_ >= count_) {
            return false;
        }
        return join(path, directory_.c_str(), entries_[selected_].name.c_str());
    }

    /* The two walks extend source_ and target_ in place and cut them back again: a program's stack
     * is small, and a path is long. */
    static bool extend(Path &path, const char *name)
    {
        return join(path, path.c_str(), name);
    }

    /* Removes source_, a file or a folder with all in it. */
    bool remove_tree(unsigned attribute, int depth)
    {
        if ((attribute & DIRECTORY) == 0) {
            return (attribute & READ_ONLY) == 0 && system_.remove_file(source_.c_str());
        }
        if (depth > DEPTH) {
            return false;
        }
        int length = source_.length();

        for (;;) {
            /* Start again after every removal: the folder has changed under the search. */
            Found found;

            if (!extend(source_, "*.*")) {
                return false;
            }
            bool more = system_.find_first(source_.c_str(), found);

            source_.truncate(length);
            while (more && dots(found)) {
                more = system_.find_next(found);
            }
            if (!more) {
                break;
            }
            if (!extend(source_, found.name.c_str())) {
                return false;
            }
            bool removed = remove_tree(found.attribute, depth + 1);

            source_.truncate(length);
            if (!removed) {
                return false;
            }
        }
        return system_.remove_directory(source_.c_str());
    }

    /* Passes the question on, and remembers a "no". */
    class Watch : public CopyProgress
    {
      public:
        Watch() : manager(0)
        {
        }
        virtual void copying(const char *source)
        {
            (void)source;
        }
        virtual bool keep_going()
        {
            if (!manager->progress_->keep_going()) {
                manager->stopped_ = true;
            }
            return !manager->stopped_;
        }

        FileManager *manager;
    };

    /* Copies source_ to target_. */
    bool copy_tree(unsigned attribute, int depth)
    {
        Found found;
        unsigned other = 0;
        bool done = true;

        if ((attribute & DIRECTORY) == 0) {
            if (progress_ == 0) {
                return false;
            }
            progress_->copying(source_.c_str());
            return system_.copy_file(source_.c_str(), target_.c_str(), watch_);
        }
        if (depth > DEPTH) {
            return false;
        }
        if (!system_.attributes(target_.c_str(), other)) {
            done = system_.make_directory(target_.c_str());
        } else if ((other & DIRECTORY) == 0) {
            done = false;
        }
        int from = source_.length();
        int to = target_.length();

        if (!done || !extend(source_, "*.*")) {
            return false;
        }
        bool more = system_.find_first(source_.c_str(), found);

        source_.truncate(from);
        while (more && done && !stopped_) {
            if (!dots(found) && (found.attribute & VOLUME_LABEL) == 0) {
                done = extend(source_, found.name.c_str()) && extend(target_, found.name.c_str()) &&
                       copy_tree(found.attribute, depth + 1);
                source_.truncate(from);
                target_.truncate(to);
            }
            more = system_.find_next(found);
        }
        return done && !stopped_;
    }

    void do_paste()
    {
        stopped_ = false;
        watch_.manager = this;

        bool done = copy_tree(pending_attribute_, 0);

        read_directory();
        status_.assign(done       ? "Pasted"
                       : stopped_ ? "Stopped"
                                  : "Not copied: disk full, read-only or not readable");
    }

    FileSystem &system_;
    Entry entries_[MAX_ENTRIES];
    Path directory_; /* "C:\" or "C:\GAMES"; empty: the list of drives */
    Path clipboard_;
    Path source_;
    Path target_;
    Path from_name_; /* the two in one spelling, to compare them */
    Path to_name_;
    Status status_;
    int count_;
    int selected_;
    int top_;
    int rows_;
    Question question_;
    CopyProgress *progress_;
    Watch watch_;
    bool stopped_;
    unsigned pending_attribute_;
};

} // namespace files

#endif
