/* /*@PROJECT_NAME@*/ - a frame loop that moves a box in an Intuition window (amiga-gcc). */
#include <exec/types.h>
#include <intuition/intuition.h>
#include <graphics/rastport.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <proto/dos.h>

struct IntuitionBase *IntuitionBase;
struct GfxBase *GfxBase;

int main(void)
{
    struct Window *window;
    struct NewWindow nw = {0};
    LONG x = 10, dx = 3;
    BOOL running = TRUE;

    IntuitionBase = (struct IntuitionBase *)OpenLibrary("intuition.library", 33);
    GfxBase = (struct GfxBase *)OpenLibrary("graphics.library", 33);
    if (!IntuitionBase || !GfxBase) return 20;
    nw.Width = 300; nw.Height = 120;
    nw.DetailPen = 0; nw.BlockPen = 1;
    nw.Title = (UBYTE *)"/*@PROJECT_NAME@*/";
    nw.Flags = WFLG_CLOSEGADGET | WFLG_DRAGBAR | WFLG_DEPTHGADGET | WFLG_ACTIVATE;
    nw.IDCMPFlags = IDCMP_CLOSEWINDOW;
    nw.Type = WBENCHSCREEN;
    window = OpenWindow(&nw);
    if (window) {
        while (running) {
            struct IntuiMessage *message;
            SetAPen(window->RPort, 0);
            RectFill(window->RPort, x, 40, x + 20, 60);
            x += dx;
            if (x < 10 || x > 260) dx = -dx;
            SetAPen(window->RPort, 2);
            RectFill(window->RPort, x, 40, x + 20, 60);
            Delay(1);
            while ((message = (struct IntuiMessage *)GetMsg(window->UserPort)) != NULL) {
                if (message->Class == IDCMP_CLOSEWINDOW) running = FALSE;
                ReplyMsg((struct Message *)message);
            }
        }
        CloseWindow(window);
    }
    CloseLibrary((struct Library *)GfxBase);
    CloseLibrary((struct Library *)IntuitionBase);
    return 0;
}
