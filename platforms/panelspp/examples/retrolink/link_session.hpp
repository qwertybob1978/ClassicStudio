#ifndef CMS_PP_EX_LINK_SESSION_HPP
#define CMS_PP_EX_LINK_SESSION_HPP

/*
 * The target side of the IDE's serial link: the port and speed chosen, the agent of
 * platforms/retrolink, the file being received and the last lines of the log.
 */

#include <string.h>

#include "link_system.hpp"
#include "pp/text.hpp"

extern "C" {
#include "retrolink.h"
}

namespace link
{

typedef pp::Text<43> Line;

class LinkSession
{
  public:
    enum { LOG_LINES = 7 };

    explicit LinkSession(LinkSystem &system)
        : system_(system), speed_(0), port_(1), version_(0), received_(0), running_(false),
          receiving_(false), changes_(0)
    {
    }

    ~LinkSession()
    {
        stop();
    }

    bool running() const
    {
        return running_;
    }
    int port() const
    {
        return port_;
    }
    unsigned long speed() const
    {
        static const unsigned long SPEEDS[] = {9600ul, 19200ul, 38400ul, 57600ul, 115200ul};

        return SPEEDS[speed_];
    }
    const Line &line(int index) const
    {
        return lines_[index];
    }
    /** Grows whenever something shown has changed. */
    unsigned long changes() const
    {
        return changes_;
    }
    const char *status() const
    {
        return !running_ ? "Stopped. Press the arrow to listen."
                         : agent_.version != 0 ? "Connected to the IDE"
                                               : "Listening: connect from the IDE";
    }

    /** False, with a note, while the link runs: port and speed are chosen before. */
    bool next_port()
    {
        if (!may_change()) {
            return false;
        }
        port_ = 3 - port_;
        ++changes_;
        return true;
    }
    bool next_speed()
    {
        if (!may_change()) {
            return false;
        }
        speed_ = (speed_ + 1) % 5;
        ++changes_;
        return true;
    }

    void toggle()
    {
        if (running_) {
            stop();
            note("Stopped");
        } else {
            start();
        }
    }

    void stop()
    {
        if (!running_) {
            return;
        }
        abandon();
        system_.close_port();
        running_ = false;
        ++changes_;
    }

    /** Feeds what has arrived to the agent and notes what the IDE typed. */
    void serve()
    {
        unsigned char byte;
        unsigned int budget = 2048;

        if (!running_) {
            return;
        }
        while (budget != 0 && system_.receive(byte)) {
            rl_agent_feed(&agent_, byte);
            --budget;
        }
        if (agent_.version != version_) {
            version_ = agent_.version;
            note(version_ != 0 ? "Host connected" : "Host disconnected");
            if (version_ != 0) {
                (void)rl_agent_log(&agent_, 1, "DOS agent ready");
            }
        }
        Line typed;
        char value;

        while (typed.length() < 43 && rl_agent_console_read(&agent_, &value)) {
            typed.append(value);
        }
        if (!typed.empty()) {
            note(typed.c_str());
            (void)rl_agent_log(&agent_, 1, typed.c_str());
        }
    }

    void note(const char *text)
    {
        for (int i = 0; i + 1 < LOG_LINES; ++i) {
            lines_[i] = lines_[i + 1];
        }
        lines_[LOG_LINES - 1].assign(text);
        ++changes_;
    }

    /* What the agent calls; also the tests. Names are 8.3, in the program's folder only. */
    unsigned char file_begin(const char *name, unsigned long length)
    {
        const char *dot = strchr(name, '.');
        size_t base = dot != 0 ? static_cast<size_t>(dot - name) : strlen(name);

        if (base == 0 || base > 8 ||
            (dot != 0 && (strlen(dot + 1) > 3 || strchr(dot + 1, '.') != 0)) ||
            strchr(name, '\\') != 0 || strchr(name, '/') != 0 || strchr(name, ':') != 0) {
            return RL_INVALID;
        }
        file_name_.assign(name);
        if (!system_.file_create()) {
            return RL_FAILED;
        }
        receiving_ = true;
        received_ = 0;
        pp::Text<43> text("Receiving ");

        text.append(name);
        text.append(", ");
        text.append_number(static_cast<long>(length));
        text.append(" bytes");
        note(text.c_str());
        return RL_OK;
    }

