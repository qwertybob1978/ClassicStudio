/*
 * Built using ClassicStudio, the retro IDE by Maarten Roest (https://github.com/qwertybob1978/ClassicStudio).
 * Licensed under the GNU General Public License v3 (GPLv3). See LICENSE-NOTICE.md.
 *
 * The C++ copy of tutorial/samples/hello-mac: the Toolbox is set up by one class, the dialog is another and disposes
 * of itself.
 */

#include <Dialogs.h>
#include <Fonts.h>
#include <Menus.h>
#include <Quickdraw.h>
#include <TextEdit.h>
#include <Windows.h>

namespace
{

class Toolbox
{
  public:
    void start()
    {
        InitGraf(&qd.thePort);
        InitFonts();
        InitWindows();
        InitMenus();
        TEInit();
        InitDialogs(0);
        InitCursor();
    }
};

class Dialog
{
  public:
    explicit Dialog(short resource) : dialog_(GetNewDialog(resource, 0, reinterpret_cast<WindowPtr>(-1)))
    {
    }
    ~Dialog()
    {
        if (dialog_ != 0) {
            DisposeDialog(dialog_);
        }
    }

    bool is_open() const
    {
        return dialog_ != 0;
    }

    /** Waits until an item is chosen and returns its number. */
    short run()
    {
        short item = 0;

        ModalDialog(0, &item);
        return item;
    }

  private:
    Dialog(const Dialog &);
    Dialog &operator=(const Dialog &);

    DialogPtr dialog_;
};

} // namespace

int main()
{
    Toolbox toolbox;

    toolbox.start();
    Dialog hello(128);

    if (!hello.is_open()) {
        return 1;
    }
    return hello.run() == 1 ? 0 : 1;
}
