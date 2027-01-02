/* /*@PROJECT_NAME@*/ - an Intuition window (amiga-gcc). */
#include <exec/types.h>
#include <intuition/intuition.h>
#include <proto/exec.h>
#include <proto/intuition.h>

struct IntuitionBase *IntuitionBase;

int main(void)
{
    struct Window *window;
    struct NewWindow nw = {0};
    BOOL running = TRUE;

    IntuitionBase = (struct IntuitionBase *)OpenLibrary("intuition.library", 33);
    if (!IntuitionBase) return 20;
    nw.Width = 300; nw.Height = 100;
    nw.DetailPen = 0; nw.BlockPen = 1;
    nw.Title = (UBYTE *)"/*@PROJECT_NAME@*/";
    nw.Flags = WFLG_CLOSEGADGET | WFLG_DRAGBAR | WFLG_DEPTHGADGET | WFLG_ACTIVATE;
    nw.IDCMPFlags = IDCMP_CLOSEWINDOW;
    nw.Type = WBENCHSCREEN;
    window = OpenWindow(&nw);
    if (window) {
        while (running) {
            struct IntuiMessage *message;
            WaitPort(window->UserPort);
            while ((message = (struct IntuiMessage *)GetMsg(window->UserPort)) != NULL) {
                if (message->Class == IDCMP_CLOSEWINDOW) running = FALSE;
                ReplyMsg((struct Message *)message);
            }
        }
        CloseWindow(window);
    }
    CloseLibrary((struct Library *)IntuitionBase);
    return 0;
}
