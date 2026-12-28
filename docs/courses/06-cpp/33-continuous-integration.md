# 33. Continuous integration and release

## Goal

At the end one command builds and tests your application from clean, and you can make a release.

## Explanation

**Continuous integration**: every change is built and tested soon, by a script, not by memory. This course's
[`solutions/build.py`](solutions/build.py) is a small one: it builds every file with the strict flags, runs it, and
returns a failure code. A build server only has to run it. The repository's C++ copies do the same with
`platforms/cpp/build.py`.

A **release** is a numbered, kept build: version, what changed, the files, and how to run them
([course 5, chapter 30](../05-requirements-testing/30-release.md)).

**Design lesson:** a build that needs a person's knowledge will be done wrong once.

**Coding standard rule.** Nothing generated is committed.

**Practice: a red build is fixed first.**

**Testing: the whole suite on every change.**

## Follow along

Break one solution and run `python build.py`; read the last line and the exit code (`echo $?`).

## Exercises

1. Write `build.py` (or `.ps1`) for your application: clean, build, test, build for DOS. *Check:* non-zero exit on any
   failure.
2. Make a release folder with a version file.

## What can go wrong

- A script that reports success although a step failed: check every return code.
