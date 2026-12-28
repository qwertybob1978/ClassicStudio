# 17. Model and view

## Goal

At the end you keep the rules apart from the window and test them without one.

## Explanation

The **model** holds values and rules: `temperature::Temperature`, `calculator::Calculator`
(`platforms/panelspp/examples`). The **view** (the window) shows the model and turns clicks into calls on it. The model
includes no window header.

A slider move goes: widget, window slot, `model.set_celsius()`, window shows the model again. One direction, one truth:
the label never holds the value, it shows it.

**Design lesson: model and view.** Ask: could a text program use this class unchanged? Then it is a model.

**Coding standard rule.** Keep the model apart from the window.

**Practice: test first for the model.** It is the cheap, fast part to test.

**Testing: known values.** Choose values you can check by hand: 100 degrees Celsius is 212.0 Fahrenheit, stored as
tenths (2120) because we avoid floating point on an 8088.

## Follow along

Run `python build.py 17`. It compiles the two real models of the repository into your test.

## Exercises

1. Write a model `Tally` for chapter 16 and make the window use it. *Check:* model tests need no `FakeBackend`.
2. Add percentage to your own copy of `Calculator`. Test first.

## Solutions

[`solutions/ch17.cpp`](solutions/ch17.cpp).

## What can go wrong

- A model that returns formatted screen text. Formatting belongs to the view.
