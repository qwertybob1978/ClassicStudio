# 14. State and strategy: in depth

[Back to the chapter](../14-state-and-strategy.md)

Welcome! Once your programs have modes, menus and turns, you will want a good way to keep track of them. This page
compares the choices and shows where the ideas come from.

## Ways to write a state machine

There is no single best form, so pick the one that fits how many states you have and how much each one does.

| Form | Suits |
|---|---|
| `enum` with `switch` | few states, little per-state code |
| table of `[state][event]` entries | many states, regular behaviour; easy to test exhaustively |
| State objects (one class per state) | much behaviour that differs by state |

A table makes missing cases visible:

```cpp
struct Step { State next; void (*action)(); };
static const Step table[STATES][EVENTS] = { /* ... */ };
```

## State objects without allocation

If state classes hold no data, one static instance of each suffices and a change of state is a change of pointer; the
course's rule against global objects with constructors can be kept by making the instances function-local.

## Statecharts

David Harel introduced statecharts in 1987, adding **nesting** (states inside states), **orthogonal regions** and history
to plain state diagrams, which otherwise grow out of hand. UML state diagrams descend from them.

## Strategy

Strategy looks like State in code but differs in intent: the **client** chooses a strategy, whereas a state machine
changes its own state. A function pointer serves as a strategy where no data are needed.

## When a switch is right

A `switch` over an `enum` is direct, fast and, without a `default`, checked by the compiler for missing values. Objects pay
off when the same `switch` appears in several places.

## Your next step

Draw the states of one screen of your program, then check every state against every event. The gaps you find are bugs
you will never have to chase.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
