# 7. Stakeholders and elicitation: in depth

[Back to the chapter](../07-stakeholders.md) | [Course index](../README.md)

Welcome. Asking people what they need sounds easy, and then the first interview surprises you. This page gives you more
ways to listen, and explains why each one catches something that the others miss.

## Who counts as a stakeholder

A stakeholder is anyone who affects the product or is affected by it. Ian Alexander's *onion model* draws them in rings
around the product: those who operate it, those who benefit from its results, and the wider world (regulators, the
public, competitors, even people who would misuse it). Gause and Weinberg, in *Exploring Requirements* (1989), advise
listing also the people you wish to **disfavour**: a pupil who wants to alter marks is a stakeholder whose wish you must
defeat.

Useful questions to find the missing ones: Who pays? Who installs and repairs it? Who types the data? Who reads the
output? Who is harmed if it is wrong? Who can stop the project?

## Sorting by power and interest

You cannot give everyone the same attention. This grid helps you spend your time where it matters, without forgetting
the others.

A common grid, derived from the work of Aubrey Mendelow, places each stakeholder by power over the project and interest
in it:

| | Low interest | High interest |
|---|---|---|
| **High power** | keep satisfied | work closely with them |
| **Low power** | watch, little effort | keep informed |

For `MEDIAN`: the teacher (high interest, some power) works closely with you; the school's computer manager (power,
little interest) must be kept satisfied; pupils (interest, little power) are informed and, ideally, observed. The grid
is a snapshot: people move when the project touches them.

## Elicitation techniques

Why more than one technique? People forget, simplify and guess, and each technique fails in its own way.

| Technique | Good for | Weakness |
|---|---|---|
| Interview | individual needs, reasons | people report what they believe they do |
| Observation, contextual inquiry | real work, unspoken habits | costs time; being watched changes behaviour |
| Workshop | resolving conflicts, shared words | loud voices dominate |
| Document and data analysis | existing rules and formats | describes the past |
| Questionnaire | many people | no follow-up questions; low response |
| Prototype | reactions to something concrete | mistaken for the product |
| Studying comparable products | expected behaviour | copies their mistakes |

Use at least two. What one technique hides another shows.

## The Kano model

Noriaki Kano and colleagues (1984) distinguished kinds of quality by their effect on satisfaction. **Basic** needs are
expected and unmentioned; their absence causes anger (a saved sheet reloads correctly). **Performance** needs: the more
the better (speed). **Delighters** are not expected (a hint that a mark is missing). Basic needs are the ones an
interview misses, because nobody thinks to say them. Delighters become expectations over time.

## Asking well

- Ask about the past and the concrete: "Tell me about the last time you gave marks back" beats "Would you like...?".
- Ask for examples and keep the real data; they later become test cases.
- Ask **why** to reach the need behind the proposed solution. "I want a button to sort" may mean "I want to see the
  middle mark".
- Ask about exceptions: the absent pupil, the pupil who joined late, a mark that was withdrawn.
- Be silent long enough. The second half of an answer is often the useful one.

Recording: get consent before recording anyone, keep only what you need, and remove names from examples such as class
lists. Personal data is subject to law (in the European Union, the GDPR) even in a hobby project for a school.

## From statements to requirements

```mermaid
flowchart LR
  words[Their words] --> need[Underlying need]
  need --> req[Candidate requirement]
  req --> check[Read back with examples]
  check --> words
```

The diagram shows a loop: record their words, find the need, propose a requirement and read it back with examples, which
produces new words.

Keep the chain visible by noting the **source** of each requirement. When it is challenged a year later, "the teacher,
interview of 3 May" is an answer.

## Conflicts

The maintainer wants small code; the teacher wants 500 marks. Do not hide the conflict in a vague sentence. State both,
show the cost of each (here: stack and memory on small machines, chapter 11), and let the person with authority decide.
Record the decision and the reason.

Techniques for ordering wishes include **MoSCoW** (must, should, could, will not for now), associated with Dai Clegg and
DSDM, and Wiegers' method of scoring benefit, penalty, cost and risk. Any scheme fails if everything is a "must".

## Personas and their limits

Alan Cooper popularised **personas** (in *The Inmates Are Running the Asylum*, 1999): described, imagined users that keep
a team from designing for itself. A persona built from research helps; one invented in a meeting only dresses up the
team's assumptions.

## Further reading

- Karl Wiegers and Joy Beatty, *Software Requirements*.
- Donald Gause and Gerald Weinberg, *Exploring Requirements*.
- Suzanne and James Robertson, *Mastering the Requirements Process*.
- Hugh Beyer and Karen Holtzblatt, *Contextual Design*.

## Your next step

Ask one person to show you how they do a task today. Say little and watch. Write down one thing you did not expect:
that is very often your most valuable requirement.

[Previous in depth](06-kanban.md) | [Back to the chapter](../07-stakeholders.md) | [Course index](../README.md) | [Next in depth](08-writing-requirements.md)

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
