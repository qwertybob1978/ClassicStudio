# 14. State and strategy

## Goal

At the end you can write down what a program does in each state, and swap a way of working at run time.

## Explanation

A **state** is a situation in which the same input means something else: a locked turnstile and an open one.
**State machine**: states, events and the transitions between them.

A **strategy** is a way of doing a job, as an object: `ticket()` takes any `Pricing`.

**Design lesson: patterns when needed.** A pattern is a known answer to a known problem. Two states need an `enum` and
two `if`s. Six states with their own behaviour deserve a class each. Do not start with the pattern.

**Coding standard rule.** A `switch` over an enum names every value, so the compiler warns about a new one.

**Practice: refactoring to patterns.** Let the pattern appear when the `if`s repeat.

**Testing: state transition tests.** Draw the table of states and events and test every cell, also the ones where
nothing happens.

```mermaid
stateDiagram-v2
    [*] --> Locked
    Locked --> Open: coin
    Open --> Locked: push
    Locked --> Locked: push
    Open --> Open: coin
```

## Follow along

Run `python build.py 14`. Each line of the test is one arrow of the diagram.

## Exercises

1. Add a state `BROKEN` and an event `REPAIR`. Draw first, then test, then code.
2. Add `class ChildPrice : public Pricing` that charges nothing under 100.

## Solutions

[`solutions/ch14.cpp`](solutions/ch14.cpp).

## What can go wrong

- State spread over several `bool`s allows impossible mixes. One `enum` cannot be two things.
