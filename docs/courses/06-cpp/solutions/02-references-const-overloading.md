# Solutions for chapter 2

[Back to the chapter](../02-references-const-overloading.md)

## 1. Lose a life

```cpp
void lose_life(Score &score)
{
    if (score.lives > 0) --score.lives;
}
```

## 2. A letter

```cpp
int length_of(char)
{
    return 1;
}
```

Without it, `length_of('a')` still compiles: a `char` can become an `int`, so the version for numbers is used. It counts
the digits of the letter's code, 97, and gives 2. Overloading can surprise you; this is one reason to use it with care.

## 3. Your own code

Change `void reset(Board *board)` into `void reset(Board &board)`, write `board.` for `board->`, and remove the `&` where
you call it. If the compiler then complains at a call, that call could pass a null pointer, and you have learnt something.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
