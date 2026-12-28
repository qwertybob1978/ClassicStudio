# 31. Retrospective and final project: in depth

[Back to the chapter](../31-final.md) | [Course index](../README.md)

The final project joins the whole course. This page offers ways to run the retrospective, to judge your own result and to
keep learning.

## The whole path once more

```mermaid
flowchart LR
  wish[Wish] --> req[Requirements]
  req --> design[Design]
  design --> code[Code and unit tests]
  code --> system[System tests]
  system --> accept[Acceptance]
  accept --> release[Release]
  release --> learn[Retrospective]
  learn --> wish
```

The diagram shows the path of one change and the loop back from the retrospective to the next wish.

## Retrospectives that change something

Esther Derby and Diana Larsen (*Agile Retrospectives*, 2006) give five steps: set the stage, gather data, generate
insights, decide what to do, close. The middle steps matter most: start from **facts** (dates, estimates against actuals,
faults found where) before opinions.

Formats: *start, stop, continue*; *what went well, what did not*; a **timeline** of the work with high and low points.
Norman Kerth's *Project Retrospectives* (2001) offers a "prime directive" for blame-free discussion: assume that everyone
did the best they could with what they knew.

Choose **one** action with an owner, a date and a way to see whether it helped. Ten actions are none.

For one person: keep a short log while working (surprises, interruptions, wrong assumptions). Memory rewrites the story
afterwards.

## Judging your project

| Question | Weak | Strong |
|---|---|---|
| Requirements | wishes | testable, with examples and limits |
| Design | a description of the code | choices with reasons |
| Commits | one lump | small, each builds |
| Tests | only the good path | boundaries, errors, the smallest target |
| Traceability | written at the end | kept while working |
| Report | "all works" | what was and was not tested |
| Acceptance | by the author | by another person with own data |

Use it on yourself, then ask someone else to use it on your work.

## Numbers worth collecting

Estimate and actual per step; faults by the activity that introduced and found them (chapter 1); time to run the tests.
Three projects give you a base rate for the next estimate (chapter 12). They are for your own learning, not a score.

## Suggested projects, with their main difficulty

| Project | What it teaches |
|---|---|
| `MODE` in the spreadsheet | requirements: what if several values tie? |
| Move limit in a puzzle game | states, boundaries, saved games |
| Undo in an editor | design: what must be stored? |
| New display profile for a game | test matrix, emulator limits |
| A check in the level editor | agreement between editor and engine |

## Beyond the course

Read the fault history of a project you use. Review someone else's change. Practise exploratory testing on a program
you know well. Read one of the standards named in these pages with a small product in mind, and note which parts would
help and which would only cost. Skill grows from doing the loop many times.

## Further reading

- Esther Derby and Diana Larsen, *Agile Retrospectives*.
- Norman Kerth, *Project Retrospectives*.
- Gerald Weinberg, *Quality Software Management*.
- Andrew Hunt and David Thomas, *The Pragmatic Programmer*.

[Previous in depth](30-release.md) | [Back to the chapter](../31-final.md) | [Course index](../README.md)

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
