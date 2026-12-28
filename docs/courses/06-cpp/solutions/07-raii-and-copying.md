# Solutions for chapter 7

[Back to the chapter](../07-raii-and-copying.md)

## 1. A counting lock

```cpp
int held = 0;

class Lock
{
  public:
    Lock()
    {
        ++held;
    }
    ~Lock()
    {
        --held;
    }

  private:
    Lock(const Lock &);
    Lock &operator=(const Lock &);
};

void work(bool stop_early)
{
    Lock lock;
    if (stop_early) return;
}
```

The counter is 0 after `work(true)` and after `work(false)`.

## 2. No copies

The test `a_copy_is_independent` no longer compiles, because it copies and assigns buffers. That is what you asked for:
the compiler now finds every place that copies.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
