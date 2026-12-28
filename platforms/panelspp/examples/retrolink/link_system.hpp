#ifndef CMS_PP_EX_LINK_SYSTEM_HPP
#define CMS_PP_EX_LINK_SYSTEM_HPP

/* What the RetroLink window needs from the machine: a serial port, files and memory. */

namespace link
{

class LinkSystem
{
  public:
    virtual ~LinkSystem()
    {
    }

    /** False when the computer has no such port. */
    virtual bool open_port(int number, unsigned long baud) = 0;
    virtual void close_port() = 0;
    /** The next byte that arrived; false when there is none. */
    virtual bool receive(unsigned char &byte) = 0;
    virtual void send(const unsigned char *data, unsigned int length) = 0;

    /* One file is received at a time: created, written, then kept under its name or thrown away. */
    virtual bool file_create() = 0;
    virtual bool file_write(const unsigned char *data, unsigned int length) = 0;
    virtual bool file_keep(const char *name) = 0;
    virtual void file_discard() = 0;

    virtual bool memory_read(unsigned long address, unsigned char *out, unsigned int length) = 0;
    virtual bool memory_write(unsigned long address, const unsigned char *data,
                              unsigned int length) = 0;
};

} // namespace link

#endif
