# 31. Doxygen: a reference made from the code

## Goal

At the end you can make a set of web pages that describe your classes, from comments in your header files.

## Words you need

- **Doxygen**: a free tool that reads source files and writes documentation.
- **Documentation comment**: a comment that starts with `/**`, which Doxygen reads.

## Why in the code?

Documentation kept in a separate document gets old: somebody changes a function and forgets the document. A comment
directly above the function is in front of you when you change it. PanelsPP's headers are written in this way:

```cpp
/**
 * Counts milliseconds while running.
 */
class Stopwatch
{
  public:
    /** Notes the time. Returns false when not running. */
    bool lap(unsigned long now);
};
```

## What to write

Write what the reader **cannot** see in the declaration: limits, who owns what, and what happens on failure. Do not
repeat the name: "`set_name` sets the name" helps nobody. If you need the word "and" to say what a class is for, the
class may do two jobs.

```mermaid
flowchart LR
    A[headers with comments] --> B[doxygen]
    C[Doxyfile with settings] --> B
    B --> D[html pages]
```

## Installing and running

Install Doxygen with `scripts\windows\install-tools.ps1 -Components doxygen`, or from doxygen.nl. The IDE shows its
folder under **Tools > Options > Tool directories**. Then, in your project folder:

```
doxygen -g                 writes Doxyfile; set INPUT = src and EXTRACT_ALL = YES
doxygen                    writes html/index.html
```

Set `WARN_AS_ERROR = YES` in the `Doxyfile`. A comment that names a parameter which no longer exists then stops the run,
and you repair it at once. Change the comment in the same commit as the code.

## Follow along

Run Doxygen on `platforms/panelspp/include` and open the page of `pp::Window`.

## Exercises

1. **Your classes.** Write comments for them. *Check:* Doxygen gives no warnings.
2. **First page.** Add a comment with `@mainpage` that says how to build.

[Notes on the solutions](solutions/31-doxygen.md)

## Common mistakes

- Comments that no longer match the code. They are worse than no comments: review them together.

**In depth:** [background and reference for advanced readers](in-depth/31-doxygen.md).

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../LICENSE.md).*
