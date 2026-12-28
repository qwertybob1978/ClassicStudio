# 13. Events: signals and slots

## Goal

At the end you can let an object tell others that something happened, without knowing who they are.

## Explanation

`Score` keeps a list of `Listener`s and calls them. It does not know about panels or sounds. PanelsPP's `pp::Signal`
does the same with a method of any object:

```cpp
button->clicked.connect(*this, &StopwatchWindow::on_start);
```

**Design lesson: the observer.** The one that changes does not depend on the ones that watch.

**Memory: dangling connections.** The sender holds an address. When a listener ends first, the address points at
nothing. Either disconnect in the listener's destructor, or make the listener live at least as long as the sender, as a
window does with its own widgets.

**Coding standard rule.** `connect` returns false when it cannot add; check it.

**Practice: user stories.** A story is one sentence from the user's side: "As a player I see the score change the
moment I catch a fruit." Each story gets a test.

**Testing: mocks and call order.** A **mock** records what was called. `Recorder` writes its letter into a log; the
check reads the order.

## Follow along

Run `python build.py 13`. Read `signal.hpp` and find how a slot remembers both the object and the method.

## Exercises

1. Make `connect` refuse the same listener twice. *Check:* the log has one letter.
2. A listener that disconnects itself inside `score_changed`: what goes wrong? Write the test.

## Solutions

[`solutions/ch13.cpp`](solutions/ch13.cpp).

## What can go wrong

- Two objects that react to each other for ever. Signal only real changes, as `add(0)` shows.
