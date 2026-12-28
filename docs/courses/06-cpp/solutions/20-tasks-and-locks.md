# Solutions for chapter 20

[Back to the chapter](../20-tasks-and-locks.md)

The tests are in [`ch20.cpp`](ch20.cpp).

## 1. Unbalanced

`pp::FakeBackend backend; backend.unlock(); CHECK(backend.unbalanced);`

## 2. Shares

Fill `id`, `number` and `run_time` in the two rows (each task needs its own `id`, such as the address of a variable),
give a `total`, call `refresh` twice and compare the shares. Read
`task_monitor.hpp` first: a share is worked out from the difference between two readings.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
