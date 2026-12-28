# 33. Continuous integration and release

## Goal

At the end one command builds and tests your application from a clean start, and you can make a release.

## Words you need

- **Continuous integration**: every change is built and tested soon, by a script.
- **Clean build**: a build with nothing left over from before.
- **Exit code**: the number a program gives back; 0 means success.
- **Pipeline**, **job**, **runner**: GitLab's words for the list of work, one piece of it, and the computer that does it.

## A script, not memory

If a build needs you to remember six steps, one day you forget one. Write them into a script. This course's
[`solutions/build.py`](solutions/build.py) is a small example: it builds every solution with the strict options, runs
it, and ends with a failure code when anything failed:

<!-- quote: docs/courses/06-cpp/solutions/build.py -->
```python
    print("failed: " + ", ".join(failed) if failed else "all passed")
    return 1 if failed else 0
```

It also goes on after a failure, so one run shows **all** the problems.

## A real pipeline

This repository has a GitLab pipeline: the file [`.gitlab-ci.yml`](../../../.gitlab-ci.yml), the scripts in
`scripts/ci` and the explanation in [docs/ci.md](../../ci.md). Please note: **it has not yet run on a GitLab server.**
Read it as a worked design, not as a proven one.

```mermaid
flowchart LR
    A[preflight] --> B[test]
    B --> C[package]
    C --> D[report]
```

- **preflight** checks that the computer has what it needs, before hours of work start.
- **test** builds the program and runs the tests.
- **package** builds and tries the installers.
- **report** joins the results into one page.

Why is it built like this?

- The machine is set up **once**, with its compilers and emulators; jobs install nothing. This saves hours each run.
- A failing job does not stop the others (`when: always`). You want the whole list of faults in the morning.
- Jobs never run at the same time, because there is only one screen and one machine.
- Results are kept as **artifacts**, files you can open afterwards.
- A skipped test is reported as skipped. **Skipped means not covered, not passed.**

## Checkers in the script

Run the quick checks before the long ones. Both tools can end with a failure code:

```bat
cppcheck --enable=warning --error-exitcode=1 src
clang-tidy src/main.cpp "--warnings-as-errors=*" "--checks=-*,bugprone-*" -- -Isrc -std=c++98
```

See [chapter 28](28-static-testing.md). Start with a few checks that your code passes, and add more later.

## A release

A **release** is a build that you keep, with a number, a list of what changed, the files, and how to run them
([course 5, chapter 30](../05-requirements-testing/30-release.md)). Never commit what a build makes; commit what it is
made from. And when the build is red, repair it before you do anything else.

## Follow along

Change one solution so that a check fails. Run `python build.py`, read the last line, and look at the exit code with
`echo $?` (in PowerShell: `$LASTEXITCODE`). Undo your change.

## Exercises

1. **One command.** Write `build.py` (or `.ps1`) for your application: clean, build, test, build for DOS. *Check:* any
   failure gives a code other than 0.
2. **Release.** Make a release folder with a version file.

[Notes on the solutions](solutions/33-continuous-integration.md)

## Common mistakes

- A script that says "success" although a step failed. Check every exit code.
- A build that only works in the folder where it was written.

**In depth:** [background and reference for advanced readers](in-depth/33-continuous-integration.md).

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../LICENSE.md).*
