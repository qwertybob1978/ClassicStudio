# 2. Life cycles: waterfall, iterative, V-Model, Agile: in depth

[Back to the chapter](../02-life-cycles.md) | [Course index](../README.md)

Welcome. This page shows you where the life-cycle models came from and, more usefully, why each one orders the work as
it does. Once you see the reason behind a model, you can choose and mix them with confidence.

## A short history

The history is worth knowing because several famous "rules" turn out to be misreadings.

- **1956.** Herbert Benington described a phased approach to building the large programs of the SAGE air-defence
  system (republished in 1983). Phases, with documents between them, are older than the word "waterfall".
- **1970.** Winston W. Royce published "Managing the Development of Large Software Systems". His first figure shows the
  phases flowing one into the next; he then says that this simple form is risky and invites failure, and proposes
  additions: design first, document the design, "do it twice", plan and control testing, involve the customer. The
  paper does not use the word *waterfall*.
- **1976.** Bell and Thayer's paper on software requirements is usually cited as the earliest use of the word.
- **1980s.** Barry Boehm's **spiral model** (published in the mid 1980s, widely read in its 1988 form in *Computer*)
  orders work by **risk**: each turn sets objectives, examines the biggest risks, builds or analyses to reduce them, and
  plans the next turn.
- **1990s.** Iterative methods multiplied: Rapid Application Development, the Unified Process of Jacobson, Booch and
  Rumbaugh, Scrum, Extreme Programming.
- **2001.** The Agile Manifesto (chapter 4).

Iteration is not an invention of the 1990s. Craig Larman and Victor Basili's article "Iterative and Incremental
Development: A Brief History" (*Computer*, 2003) shows it in projects from the 1950s onwards, including NASA's Project
Mercury.

## Incremental is not the same as iterative

- **Incremental**: build the product in slices; each slice adds something (first the grid, then formulas, then saving).
- **Iterative**: build a version and improve it (first a crude formula reader, then a better one).

Good projects do both. Jeff Patton's picture of the Mona Lisa is a helpful contrast: incremental work paints the
picture one finished corner after another; iterative work sketches the whole and then refines it.

```mermaid
flowchart TB
  objectives[Set objectives] --> risks[Find the biggest risk]
  risks --> build[Prototype or build to reduce it]
  build --> review[Review with stakeholders]
  review --> objectives
```

The diagram shows one turn of a risk-driven cycle, which starts again after the review.

## Choosing a model

No model is best. These questions separate the cases:

| Question | If the answer is yes, favour |
|---|---|
| Are needs well understood and stable? | Plan-driven, sequential |
| Will users learn what they want by using it? | Short iterations |
| Is there one large technical unknown? | Spiral: attack it first |
| Must an auditor see evidence per requirement? | V-Model or another traceable process |
| Is release cheap and reversible (a web service)? | Continuous delivery |
| Is release expensive (ROM, pressed discs, certified device)? | More verification before release |
| Is the team large or spread across organisations? | Explicit interfaces and documents |

Boehm and Richard Turner, in *Balancing Agility and Discipline* (2003), propose placing a project on five axes: size,
criticality, how much the requirements change, the skill mix of the people, and the culture (does the team thrive on
freedom or on order?). Small, volatile, non-critical work with experienced people leans Agile; large, stable, critical
work leans plan-driven. Most projects are mixed, and the model can be mixed too.

## Worked example: the same feature four ways

`MEDIAN` for the teacher, about a day of work:

- **Sequential**: write R1 to R8 and have them signed; write the design note; code; test; hand over. The teacher sees the
  result once, at the end. A misunderstanding about even counts surfaces then.
- **Incremental**: deliver `MEDIAN` of an odd count; then even counts; then errors and limits.
- **Iterative**: deliver a crude version that reads one range; watch the teacher use it; widen it.
- **Test-first Agile**: agree three examples with the teacher, turn them into tests, deliver, ask for the next example.

For a change this small the differences are modest. They grow with size, because the cost of a wrong assumption grows
with the amount of work built on it (chapter 1).

## Related names you will meet

You will hear these words at work, so here is what people usually mean by them.

- **Big-bang** development: no visible model; code until it seems right. Acceptable for an experiment you will discard.
- **Prototyping**: a throw-away prototype answers a question; an *evolutionary* prototype grows into the product. Decide
  which you are building before you start, or the throw-away one will be shipped.
- **Stage-gate**: management decisions between phases, common in hardware and product companies; it can wrap around
  iterative engineering work.
- **ISO/IEC/IEEE 12207** describes software life-cycle *processes* (acquisition, development, operation, maintenance and
  more) without prescribing their order. It is a checklist of what must happen, not a model.

## Pitfalls

Watch for these, in your own projects too. Each one keeps the name of a model and loses its point.

- Calling a sequential project "Agile" because it has stand-up meetings.
- Iterating without a way to learn: if nobody looks at the result of an iteration, it was only a slice of a waterfall.
- Sequential phases with no return path. Real waterfalls always had rework; refusing to plan for it does not remove it.
- Treating maintenance as an afterthought, although for long-lived products it is often the larger part of the cost.

## Further reading

- Winston W. Royce, "Managing the Development of Large Software Systems" (1970).
- Barry Boehm, "A Spiral Model of Software Development and Enhancement".
- Craig Larman, *Agile and Iterative Development*.
- Steve McConnell, *Rapid Development*.

## Your next step

Think of your last small project. Which question in the table would you have answered "yes" to, and did your way of
working match it? If not, change just one thing next time.

[Previous in depth](01-why-projects-fail.md) | [Back to the chapter](../02-life-cycles.md) | [Course index](../README.md) | [Next in depth](03-v-model.md)

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
