# Solutions for chapter 5

[Back to the chapter](../05-const-and-information-hiding.md)

## 1. Louder and quieter

```cpp
void louder()
{
    if (step_ < STEPS) ++step_;
}
void quieter()
{
    if (step_ > 0) --step_;
}
```

## 2. Without `const`

The function `shown` receives a `const Volume &`. It may only call functions that promise not to change the object.
Without `const`, `percent` gives no such promise, so the compiler refuses the call.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
