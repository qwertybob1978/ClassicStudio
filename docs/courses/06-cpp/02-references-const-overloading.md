# 2. References, `const` and overloading

## Goal

At the end you can pass objects to functions without copying them or writing `*` and `&`, and you can say in a
declaration that a function only reads.

## Explanation

A **reference** is a second name for something that exists already.

```cpp
void add_points(Score &score, int points)   // changes the caller's score
bool game_over(const Score &score)          // only reads it
```

Compared with a pointer: a reference is always bound to an object, cannot be moved to another one, and you write
`score.points`, not `score->points`. Use a reference when there must be an object; use a pointer when "no object" is a
possible answer.

`const` is a promise the compiler checks. If `game_over` tried to change `score.lives`, the build would fail.

**Overloading** lets two functions share a name when their parameters differ: `length_of("score")` and
`length_of(-120)`. The compiler chooses by the type of the argument. Overload only when the two do the same job.

**Design lesson: clear interfaces.** A declaration should tell the reader what goes in, what comes out and what
changes. `void move(Ship &ship, const Map &map)` says all three without a comment.

**Coding standard rule.** Pass objects as `const` references. Pass plain numbers by value.

**Practice: small steps.** Change one thing, build, test. When it fails you know which change did it.

**Testing: the first assertion.** `CHECK_EQ(score.points, 50)` says what must be true. It is better than printing and
reading: it stays in the program and checks every time.

## Follow along

1. Read [`solutions/ch02.cpp`](solutions/ch02.cpp) and run `python build.py 2`.
2. Remove the `&` in `add_points` and run again. The score stays 0: the function changed a copy. Put it back.
3. Add `score.lives = 3;` to `game_over`. Read the compiler's message.

## Exercises

1. Write `void lose_life(Score &score)` that never goes below zero. *Check:* call it twice on one life and test for 0.
2. Add `length_of(char letter)`. *Check:* `length_of('a')` gives 1. What happens without your new function?
3. Find a function in your own C code that takes a pointer and never accepts null. Rewrite it with a reference.

## What can go wrong

- Returning a reference to a local variable: it is gone when the function returns. `-Wall` warns.
- "call of overloaded function is ambiguous": two versions fit equally well. Give them different names.
