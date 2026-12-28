# 31. Doxygen: a reference made from the code

## Goal

At the end you can produce a web page that describes your classes, from comments in the headers.

## Explanation

Doxygen reads `/** ... */` comments before classes and functions. PanelsPP's headers are written so.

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

Install Doxygen with `scripts\windows\install-tools.ps1 -Components doxygen` (or from doxygen.nl). The folder is shown
under Tools > Options > Tool directories. In your project folder:

```
doxygen -g                 writes Doxyfile; set INPUT = src and EXTRACT_ALL = YES
doxygen                    writes html/index.html
```

**Design lesson:** if the one-line description needs "and", the class does two jobs.

**Coding standard rule.** A comment says what the reader cannot see in the declaration: limits, ownership, what
failure looks like. It does not repeat the name.

**Practice: documentation with the change,** in the same commit.

**Testing: the warnings.** Set `WARN_AS_ERROR = YES` so a wrong parameter name stops the build of the pages.

## Follow along

Run Doxygen on `platforms/panelspp/include` and open the page of `pp::Window`.

## Exercises

1. Document your application's classes. *Check:* no Doxygen warnings.
2. Add a main page with `@mainpage` that says how to build.

## What can go wrong

- Comments that no longer match: worse than none. Review them with the code.
