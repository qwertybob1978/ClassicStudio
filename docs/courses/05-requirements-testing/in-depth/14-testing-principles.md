# 14. What testing can and cannot show: in depth

[Back to the chapter](../14-testing-principles.md) | [Course index](../README.md)

Welcome. It can be discouraging to learn that testing never proves a program right. Do not let it be: once you accept
the limit, you can choose your tests with much more purpose. Here is how.

## The limit, in numbers

A function of two 16-bit integers has 2 to the power 32, about 4.3 billion, input pairs. At a million tests a second
that is about 72 minutes: possible on a PC. With two 32-bit integers there are 2 to the power 64 pairs, and the same
rate needs more than 500 000 years. Add state, timing and hardware, and exhaustive testing is out of the question except
for very small parts.

Edsger Dijkstra made the point memorably around 1970: testing can show that bugs are present, not that they are absent.
Myers, in *The Art of Software Testing* (1979), drew the practical consequence: a tester should try to **make the program
fail**, because someone who tries to show that it works chooses kind inputs.

His well-known exercise asks for tests of a program that classifies a triangle from three side lengths. Good answers
include equal sides in every order, a zero side, a negative side, lengths that do not form a triangle (1, 2, 3), very
large values that overflow when added, and non-numbers. Most people find only a fraction on first try.

## The oracle problem

A test needs a way to decide whether the result is right: an **oracle**. Sources include the specification, a trusted
other implementation, a previous version, an inverse operation (save then load), or an expert. When no oracle exists,
**metamorphic testing** (T. Y. Chen and others) checks relations instead of values: the median of a list does not change
when the list is shuffled; adding the same number to every element adds it to the median.

## Property-based and random testing

A property test generates many inputs and checks a relation; QuickCheck (Koen Claessen and John Hughes, 2000) made the
style popular. A small version in C, shown here as a sketch and not built by the course tests:

```c
for (run = 0; run < 1000; ++run) {
    fill_with_random(values, n);
    before = median_of(values, n);
    shuffle(values, n);
    assert(median_of(values, n) == before);
}
```

Fix the seed and print it, or a failure cannot be repeated. Note that `median_of` sorts its argument, so a real test
must think about which copy it shuffles. **Fuzzing** is random testing aimed at crashes, today usually guided by
coverage (AFL, libFuzzer); it is very effective on readers of file formats such as `ss_load`.

## The principles, examined

Principles are useful when you know why they hold and where they can lead you astray, so both are given.

| Principle | The reasoning | Where it can mislead |
|---|---|---|
| Presence, not absence | a passing test covers one case | it does not mean testing gives no confidence |
| Exhaustive is impossible | the numbers above | small finite parts *can* be tested completely |
| Early testing | cost of late faults (chapter 1) | early tests of unstable ideas may be thrown away |
| Clustering | complex and often-changed code holds more faults | quiet modules are not thereby safe |
| Repeated tests wear out | they only check what they check | regression tests stay valuable as alarms |
| Context | a game and a pacemaker differ | it is no excuse for doing nothing |
| Absence of faults is not enough | verification is not validation | |

The fifth principle was long called the **pesticide paradox**, a name due to Boris Beizer (*Software Testing
Techniques*): the faults that survive are those the current method does not catch.

## What testing gives

Information: evidence about quality and risk, so that someone can decide. It does not by itself improve the product.
Confidence grows with the variety of tests and their ability to fail. One way to measure that ability is **mutation
testing**: change the code on purpose (`>` to `>=`) and see whether a test notices. Surviving changes point at weak
tests, or at changes that make no difference.

In the insertion sort of chapter 21, changing `v[j - 1] > item` into `>=` survives every test: equal numbers may be
swapped without changing the result. Such an **equivalent mutant** shows why mutation scores need human reading.

## Further reading

- Glenford Myers, Corey Sandler and Tom Badgett, *The Art of Software Testing*.
- Cem Kaner, James Bach and Bret Pettichord, *Lessons Learned in Software Testing*.
- Boris Beizer, *Software Testing Techniques*.

## Your next step

Take one test of yours and ask: which mistake would make it fail? If you cannot think of one, improve the test. That
question will serve you for a whole career.

[Previous in depth](13-version-control.md) | [Back to the chapter](../14-testing-principles.md) | [Course index](../README.md) | [Next in depth](15-istqb.md)

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
