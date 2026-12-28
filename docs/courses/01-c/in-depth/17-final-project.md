# 17. Final project: in depth

[Back to the chapter](../17-final-project.md)

Welcome, and well done for getting this far! This page is about finishing: keeping the project small enough to
complete, and handing it to other people with care.

## Scoping

The commonest reason for an unfinished project is its size. Write down the smallest version that is still a game, finish
it completely (title, play, end, restart), and only then add. A list headed "not in this version" protects the plan.

## Working in increments

```mermaid
flowchart LR
    A[something that runs] --> B[one player action]
    B --> C[a goal]
    C --> D[winning and losing]
    D --> E[polish]
```

Each stage is a program that builds and can be shown. Commit at each one, so that a bad idea costs an hour and not a week.

## A definition of done

You will be tempted to call it finished a little early, so decide the rule while you are still fresh.

Agree, before starting, what "finished" means: builds without warnings, tests pass, runs on the slowest target you claim,
has a short manual, and somebody else has played it without your help.

## Releasing

A release folder holds the program, the data it needs, a short text with the version and the changes, and instructions.
Keep the source state that produced it (a tag in version control), so that a reported fault can be reproduced.

## Rights

Your own code and art are yours to license; state the terms. Other people's work is not: do not distribute ROM images,
system disks, fonts or graphics for which you have no permission, and record the licence of every library you include.

## Your next step

Write your "not in this version" list today. Then enjoy building what is left: a small finished game is something to be
proud of.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
