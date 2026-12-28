# 28. Static testing: in depth

[Back to the chapter](../28-static-testing.md) | Reference material for advanced readers.

## Kinds of review

| Kind | Character |
|---|---|
| informal review | a colleague reads a change |
| walkthrough | the author leads others through the work |
| technical review | prepared reviewers judge against criteria |
| inspection | defined roles, entry and exit criteria, metrics (Fagan, IBM, 1976) |

## Compiler options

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

## Sizes of review

Reviews of a few hundred lines at most, read at a moderate pace, find far more per line than long sessions. Exact figures
quoted in the literature come from particular studies; treat them as indications.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
