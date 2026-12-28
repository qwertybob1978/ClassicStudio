# 16. The window system: in depth

[Back to the chapter](../16-the-window-system.md)

Welcome! You have opened your own windows. Now you can look behind them: where windows came from, what a window system
does for you and how PanelsPP's loop works.

## Where windows came from

Overlapping windows, menus and pointing were developed at Xerox PARC in the 1970s and reached a wide public with the Apple
Macintosh in 1984; Digital Research's GEM (1985) and Microsoft Windows followed.

## What a window system does

Why list the jobs? Because without a window system you would have to do every one of them yourself.

| Job | Meaning |
|---|---|
| event queue | collects input in order |
| hit testing | which window and control lies under the pointer |
| z-order | which window is in front |
| clipping | no drawing outside one's own area |
| invalidation | remembering what must be redrawn |

## Inversion of control

An **application** calls a library; a **framework** calls the application. PanelsPP is a small framework: `run()` calls
`step()`, which waits for one `Event` (key, click, command, resize or close) and dispatches it. You can read the loop in
`platforms/panelspp/src/window.cpp`.

```mermaid
flowchart TD
    A[wait for an event, with a time limit] --> B{type}
    B -->|command| C[activate the widget]
    B -->|key| D[key_pressed]
    B -->|close| E[closing signal]
    B -->|click or resize| G[mouse_pressed or resized]
    G --> F
    C --> F[emit a due tick]
    D --> F
    E --> F
```

## Widgets and backends

Each widget keeps its own state and forwards changes to the backend only when something really changed, which spares
redraws on a slow machine. The `Backend` interface is the **Adapter**: PanelsPP's idea of a window system, fitted to the
desktop's `dwm.h` and LVGL on DOS, or to plain memory in tests.

## Two-phase construction

Constructors cannot report failure without exceptions, so creating the window and its controls is done in `start()`,
which returns `bool`. The drawback is a moment in which the object exists but is not ready; keep that moment short and
unreachable by others.

## Your next step

Open `platforms/panelspp/src/window.cpp` and follow one click from `step()` to your slot. You will find it pleasantly
short.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
