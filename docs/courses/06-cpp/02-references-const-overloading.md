# 2. References, `const` and overloading

## Goal

At the end you can let a function change a caller's object without pointers, promise that a function only reads, and
give two functions the same name.

## Words you need

- **Reference**: a second name for a variable that exists already. It is written with `&`.
- **`const`**: a promise that something will not be changed. The compiler checks the promise.
- **Overloading**: two or more functions with the same name and different parameters.
- **Caller**: the code that calls a function.

## References

In C, a function that must change your variable needs a pointer. You write `&score` when you call it, and `score->points`
inside it. C++ gives you a simpler way:

<!-- program: ch02/score.cpp -->
```cpp
#include <stdio.h>

namespace
{

struct Score {
    int points;
    int lives;
};

void add_points(Score &score, int points)
{
    score.points += points;
}

bool game_over(const Score &score)
{
    return score.lives <= 0;
}

} // namespace

int main()
{
    Score score = {0, 1};

    add_points(score, 50);
    printf("%d %d\n", score.points, game_over(score) ? 1 : 0);
    return 0;
}
```

<!-- output: ch02 -->
```text
50 0
```

`Score &score` says: "`score` is another name for the caller's object". There is no copy. Inside the function you write
`score.points`, as if the object were your own. `bool` is a type with two values, `true` and `false`.

**When do you use a reference and when a pointer?** A reference always points at a real object, and it cannot move to
another one later. So use a reference when there **must** be an object. Use a pointer when "no object" is a possible
answer, because a pointer can be 0 and a reference cannot. This choice tells the reader something, which is why it
matters.

## `const`

Look at `game_over`. It takes a `const Score &`: it does not copy the object, and it promises not to change it. If you
write `score.lives = 3;` inside it, the build fails.

Why is this useful? When you read a call such as `game_over(score)`, you know from the declaration alone that your score
is the same afterwards. You do not have to read the body of the function. In a large program this saves a lot of time.

So our rule is: **pass objects as `const` references, and pass plain numbers by value.** A number is as small as a
reference, so there is nothing to gain.

## Overloading

<!-- quote: docs/courses/06-cpp/solutions/ch02.cpp -->
```cpp
int length_of(const char *text)
{
    return static_cast<int>(strlen(text));
}
```

The same file also has `int length_of(int number)`, which counts the digits of a number. The compiler looks at the type
of the argument and chooses the right one. Use overloading only when both functions do the same job. Two functions that
do different things deserve two different names.

`static_cast<int>(...)` is how C++ changes a type. It is easier to find than the C form `(int)`, and it refuses some
dangerous changes.

## Why clear declarations?

A good declaration tells the reader what goes in, what comes out and what changes: `void move(Ship &ship, const Map
&map)`. You can see that the ship moves and the map stays. This is the design lesson of this chapter: make the
**interface** of a function (its name, parameters and result) say what it does.

## Small steps

Change one thing, build, and run. Then change the next thing. When something breaks, you know which change did it. This
habit comes from **Extreme Programming**, a way of working that chapter 24 explains.

The line `CHECK_EQ(score.points, 50);` in the solution file is an **assertion**: a statement that must be true. It is
better than printing the number and looking at it, because it stays in the program and checks again every time.

## Follow along

1. Read [`solutions/ch02.cpp`](solutions/ch02.cpp) and run `python build.py 2`. You see `7 checks, 0 failed`.
2. Remove the `&` in `add_points`, and run again. A check fails: the function changed a copy, not your score.
3. Put the `&` back. Add `score.lives = 3;` to `game_over` and read the compiler's message.

## Exercises

1. **Lose a life.** Write `void lose_life(Score &score)`. The number of lives never goes below zero.
   *Check:* call it twice on a score with one life; the lives are 0.
2. **A letter.** Add `int length_of(char letter)` that gives 1.
   *Check:* `length_of('a')` is 1. Remove your function again: what does the same call give now, and why?
3. **Your own C code.** Find a function that takes a pointer and never gets `NULL`. Rewrite it with a reference.

[Solutions](solutions/02-references-const-overloading.md)

## Common mistakes

- Returning a reference to a local variable. The variable is gone when the function ends. `-Wall` warns you.
- "call of overloaded function is ambiguous": two functions fit equally well. Give them different names.
- Forgetting `const` on a parameter, and then you cannot pass a constant object to the function.

**In depth:** [background and reference for advanced readers](in-depth/02-references-const-overloading.md).

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../LICENSE.md).*
