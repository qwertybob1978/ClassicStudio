# 5. Scrum: accountabilities, events, artefacts and the definition of done: in depth

[Back to the chapter](../05-scrum.md) | [Course index](../README.md)

Welcome. Scrum has few rules, and each has a reason. When you know the reason, you can keep the rule in spirit and see
quickly when a team is only going through the motions.

## History and editions

Hirotaka Takeuchi and Ikujiro Nonaka's article "The New New Product Development Game" (*Harvard Business Review*, 1986)
compared fast product teams with a rugby scrum that moves the ball forward together. In the early 1990s Jeff Sutherland
and colleagues used the name for a way of developing software; Sutherland and Ken Schwaber presented Scrum at the OOPSLA
conference in 1995. The **Scrum Guide** first appeared in 2010 and has been revised since; the edition of November 2020
is the one this page follows. In 2025 Sutherland and others published a separate, optional *Expansion Pack*; it is not a
new edition of the Guide. Check [scrumguides.org](https://scrumguides.org) for the current text.

Changes worth knowing when you read older material: "roles" became **accountabilities**; the "Development Team" became
**Developers** within one Scrum Team; "self-organising" became **self-managing**; each artefact gained a
**commitment** (Product Goal, Sprint Goal, Definition of Done).

## The empirical idea

The Guide bases Scrum on **empiricism**, learning from what happens, and on lean thinking. It names three pillars:
transparency, inspection and adaptation. Every element can be read as one of those.

```mermaid
flowchart LR
  pb[Product Backlog] --> planning[Sprint Planning]
  planning --> sb[Sprint Backlog]
  sb --> work[Work with Daily Scrum]
  work --> inc[Increment]
  inc --> review[Sprint Review]
  review --> pb
  review --> retro[Retrospective]
  retro --> planning
```

The diagram shows the flow of one Sprint and how the Review feeds the backlog and the Retrospective feeds the next
planning.

## Events and their time limits

Why limit the time at all? A limit protects the working days and forces the meeting to have a purpose.

The Guide limits the events; for a one-month Sprint the maxima are about: Sprint Planning 8 hours, Sprint Review 4 hours,
Retrospective 3 hours, Daily Scrum 15 minutes. Shorter Sprints use shorter events. A time limit is a ceiling, not a
target.

Each event inspects something: the Daily Scrum inspects progress towards the Sprint Goal (not each person's diligence);
the Review inspects the result with stakeholders (it is a working session, not a sign-off gate); the Retrospective
inspects the way of working.

## The Definition of Done in detail

The Definition of Done is what makes "finished" mean one thing. An item that does not meet it is not part of the
Increment. It differs from **acceptance criteria**, which belong to one item.

| | Acceptance criteria | Definition of Done |
|---|---|---|
| Applies to | one backlog item | every item |
| Says | what this item must do | what quality all work must have |
| Example | `=MEDIAN(A1:A3)` shows 3 | tests pass, no warnings, manual updated |

Grow it over time. A team that cannot yet test on every target writes what it can do today, records the gap as a risk,
and closes it later. A wishful definition that is silently ignored is worse than a modest one that is kept.

Some teams add a **Definition of Ready** for items entering a Sprint. It is not part of the Guide, and can become a gate
that stops conversations.

## Planning with data

Numbers can help you plan, as long as you remember what they can and cannot tell you.

Many teams estimate in **story points**, a relative measure, and track **velocity**, points finished per Sprint. Neither
is in the Scrum Guide. Velocity of 18, 22 and 17 suggests planning about 17 to 22, not 25. Two warnings: points are not
hours, and a velocity used as a target will rise by inflation rather than by speed (an instance of what is often called
Goodhart's law).

A **burndown chart** plots remaining work against time; a **burnup chart** plots finished work and total scope, so added
scope is visible. Prefer the burnup when scope moves.

## Pitfalls

If your Sprints feel like hard work for little result, look here first.

- The Scrum Master as secretary or as manager.
- A Product Owner who is a committee: order is then decided by whoever shouts.
- Sprint length changed to fit the work, which destroys the steady rhythm.
- Testing done "in the next Sprint", which leaves no usable Increment.
- A Sprint Goal that is a list: "items 4, 7 and 9" gives no help when a choice must be made.

## Scrum for one person

Strictly, Scrum describes a team, and one person holding all accountabilities is not Scrum as the Guide defines it. The
habits still help: an ordered list, a goal for a week, a written definition of done, and a fixed moment to look back.

## Further reading

- Ken Schwaber and Jeff Sutherland, *The Scrum Guide*.
- Mike Cohn, *Agile Estimating and Planning*.
- Kenneth Rubin, *Essential Scrum*.

## Your next step

Write a definition of done with three lines that you can really keep. Use it on your next change, and only then add a
fourth. A small promise that is kept builds trust, also in yourself.

[Previous in depth](04-agile.md) | [Back to the chapter](../05-scrum.md) | [Course index](../README.md) | [Next in depth](06-kanban.md)

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
