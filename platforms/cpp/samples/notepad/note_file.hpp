// Note.txt beside the application: a Pascal string of at most 255 characters on the same HFS volume.
#ifndef CMS_NOTE_FILE_HPP
#define CMS_NOTE_FILE_HPP

class NoteFile
{
  public:
    OSErr save(const unsigned char *text);
    OSErr load(unsigned char *text, Boolean &truncated);

  private:
    OSErr find();

    FSSpec file_;
};

#endif
