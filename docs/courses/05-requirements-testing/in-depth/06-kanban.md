# 6. Kanban and other methods: in depth

[Back to the chapter](../06-kanban.md) | [Course index](../README.md)

Welcome. Kanban looks like a board with cards, but the clever part is the limit. Here you will see why starting less
helps you finish sooner, with a little arithmetic that you can check yourself.

## Origins

*Kanban* is Japanese for a signboard or card. In the Toyota Production System, associated with Taiichi Ohno, a card
authorised the production of parts only when the next step had used some: work was **pulled**, not pushed. David J.
Anderson applied the idea to software and service work in the mid 2000s and described the method in *Kanban: Successful
Evolutionary Change for Your Technology Business* (2010). Two different published texts are called a "Kanban Guide",
one from Kanban University and one community guide at kanbanguides.org, so say which you follow.

The core practices, in summary: make the work visible; limit work in progress; manage flow; make the policies explicit;
build in feedback loops; improve by experiment.

## Little's law

For a stable system, on average:

`items in the system = arrival rate x time each item spends in it`

John Little proved the general result in 1961. Turned round, it is the practical form:

`average lead time = average work in progress / average throughput`

Worked example: a team finishes 5 fault reports a week and has 15 open in the system. The average report takes
15 / 5 = 3 weeks. Without working faster, cutting work in progress to 5 brings the average to 1 week.

The conditions matter: long-run averages, items that enter also leave, and the same boundaries for counting and timing.
The law says nothing about any single item.

## Why limits help

Each started but unfinished item costs something: switching between tasks, staleness, merge conflicts, feedback that has
not yet arrived. High utilisation also lengthens queues sharply. In the simplest queueing model (one server, random
arrivals and service times) waiting grows with `u / (1 - u)`, where `u` is utilisation: 1 at 50 per cent, 4 at 80 per
cent, 19 at 95 per cent. Real teams are not that model, but the shape explains why a fully loaded team is slow.

```mermaid
stateDiagram-v2
  [*] --> ToDo
  ToDo --> Doing : pull when below limit
  Doing --> Checking : pull when below limit
  Checking --> Done : accepted
  Checking --> Doing : rejected
  Done --> [*]
```

The diagram shows the states of one item; it moves forward only when the next column has room, and may go back after a
check.

## Measuring flow

You measure flow so that you can answer the question people really ask: when will it be ready?

| Measure | Meaning |
|---|---|
| Lead time | from request to delivery |
| Cycle time | from start of work to delivery (definitions vary: state yours) |
| Throughput | items finished per period |
| Work in progress | items started and not finished |
| Cumulative flow diagram | stacked count of items per state over time; a widening band shows a bottleneck |

Report times as a distribution, not only a mean: "85 per cent of fault reports are closed within 9 days" is a usable
**service level expectation**. A few very slow items pull the mean far from the typical case.

**Classes of service** treat urgent work differently: an expedite lane with a limit of one, or items with a fixed date.
Without a limit on the expedite lane everything becomes urgent.

## Choosing limits

No formula gives the right number. A starting point is slightly fewer than the number of people for the *Doing* column,
then adjust: if people often wait, raise it; if work piles up half-finished, lower it. A limit that is never reached
limits nothing.

## Kanban and Scrum

You do not have to take sides. Comparing them shows which problem each one solves.

| | Scrum | Kanban |
|---|---|---|
| Rhythm | Sprints of fixed length | continuous flow, cadences chosen by the team |
| Limit | the Sprint's capacity | explicit limits per column |
| Change to current work | protected by the Sprint Goal | any time there is room |
| Accountabilities | three, defined | none prescribed |

Teams often combine them, and the combination is sometimes called *Scrumban* (a name associated with Corey Ladas).

## Lean

Mary and Tom Poppendieck (*Lean Software Development*, 2003) translated lean manufacturing ideas to software. Among the
forms of waste they list are partially done work, extra features, relearning, handoffs, task switching, delays and
defects (the list differs a little between their books). Removing waste is not the same as removing slack: a system
without spare capacity cannot absorb variation.

## Further reading

- David J. Anderson, *Kanban*.
- Donald Reinertsen, *The Principles of Product Development Flow*.
- Mary and Tom Poppendieck, *Lean Software Development*.

## Your next step

Count how many things you have started and not finished. Then finish one before you start another. You will feel the
difference quickly.

[Previous in depth](05-scrum.md) | [Back to the chapter](../06-kanban.md) | [Course index](../README.md) | [Next in depth](07-stakeholders.md)

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
