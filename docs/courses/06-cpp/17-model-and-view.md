# 17. Model and view

## Goal

At the end you keep the rules apart from the window, and you test the rules without any window.

## Words you need

- **Model**: the part that holds the values and the rules.
- **View**: the part that shows the values and takes the user's input. In PanelsPP this is your window.
- **Source of truth**: the one place where a value is really kept.

## Why keep them apart?

A temperature converter could keep the temperature in the label on the screen, and read the text back when it needs
the number. It works for a day. Then you want a slider as well, and a second label in Kelvin, and now three places hold
"the temperature". Which one is right?

So keep the value in one place, the model, and let the window only **show** it:

```mermaid
sequenceDiagram
    participant Slider
    participant Window
    participant Model
    Slider->>Window: changed
    Window->>Model: set_celsius(value)
    Window->>Model: fahrenheit_tenths()
    Model-->>Window: number
    Window->>Window: show it in the labels
```

The work always goes the same way: the control reports, the window tells the model, and then the window shows the model
again. The model never calls the window and includes no window header:

```mermaid
classDiagram
    class TemperatureWindow
    class Temperature {
        -int celsius_
        +set_celsius(value)
        +fahrenheit_tenths() int
    }
    TemperatureWindow *-- Temperature : owns
```

A good question to ask about a class: **could a program with only text on the screen use it unchanged?** If it could,
it is a model.

## Numbers without floating point

The models are in `platforms/panelspp/examples`. A test uses values that you can check by hand:

<!-- quote: docs/courses/06-cpp/solutions/ch17.cpp -->
```cpp
    temperature::Temperature value(100);
    CHECK_EQ(value.fahrenheit_tenths(), 2120);
    CHECK_EQ(value.kelvin(), 373);
```

100 degrees Celsius is 212.0 degrees Fahrenheit. The model stores **tenths**, so 2120. Why? A plain 8088 has no
hardware for numbers with a decimal point, and doing it in software is slow and large. Whole numbers in a smaller unit are the
usual way round.

The next lines of the test set 500 and -500 and check that the model keeps the value inside its limits. A model that
can never hold a wrong value saves checks everywhere else.

## Test the model first

Model tests are short, fast, and need no fake screen. So write them first, and put as much of your program's thinking
in the model as you can.

## Follow along

1. Run `python build.py 17`. You see `6 checks, 0 failed`. The two models of the repository are compiled into the test.
2. Open `calculator.hpp` and look at its `#include` lines: there is no window.

## Exercises

1. **Tally.** Write a model `Tally` for the window of chapter 16 and make the window use it. *Check:* the model's tests
   need no `FakeBackend`.
2. **Percent.** Add percentage to your own copy of `Calculator`. Test first.

[`solutions/ch17.cpp`](solutions/ch17.cpp) and [notes](solutions/17-model-and-view.md)

## Common mistakes

- A model that returns text made ready for the screen. How it looks is the view's job.
- A window that keeps its own copy of a value "to be quick". The two will differ one day.

**In depth:** [background and reference for advanced readers](in-depth/17-model-and-view.md).

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../LICENSE.md).*
