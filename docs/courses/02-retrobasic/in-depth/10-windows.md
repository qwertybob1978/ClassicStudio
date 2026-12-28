# 10. Windows and forms: in depth

[Back to the chapter](../10-windows.md)

Welcome. With windows your program stops asking questions in a fixed order and starts reacting to the user. This page
shows how that works inside, which keys work everywhere, and where the limits are.

## Turning the program inside out

The programs of earlier chapters decide what happens next: ask, wait, answer. A window program cannot, since the user
may press any control at any time. It describes its controls, registers what to do for each event, and then hands over
to a loop that waits. You no longer decide the order of things; the user does. This arrangement, *event-driven programming*, was developed with the graphical interfaces of
Xerox PARC and reached a wide public through the Macintosh, GEM, the Amiga and Windows.

```mermaid
sequenceDiagram
    participant U as user
    participant L as WAIT EVENTS
    participant H as your SUB
    U->>L: presses Add
    L->>H: call AddItem
    H->>L: return
    L->>L: redraw and wait
```

The diagram shows the waiting loop receiving an action of the user, calling your subroutine, and waiting again when it
returns.

While a handler runs, nothing else does. A handler with a long loop leaves the window unresponsive; call `DOEVENTS` now
and then, or do a little of the work on each `ON TIMER` tick.

## What WAIT EVENTS compiles to

The statement becomes a loop around one function and a `switch` on the handler's number. For a single button:

```c
rb_top1: ;
    rb_n0 = rb_window_next(1);
    if (rb_n0 >= 0) {
        switch (rb_n0) {
        case 1:
            s_hit();
            break;
        }
        goto rb_top1;
    }
```

`rb_window_next` gives the number of the handler to run, or a negative number when the window is finished.

## Events

Each event answers the question "what did just happen?".

| Statement | When |
|---|---|
| `ON CLICK` | a button, check box, radio button or menu item is used |
| `ON CHANGE` | the *user* changes a text box, slider, list, check box or radio button |
| `ON SELECT` | Enter or a second click on a list row, or Enter in a text box |
| `ON KEY` | a key that no control used; read `KEYCODE` |
| `ON TIMER(s)` | every `s` seconds, while events are being handled |
| `ON CLOSE` | the user closes the window, with its close box or with Esc |

Setting a property from your program raises no `ON CHANGE`, which prevents a handler from setting itself off. A
second `ON` for the same event and control replaces the first. Events wait in a queue of eight; a timer that was missed
is not made up later.

A handler is a `SUB` without parameters, so data reaches it through controls and `SHARED` variables. `SENDER` tells
which control raised the event, which allows one handler for a row of buttons.

## One description, several desktops

Positions and sizes are in character cells, not pixels. That coarse unit is what lets one layout serve a text screen,
GEM, the RISC OS Wimp and the Amiga Workbench. Where there is a desktop, the window is a real window of it, and
`MSGBOX` and `INPUTBOX$` are its own dialogues; elsewhere the runtime draws with characters.

In a window drawn with characters you can do everything from the keyboard:

| To | Press |
|---|---|
| move to the next control | Tab (also Down, except in a list or on a menu) |
| press or tick | Enter or Space |
| choose a row in a list | Up and Down |
| open a menu | Down on its title |
| move a slider | Left and Right |
| close | Esc |

## Limits

| | 8-bit machines | DOS and other larger ones |
|---|---|---|
| windows | 4 | 4 |
| controls, menus and items included | 24 | 96 |
| rows in all list boxes together | 16 | 128 |
| characters in a control's text | 28 | 80 |

Why the limits? Memory for every control is reserved in advance, which keeps the program small and predictable. They
are enforced quietly at run time, so test with long lists: an `items.ADD` beyond the last row does nothing, and too long a text is cut. In
a list, a row holds at most 48 characters on the larger machines.

<!-- basic: d10a -->
```basic
WINDOW main, "Limits", 0, 0, 30, 10
  LISTBOX items, 1, 1, 20, 5
  TEXTBOX entry, 1, 7, 20
END WINDOW

DIM i
FOR i = 1 TO 200
  items.ADD "x" + STR$(i)
NEXT
PRINT items.COUNT
items.CLEAR
items.ADD STRING$(70, "a")
PRINT LEN(items.ITEM$(1))
entry.TEXT = STRING$(80, "b") + "cccc"
PRINT LEN(entry.TEXT)
```

<!-- output: d10a -->
```text
 128
 48
 80
```

The program never shows its window: properties work before `SHOW`.

## The cost

A window library is real code. Built for DOS with the switches given on the page for chapter 1, the shopping list is 31,700 bytes against
14,330 for the small loop of chapter 11. On the VIC-20 and the BBC Micro it does not fit at all.

## Design advice

- Choose words for buttons that say what they do: *Remove*, not *OK*.
- Ask before destroying data, and make No the safe answer.
- Every action should be reachable from the keyboard, and the order of declaration should follow the order of use,
  because Tab moves through the controls in that order.

## Further reading

- Apple's *Macintosh Human Interface Guidelines*.
- Jeff Johnson, *Designing with the Mind in Mind*.

## Your next step

Add one more button to the shopping list, for example *Remove last*, or a total that counts something else. Then try to use
your window with the keyboard only. [Chapter 11](../11-generated-c.md) shows you what all this becomes in C.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
