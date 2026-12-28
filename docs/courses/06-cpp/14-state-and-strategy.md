# 14. State and strategy

## Goal

At the end you can write down what a program does in each state, and swap one way of working for another while the
program runs.

## Words you need

- **State**: a situation in which the same input means something else.
- **Transition**: a change from one state to another.
- **State machine**: the states, the events and the transitions together.
- **Strategy**: a way of doing a job, kept as an object so it can be changed.

## States

A turnstile at a station is locked or open. A push does nothing when it is locked, and lets you through when it is open.
The same input, two results: that is a state. The diagram shows it completely:

```mermaid
stateDiagram-v2
    [*] --> Locked
    Locked --> Open: coin
    Open --> Locked: push
    Locked --> Locked: push
    Open --> Open: coin
```

The black dot is the start. Each arrow is one transition, with the event that causes it. In code, two states need only an
`enum` and two `if`s:

<!-- quote: docs/courses/06-cpp/solutions/ch14.cpp -->
```cpp
        if (state_ == LOCKED && event == COIN) {
            state_ = OPEN;
        } else if (state_ == OPEN && event == PUSH) {
            state_ = LOCKED;
            ++passed_;
        }
```

Why one `enum` and not two `bool`s such as `locked` and `open`? Two `bool`s allow four mixes, and two of them make no
sense. One `enum` can only be one thing at a time.

## Strategy

A ticket price is worked out in different ways for different people. Instead of an `if` for each way, give `ticket()` an
object that knows one way:

```mermaid
classDiagram
    class Pricing {
        +price(base) int
    }
    Pricing <|-- FullPrice
    Pricing <|-- HalfPrice
```

A new way of pricing is a new class; `ticket()` does not change.

## Use patterns when you need them

Two states do not need a class each. Six states with their own behaviour do. Do not start with a pattern: let it appear
when the `if`s start to repeat. This is **refactoring towards a pattern**.

In a `switch` over an `enum`, name every value. Then the compiler warns you when you add one and forget it.

## Testing every transition

Make a table of states and events, and test every square of it, also the ones where nothing happens.

## Follow along

Run `python build.py 14`. You see `7 checks, 0 failed`. Match each check in the test with an arrow of the diagram.

## Exercises

1. **Broken.** Add a state `BROKEN` and an event `REPAIR`. Draw the diagram first, then write the test, then the code.
2. **Children.** Add `class ChildPrice : public Pricing`, which charges nothing below 100.

[Solutions](solutions/14-state-and-strategy.md)

## Common mistakes

- The state spread over several variables.
- A missing transition: nobody thought about what a coin does when the gate is open.

**In depth:** [background and reference for advanced readers](in-depth/14-state-and-strategy.md).

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../LICENSE.md).*
