# 19. Static testing: reviews, warnings and analysis

## Goal

At the end you can find faults without running the program.

## Words you need

- **Static testing**: examining documents or code without running it.

## Explanation

A review of requirements finds gaps before any code exists. A review of code finds what tests miss, such as unclear names.
The compiler is a cheap static tester: build with all warnings, and treat them as errors. The
[coding standard](../../coding-standard.md) does this with `wcl -wx -we` and `gcc -Wall -Wextra -Werror`. Tools that
analyse code go further, for example `gcc -fanalyzer`.

## Analysis and lint tools

| Tool | What it does | Example of a finding |
|---|---|---|
| compiler warnings | checks each construct | a variable that is never used |
| lint, for example clang-tidy | reports code that is likely wrong | `=` where `==` was meant |
| analyser, for example Cppcheck | follows values along the paths | an index past the end of an array |

These tools are cheap: run them after every change. They do not know what the program **should** do, so they cannot
replace a review or a test. In ClassicStudio they are **Run > Analyze Code** and **Run > Lint Code**
([user manual](../../userManual.md#check-your-code-analysis-and-lint)).

## Follow along

Hold a review of R1 to R8 with another person. Give each of them ten minutes to read first. Record each finding.

## Exercises

1. What does gcc say about `if (x = 3)` with `-Wall`?
2. Which findings can a review make that a test cannot?
3. Cppcheck reports nothing. Which kinds of fault can still be in the program? Name two.

## Common mistakes

- Reviewing the person instead of the text.
- Reading "no warnings" as "no faults".

**In depth:** [background and reference for this chapter](in-depth/19-static-testing.md), for advanced readers.

## Solutions

[Solutions for chapter 19](solutions/19-static-testing.md).

[Previous chapter](18-white-box.md) | [Course index](README.md) | [Next chapter](20-unit-testing.md)

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../LICENSE.md).*
