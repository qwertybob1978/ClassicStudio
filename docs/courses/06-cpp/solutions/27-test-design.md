# Solutions for chapter 27

[Back to the chapter](../27-test-design.md)

The tests are in [`ch27.cpp`](ch27.cpp).

## 1. Calculator

Add a test for each operator of the calculator and one for dividing by zero, until no line of `apply` is marked
`#####`.

## 2. Blind spot

Use the months 0 to 13 of 1999 and February of 1996 and 1900. Every line runs, but no test uses a year that divides by
400, so removing that condition goes unnoticed. The year 2000 finds it.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
