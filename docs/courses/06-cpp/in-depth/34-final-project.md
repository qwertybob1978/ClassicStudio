# 34. Final project: in depth

[Back to the chapter](../34-final-project.md)

Welcome, and congratulations on reaching the last project! This page helps you review your own work and look after it
once other people use it.

## A review checklist for C++

Why a checklist? At the end of a project you are tired and too familiar with your code, and a list does not get tired.

| Area | Ask |
|---|---|
| ownership | is there exactly one owner for each object? |
| copying | is it defined or forbidden for every class with a resource? |
| destructors | virtual where objects are deleted through a base? |
| `const` | on every function and reference that only reads? |
| initialization | is every member set by every constructor? |
| failure | is each `new`, `connect` and file operation checked? |
| tests | do the rules run without hardware? |
| documents | do the diagrams still match? |

## Architecture in one picture

```mermaid
flowchart TD
    A[window classes] --> B[models]
    A --> C[PanelsPP]
    B --> D[storage interface]
    E[file storage] -->|implements| D
    F[test storage] -->|implements| D
```

## Technical debt

Ward Cunningham's metaphor: a shortcut is a loan, and working around it is the interest. Keep a short list of known
shortcuts, and repay those that you meet often.

## After release

Record each reported fault with the version, the steps and what was expected. Write a failing test, repair, and release
with a note of what changed. Archive the sources and tool versions of every release.

## Your next step

Go through the list once, fix what you find and then share your program. You have earned the moment.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
