# 28. Static testing: reviews, warnings, analysis

## Goal

At the end you can find faults without running the program.

## Words you need

- **Static testing**: checking code by looking at it, by a person or by a tool, without running it.
- **Warning**: the compiler's message that something is allowed but looks wrong.
- **Analyser**: a tool that follows the possible paths through your code and looks for faults.

## Three kinds of reader

A running test only sees the paths it takes. Reading can see them all. A **person** finds wrong ideas. The **compiler**
finds wrong forms. An **analyser** follows paths that are easy to miss.

```mermaid
flowchart LR
    A[write] --> B[compiler warnings]
    B --> C[analyser]
    C --> D[review]
    D --> E[tests]
```

Start with the cheap ones, so that the person's time goes to what only a person can see.

## Ask the compiler for more

- `g++ -Wall -Wextra -Werror -pedantic`. For your own code add `-Wshadow -Wold-style-cast`.
- `wpp -wx -we`, the Watcom compiler, sees other things, for example a number that is cut to 16 bits.
- `g++ -fanalyzer`, `cppcheck` and `clang-tidy`: see below.

`-Werror` turns each warning into an error. That sounds strict, but a list of 40 warnings that "do not matter" hides the
41st, which does. When you do switch a warning off, write a comment that says why.

## Two checkers to try

An analyser follows values; a **lint** tool looks for code that is allowed but likely wrong. This class compiles:

```cpp
class Level {
public:
    Level() : cells_(new char[64]) {}
    ~Level() { delete cells_; }
    char first() const { return cells_[0]; }
private:
    char *cells_;
};
```

```bat
cppcheck --enable=warning,style --std=c++03 level.cpp
clang-tidy level.cpp "--checks=-*,clang-analyzer-*,bugprone-*" -- -std=c++98
```

Cppcheck finds three faults in it:

```text
warning: Class 'Level' does not have a copy constructor which is recommended since it has dynamic memory/resource management. [noCopyConstructor]
warning: Class 'Level' does not have a operator= which is recommended since it has dynamic memory/resource management. [noOperatorEq]
warning: Mismatching allocation and deallocation: Level::cells_ [mismatchAllocDealloc]
```

You met all three: the rule of three in chapter 7, and `delete[]` for `new[]` in chapter 6. clang-tidy reports something
else: `first` returns a value that was never set. Two tools see more than one. In the IDE use **Run > Analyze Code
(Cppcheck)** and **Run > Lint Code (clang-tidy)**; see the
[user manual](../../userManual.md#check-your-code-analysis-and-lint).

## A review list

- Who owns each `new`?
- Is every index checked?
- Is every result used?
- Is `const` there where nothing changes?
- Does each name say what the thing is?

Review small pieces, about 200 lines at most; after that your eyes slide over the code. When a reviewer asks "what does
this do?", repair the code or the name, so the next reader does not have to ask. See
[course 5, chapter 19](../05-requirements-testing/19-static-testing.md).

## Follow along

Read `platforms/panelspp/examples/tasks/task_list.hpp` with the list beside you. Write down two remarks.

## Exercises

1. **More warnings.** Build your application with `-Wshadow -Wold-style-cast` and repair what appears.
2. **Second reader.** Ask somebody to review one file, or do it yourself the next day with the list.

3. **Checkers.** Run both tools on the `Level` class, repair it, and run them again until both are quiet.

[Notes on the solutions](solutions/28-static-testing.md)

## Common mistakes

- Reviewing only the layout. A formatter does that for you; review the ideas.

**In depth:** [background and reference for advanced readers](in-depth/28-static-testing.md).

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../LICENSE.md).*
