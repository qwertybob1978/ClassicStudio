# Solutions for chapter 1

[Back to the chapter](../01-first-program.md)

## 1. Pounds

```cpp
int pounds(int pence)
{
    return pence / PENCE_PER_POUND;
}
```

Division of two whole numbers drops the rest, so 205 gives 2.

## 2. An unused variable

The message is "unused variable 'spare'". With `-Werror` it stops the build. An unused variable is often a sign that you
forgot to do something with it.

## 3. The DOS compiler

`-wx` switches on the highest warning level, `-we` treats them as errors and `-zq` keeps the compiler quiet when all is well. If `wpp`
is not found, run `owsetenv.bat` from your Watcom folder first.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
