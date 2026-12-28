# 4. Agile values and principles: in depth

[Back to the chapter](../04-agile.md) | [Course index](../README.md)

Welcome. The Manifesto takes a minute to read and much longer to practise. This page tells you where it came from,
which engineering habits make it work, and where it becomes difficult, so that you can judge for yourself.

## How it came about

In February 2001 seventeen practitioners met at the Snowbird ski resort in Utah. Among them were people behind Extreme
Programming (Kent Beck, Ward Cunningham, Ron Jeffries), Scrum (Ken Schwaber, Jeff Sutherland, Mike Beedle), Crystal
(Alistair Cockburn), Adaptive Software Development (Jim Highsmith) and DSDM (Arie van Bennekum), with authors such as
Martin Fowler and Robert C. Martin. These "lightweight" methods already existed; the meeting gave them a common name,
*Agile*, and a statement of four preferences with twelve principles behind it.

Each preference is a comparison, "this over that", not a rejection. The text says that the items on the right have
value. A team that drops documentation entirely has changed the sentence.

## The principles grouped

Twelve principles are hard to remember one by one. Grouping them shows you what they are trying to protect.

The twelve principles can be read as four concerns:

| Concern | Principles speak of | A practice that serves it |
|---|---|---|
| Value | early, continuous delivery; working software as the measure of progress; simplicity | small releases |
| Change | welcoming changed requirements, even late | refactoring, automated tests |
| People | business and developers together daily; motivated individuals; face-to-face talk; sustainable pace; self-organising teams | co-location or good remote habits |
| Quality and learning | technical excellence and good design; regular reflection and adjustment | review, retrospective |

"Welcome change" has a price tag. Change is cheap only when the code can be altered safely, which needs tests, small
steps and clean design. A team that adopts the meetings of Agile without the technical practices gets the churn without
the safety. Martin Fowler called the result "flaccid Scrum" in 2009.

## Extreme Programming as the technical core

Beck's *Extreme Programming Explained* (1999; a second edition in 2004) names practices that reinforce one another:
test-first programming, pair programming, continuous integration, refactoring, simple design, small releases, a customer
close to the team, shared ownership and a coding standard. The C++ course covers several. Removing one weakens others:
without tests, shared ownership is dangerous; without refactoring, simple design decays.

## The idea underneath: feedback

```mermaid
flowchart LR
  guess[Make a small guess] --> build[Build it]
  build --> show[Show or measure]
  show --> learn[Learn]
  learn --> guess
```

The diagram shows a loop: a small guess is built, shown or measured, and what is learned shapes the next guess. Agile
practices are loops of different lengths: seconds (a unit test), minutes (integration), a day (the team talks), weeks
(a review with users). The shorter loop catches the cheaper mistake.

## Where it is harder

No way of working fits everywhere. Knowing where the friction comes helps you plan for it instead of blaming the team.

- **Fixed price and fixed scope** contracts reward arguing about the contract. Alternatives fix time and budget and let
  scope vary.
- **Hardware and physical products** cannot be rebuilt every fortnight. Simulators and emulators shorten the loop (as in
  chapter 24), but not completely.
- **Safety and regulation** require recorded evidence. This is compatible with iteration if the records are produced as
  part of the work and checked by tools.
- **Many teams** need agreed interfaces and some planning ahead. Frameworks such as SAFe, LeSS and Nexus try to scale;
  they differ greatly and each has critics.
- **An absent customer** breaks the feedback loop. A proxy who guesses is not a customer.

## Working alone

Several principles speak of teams. A lone developer can still keep the loops: show work to a user each week, write tests
first, keep releases small, and hold a retrospective with the written log as partner. What is lost is the second pair of
eyes: replace it with review by a friend, static analysis and, at least, a night's sleep before reading your own diff.

## Common distortions

You may meet these under the name of Agile. Now you can recognise them and explain why they hurt.

- Velocity used to compare teams or people. It is a planning aid for one team.
- "No documentation" and "no design".
- Iterations that end with untested work "to be stabilised later".
- Ceremonies imposed on a team that may not change anything about how it works.

## Further reading

- [agilemanifesto.org](https://agilemanifesto.org): the statement and the principles.
- Kent Beck, *Extreme Programming Explained*.
- Alistair Cockburn, *Agile Software Development*.
- Lisa Crispin and Janet Gregory, *Agile Testing*.

## Your next step

Choose one feedback loop in your work and make it shorter this week, for example by showing unfinished work to a
friend. Notice what you learn that you would otherwise have learned late.

[Previous in depth](03-v-model.md) | [Back to the chapter](../04-agile.md) | [Course index](../README.md) | [Next in depth](05-scrum.md)

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
