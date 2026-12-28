# 28. Static testing: reviews, warnings, analysis

## Goal

At the end you can find faults without running the program.

## Explanation

Reading is testing. A **review** finds wrong ideas; the compiler finds wrong forms; an **analyser** follows paths.

- `g++ -Wall -Wextra -Werror -pedantic`, and add `-Wshadow -Wold-style-cast` for your own code.
- `wpp -wx -we` sees other things, for example a number cut to 16 bits.
- `g++ -fanalyzer` or `cppcheck`, when you have them.

A review list: who owns each `new`; every index checked; every result used; `const` where nothing changes; names say
what they are. See [course 5, chapter 19](../05-requirements-testing/19-static-testing.md).

**Design lesson:** if a reviewer asks "what does this do?", the code needs a better name, not a longer answer.

**Coding standard rule.** A warning is never silenced without a comment that says why.

**Practice: review in small pieces,** at most about 200 lines.

**Testing: checklists.**

## Follow along

Review `platforms/panelspp/examples/tasks/task_list.hpp` against the list. Write two remarks.

## Exercises

1. Build your application with `-Wshadow -Wold-style-cast`. Fix what appears.
2. Ask somebody to review one file, or review it yourself the next day with the list.

## What can go wrong

- A review of style only: the formatter does that.
