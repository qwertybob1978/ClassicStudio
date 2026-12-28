# 1. Why projects fail, and the cost of finding faults late: in depth

[Back to the chapter](../01-why-projects-fail.md) | [Course index](../README.md)

Welcome. In the chapter you learned that a late fault costs more. Here you will see why that is so, how much of the
popular story you can trust, and what you can learn from failures that others have described carefully. Take what you
need; nothing here is required for the exercises.

## Error, fault, failure: the vocabulary and why it matters

Why fuss about three words? Because each one asks you for a different action, and a team that mixes them up often
repairs the symptom and keeps the cause.

The chapter's three words form a causal chain. A person makes an **error** (a mistaken idea or action); the error leaves
a **fault** (also called a defect or bug) in a document, a design, code, data or a manual; when the faulty part is used
under the right conditions, the system shows a **failure**. Testing observes failures. Debugging traces a failure back
to a fault. Process improvement asks about the error.

```mermaid
flowchart LR
  error[Human error] --> fault[Fault in work product]
  fault --> failure[Failure in use]
  failure --> harm[Harm or cost]
  cause[Root cause] --> error
```

The diagram shows the chain from a root cause through error, fault and failure to harm. Three consequences follow:

- A fault may never cause a failure, because the triggering condition never occurs. It is still a fault, and a change of
  circumstances (a new machine, more data) may wake it.
- One error may leave many faults: a wrong assumption about screen size can be copied into several places.
- A failure may have no fault in the software at all: radiation, broken memory or a wrong cable can cause it.

Usage differs between communities. Reliability engineers, following Avizienis, Laprie, Randell and Landwehr's 2004
taxonomy of dependable computing, chain *fault, error, failure*, where "error" means a wrong internal **state**. The
testing community, as in the ISTQB glossary, uses *error* for the human mistake. Say which you mean when both kinds of
reader are in the room.

## The cost curve: what is known, and how well

The most repeated figure in software engineering says that a fault found after delivery costs a hundred times more to
repair than one found during requirements. Its best-known statements are Barry Boehm's *Software Engineering Economics*
(1981) and the 2001 article by Boehm and Victor Basili, "Software Defect Reduction Top 10 List", which says that the
ratio is *often* about 100 for large systems, and much smaller (around 5) for small, non-critical ones.

Treat the numbers with care. Laurent Bossavit, in *The Leprechauns of Software Engineering*, traced many of the popular
charts back to thin, old or misreported data. The direction of the effect is plausible and widely experienced; no single
multiplier holds for every project. Short feedback loops, automated tests and easy deployment can flatten the curve a
great deal, which is exactly the argument that Kent Beck made for Extreme Programming.

The mechanism is more useful than any multiplier. The cost of a late fault is the sum of the work **built on top of it**:

| Fault found during | What has to be redone |
|---|---|
| Discussion of the wish | A sentence |
| Requirements review | The requirement, perhaps its neighbours |
| Design | Requirement, design note, estimates |
| Coding | All of the above, and code |
| System test | All of the above, and tests, builds, test runs |
| Use | All of the above, a release, support, lost data, lost trust |

A worked estimate, with invented hours that only illustrate the method: suppose that R4 (`#DIV/0!` for no numbers) was
never agreed. Asking the teacher takes 0.1 hours. Changing it after release takes 0.5 hours of code, 0.5 of tests,
1 hour of manual and release work, and 0.5 hours per user who must be told. With ten users the late path costs about
7 hours, seventy times more, although the code change itself is one line.

## Cases with a documented record

Stories stick better than rules. These three are well documented, so you can read the sources yourself and see how
several small weaknesses lined up.

**Ariane 5, flight 501 (4 June 1996).** The launcher broke up less than a minute after lift-off. The inquiry board,
chaired by J.-L. Lions, traced the failure to the inertial reference software: a conversion of a 64-bit floating-point
value to a 16-bit signed integer overflowed, because Ariane 5 had a different trajectory from Ariane 4, whose code was
reused. The backup unit ran the same software and failed in the same way. Lessons: reuse carries assumptions; redundancy
of identical software does not protect against a design fault.

**Therac-25 (1985 to 1987).** A radiation therapy machine gave massive overdoses to several patients. Nancy Leveson and
Clark Turner's study (IEEE *Computer*, July 1993) describes race conditions, unclear error messages, removal of hardware
interlocks in favour of software, and an organisation that did not believe the reports. It is the standard warning
against looking for "the one bug".

**Mars Climate Orbiter (1999).** The spacecraft was lost because one piece of ground software produced thruster impulse
in pound-force seconds while another expected newton seconds. Each side was consistent with itself; the **interface**
was wrong. Chapter 23 returns to this kind of fault.

In all three, the fault was one link in a chain. James Reason's "Swiss cheese" picture of accidents (layers of defence,
each with holes, and harm when the holes line up) is a useful frame for software too: requirements review, compiler
warnings, unit tests, system tests and monitoring are layers.

## Analysing a fault

Two light methods are enough for a small team.

**Five whys**, associated with the Toyota production system: ask "why?" repeatedly until you reach something you can
change. For the clamp fault of the chapter:

1. Why did the preview crash? The lower limit exceeded the upper limit.
2. Why? The upper limit was computed from the screen width, which was very small.
3. Why was that not handled? The author had large screens in mind.
4. Why did no test see it? No test opened the preview for every hardware profile.
5. Why not? Nothing asked that features depending on hardware be tested across all profiles.

The last answer is a **process** change. The method has a weakness: it follows one path, while real accidents have
several. A cause-and-effect (Ishikawa) diagram, or simply asking "and what else?", widens the view.

**Phase containment** asks, for each fault: in which activity was it introduced, and in which was it found? The share
of faults removed before release is often called *defect removal efficiency*:

`DRE = faults found before release / (found before + found after release)`

With 45 faults found before release and 5 reported in the first months after, DRE is 90 per cent. It can only be computed
in retrospect, and it rewards a team whose users do not report faults, so read it together with other evidence.

Keep the analysis **blameless**: people describe what they knew at the time, and the question is what made the mistake
easy. A review that looks for a culprit teaches everyone to hide information.

## Pitfalls and trade-offs

Before you use any of this to persuade somebody, check yourself against these traps.

- **Survey figures about "failed projects"** (the best known come from the Standish Group's CHAOS reports) depend on the
  definition of failure and have been criticised, for instance by Eveleens and Verhoef in *IEEE Software* (2010). Do not
  quote a percentage without reading how it was measured.
- **Success has several meanings**: delivered on time and budget, met the requirements, or gave value. A project can
  pass one test and fail another.
- **Early prevention costs too.** Reviewing every line of a throw-away prototype is waste. Spend effort in proportion to
  the harm that a late fault would do.

## Further reading

- Frederick P. Brooks, *The Mythical Man-Month*, and the essay "No Silver Bullet" (1986).
- Nancy Leveson, *Engineering a Safer World*.
- Laurent Bossavit, *The Leprechauns of Software Engineering*.
- James Reason, *Human Error*.

## Your next step

Pick one fault that you made recently, however small, and walk it through the five whys. Stop when you reach a habit
that you can change this week. That one change is worth more than any chart.

[Back to the chapter](../01-why-projects-fail.md) | [Course index](../README.md) | [Next in depth](02-life-cycles.md)

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
