# Solutions for chapter 16

[Back to the chapter](../16-the-window-system.md)

The complete tested window is [`ch16.cpp`](ch16.cpp).

## 1. Less

Add `pp::Button *less` with the text "Less", connect it to `on_less`, and write `if (count_ > 0) --count_; show();`.
The test clicks "Less" first and checks that the label still says 0.

## 2. History

Keep `int past_[3]` and `int kept_`. In `on_clear`, move the older values down when the array is full, store `count_`,
and then set it to 0. Three labels show the values.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
