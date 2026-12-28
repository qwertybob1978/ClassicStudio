# 13. Events: signals and slots

## Goal

At the end you can let an object tell others that something happened, without knowing who they are.

## Words you need

- **Event**: something that happens, such as a click or a new score.
- **Observer**: an object that wants to be told.
- **Signal** and **slot** (PanelsPP's words): the thing that happens, and the function that is called when it does.

## The problem

When the score changes, the panel must be drawn again and a sound must play. If the score class calls the panel and the
sound itself, it depends on both. You cannot test the score without a screen, and each new listener changes the score
class.

## The observer pattern

Turn it round. The score keeps a list of **listeners**, which follow the interface `Listener` (chapter 10). When the score
changes, it tells each of them:

<!-- quote: docs/courses/06-cpp/solutions/ch13.cpp -->
```cpp
    void add(int points)
    {
        if (points == 0) return;
        points_ += points;
        for (int i = 0; i < count_; ++i) listeners_[i]->score_changed(points_);
    }
```

```mermaid
sequenceDiagram
    participant Game
    participant Score
    participant Panel
    participant Sound
    Game->>Score: add(10)
    Score->>Panel: score_changed(10)
    Score->>Sound: score_changed(10)
```

The score depends on no listener. **The one that changes does not depend on the ones that watch.**

PanelsPP's `pp::Signal` does the same, but with a method of any object:

```cpp
button->clicked.connect(*this, &StopwatchWindow::on_start);
```

## The danger: an address of nothing

The score holds the **address** of each listener. If a listener ends first, that address points at nothing, and the next
call may crash the program. This is a **dangling pointer**. Two ways to be safe: disconnect in the listener's destructor,
or let the listener live at least as long as the sender, as a window does with its own widgets.

`connect` returns `false` when it cannot add a listener. Check it.

## User stories

A **user story** is one sentence from the user's side: "As a player, I see the score change the moment I catch a fruit."
It says what matters, without saying how. Give each story a test (chapter 25).

## Testing: a recorder

A **mock** is a stand-in that records what was called. `Recorder` writes its letter into a text, and the test reads the
text, so it checks who was called **and in which order**.

## Follow along

1. Run `python build.py 13`. You see `4 checks, 0 failed`.
2. Read `platforms/panelspp/include/pp/signal.hpp` and find where a slot keeps both the object and the method.

## Exercises

1. **Only once.** Make `connect` refuse a listener that is already there. *Check:* the text has one letter.
2. **Leaving during a call.** A listener disconnects itself inside `score_changed`. What goes wrong? Write the test.

[Solutions](solutions/13-events.md)

## Common mistakes

- Two objects that react to each other for ever. Tell others only about real changes, as `add(0)` shows.
- Forgetting to disconnect a listener that ends early.

**In depth:** [background and reference for advanced readers](in-depth/13-events.md).

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../LICENSE.md).*
