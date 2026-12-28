# 28. Static testing: in depth

[Back to the chapter](../28-static-testing.md)

Welcome! Reading code carefully is one of the cheapest ways to find faults. This page shows you the kinds of review, the
compiler options that help and what tools can and cannot do.

## Kinds of review

You can choose how formal to be. A small change needs little; a risky one deserves more.

| Kind | Character |
|---|---|
| informal review | a colleague reads a change |
| walkthrough | the author leads others through the work |
| technical review | prepared reviewers judge against criteria |
| inspection | defined roles, entry and exit criteria, metrics (Fagan, IBM, 1976) |

## Compiler options

Why turn these on? Each one lets the compiler read your code for you, for free, at every build.

| Option | Effect |
|---|---|
| `-Wall -Wextra` | GCC's common warnings (not, despite the name, all) |
| `-pedantic` | diagnose departures from the chosen standard |
| `-Wshadow` | a local name hides an outer one |
| `-Wold-style-cast` | C casts in C++ |
| `-Werror` | warnings stop the build |
| `-wx -we` | the Watcom equivalents of "all" and "as errors" |

The C++ copies in this repository are built on the PC with `-std=c++98 -Wall -Wextra -Werror -pedantic`
(`platforms/cpp/build.py`). Using two compilers finds more than using one.

## Static analysis

An analyser explores paths through the code without running it, and can find null dereferences, leaks on error paths and
uninitialized values. It reports false alarms and misses real faults; the problem is undecidable in general, so every
tool approximates. Deal with each report, and suppress only with a written reason.

## Choosing lint checks

clang-tidy has hundreds of checks in groups. Start with `bugprone-*` and `clang-analyzer-*`. Be careful with
`modernize-*`: it proposes newer language features, which a C++98 compiler for an old machine does not accept. Put your
choice in a `.clang-tidy` file:

```yaml
Checks: '-*,clang-analyzer-*,bugprone-*,-bugprone-easily-swappable-parameters'
```

A lint tool can be wrong. It may report a division by zero although the divisor is `2 * n + 1`. Read each finding, and
if you decide that it is false, say why in a comment next to the suppression.

## Sizes of review

Reviews of a few hundred lines at most, read at a moderate pace, find far more per line than long sessions. Exact figures
quoted in the literature come from particular studies; treat them as indications.

## Your next step

Add one more warning option to your build and tidy up what it reports. Do it on a small project first, where it is
almost fun.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