    unsigned char file_write(const unsigned char *data, unsigned int length)
    {
        if (!receiving_ || !system_.file_write(data, length)) {
            return RL_NO_SPACE;
        }
        received_ += length;
        return RL_OK;
    }

    unsigned char file_commit()
    {
        bool kept = receiving_ && system_.file_keep(file_name_.c_str());
        Line text;

        receiving_ = false;
        if (kept) {
            text.assign("Saved ");
            text.append(file_name_.c_str());
            text.append(" (");
            text.append_number(static_cast<long>(received_));
            text.append(" bytes)");
        } else {
            text.assign("Could not save ");
            text.append(file_name_.c_str());
        }
        note(text.c_str());
        return kept ? RL_OK : RL_FAILED;
    }

    void abandon()
    {
        if (receiving_) {
            system_.file_discard();
            receiving_ = false;
        }
    }

  private:
    bool may_change()
    {
        if (running_) {
            note("Stop first to change the port or speed");
            return false;
        }
        return true;
    }

    void start()
    {
        static const unsigned long FLAGS[] = {1, 2, 4, 8, 0};
        static const rl_platform PLATFORM = {
            0,          on_write, on_read, on_memory_write,
            0,          0,        0,       0,
            0, /* no exec, resume, breakpoints or registers */
            on_begin,   on_data,  on_commit, on_abort,
            0,          0}; /* no run, no stop */
        Line text;

        /* The table is the same for every session; the user pointer is set in a copy. */
        platform_ = PLATFORM;
        platform_.user = this;
        rl_agent_init(&agent_, &platform_, "MS-DOS Panels", 0x8088);
        agent_.extra_capabilities = RL_CAP_CONSOLE;
        agent_.baud_flags = FLAGS[speed_];
        version_ = 0;
        if (!system_.open_port(port_, speed())) {
            text.assign("This computer has no COM");
            text.append_number(port_);
            note(text.c_str());
            return;
        }
        running_ = true;
        text.assign("COM");
        text.append_number(port_);
        text.append(" at ");
        text.append_number(static_cast<long>(speed()));
        text.append(", 8N1");
        note(text.c_str());
    }

    static LinkSession &self(void *user)
    {
        return *static_cast<LinkSession *>(user);
    }
    static void on_write(void *user, const unsigned char *data, unsigned int length)
    {
        self(user).system_.send(data, length);
    }
    static unsigned char on_read(void *user, unsigned long address, unsigned char *out,
                                 unsigned int length)
    {
        return self(user).system_.memory_read(address, out, length) ? RL_OK : RL_INVALID;
    }
    static unsigned char on_memory_write(void *user, unsigned long address,
                                         const unsigned char *data, unsigned int length)
    {
        return self(user).system_.memory_write(address, data, length) ? RL_OK : RL_INVALID;
    }
    static unsigned char on_begin(void *user, const char *name, unsigned long length)
    {
        return self(user).file_begin(name, length);
    }
    static unsigned char on_data(void *user, const unsigned char *data, unsigned int length)
    {
        return self(user).file_write(data, length);
    }
    static unsigned char on_commit(void *user)
    {
        return self(user).file_commit();
    }
    static void on_abort(void *user)
    {
        self(user).abandon();
    }

    LinkSystem &system_;
    rl_platform platform_;
    rl_agent agent_; /* holds two frames: about 2 KB */
    Line lines_[LOG_LINES];
    pp::Text<12> file_name_;
    int speed_;
    int port_;
    unsigned char version_;
    unsigned long received_;
    bool running_;
    bool receiving_;
    unsigned long changes_;
};

} // namespace link

#endif
