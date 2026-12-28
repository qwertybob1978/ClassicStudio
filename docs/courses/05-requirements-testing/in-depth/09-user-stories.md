# 9. User stories and acceptance criteria: in depth

[Back to the chapter](../09-user-stories.md) | [Course index](../README.md)

Welcome. A story is deliberately short, so the skill lies in the talk and the examples around it. This page helps you
split big wishes, write examples that decide, and know when a story is the wrong tool.

## Origins and forms

Kent Beck's *Extreme Programming Explained* (1999) introduced stories as short descriptions written on cards with the
customer. Ron Jeffries summed up the parts as **card** (a token for the story), **conversation** (where the detail is
found) and **confirmation** (the tests that show it is done). The sentence "As a ... I want ... so that ..." is often
credited to the company Connextra around the start of the 2000s. It is a prompt, not a law: the *so that* part is the one
that matters, because it allows a better solution.

## INVEST

These six questions help you find out, before you start, why a story might get stuck.

Bill Wake proposed a mnemonic (2003) for a good story:

| Letter | Meaning | Failing example |
|---|---|---|
| Independent | can be ordered freely | two stories that must ship together |
| Negotiable | details open to discussion | a story that dictates the algorithm |
| Valuable | someone benefits | "create a data structure" |
| Estimable | the team can size it | "support spreadsheets from other programs" |
| Small | fits well inside an iteration | "a chart editor" |
| Testable | pass or fail can be decided | "nicer menus" |

## Splitting large stories

Splitting is often the hardest part at first. The point is that every piece gives you something real to learn from.

Split so that every piece still gives some value: a **vertical** slice through screen, logic and storage, not a layer.

| Split by | Example for "statistics for marks" |
|---|---|
| Operation | average first, then median, then mode |
| Rule | numbers only; then text ignored; then errors |
| Data variety | one column; then several ranges |
| Interface | formula first, menu command later |
| Quality | works; then works quickly on an 8088 |
| Happy path first | correct input; then every wrong input |

A story that cannot be split because too much is unknown calls for a **spike**: a short, time-boxed investigation whose
result is knowledge.

## Acceptance criteria and behaviour-driven development

Dan North described **behaviour-driven development** in the mid 2000s as a way to make test-first work understandable:
talk about behaviour in examples. The *Given, When, Then* form comes from that work. Cucumber and similar tools can run
such text, written in the **Gherkin** language, through glue code.

```gherkin
Scenario Outline: median of marks
  Given the marks <marks>
  When I ask for the median
  Then the result is <result>

  Examples:
    | marks      | result |
    | 3, 9, 1    | 3      |
    | 3, 9, 1, 4 | 3.5    |
    | 7          | 7      |
```

The table of examples shows the rule better than a paragraph does. Gojko Adzic's *Specification by Example* describes
teams that use such tables as living documentation. The cost is the glue code and its upkeep; if no non-programmer ever
reads the scenarios, a plain unit test is cheaper.

**Example mapping** (Matt Wynne) is a short workshop: one card for the story, cards for rules, cards for examples under
each rule, and red cards for questions. Many red cards mean the story is not ready.

```mermaid
flowchart TB
  story[Story: middle mark] --> r1[Rule: even count uses mean]
  story --> r2[Rule: text is ignored]
  r1 --> e1[Example: 1 3 4 9 gives 3.5]
  r2 --> e2[Example: absent is skipped]
  story --> q[Question: how many marks at most]
```

The diagram shows one story with two rules, an example under each, and one open question.

## What stories do not carry well

- **Cross-cutting qualities** (speed, security, portability): write them as constraints or put them in the definition of
  done.
- **Complex interactions** with many alternative paths: a **use case** (Ivar Jacobson; see Cockburn's book for a practical
  style) with a main success scenario and numbered extensions is clearer.
- **The big picture**: Jeff Patton's **story map** lays activities out from left to right and detail downwards, which
  shows what a first release must contain.
- **Lasting knowledge**: cards are thrown away. What must be remembered belongs in tests and documents.

## "As a developer..."

Technical work (refactoring, upgrading a compiler) has value, but dressing it as a user story often hides it. Say plainly
what it is, and what risk or cost it removes. Some teams keep such items in the same backlog so that they are ordered
against the rest, which is the important part.

## Further reading

- Mike Cohn, *User Stories Applied*.
- Gojko Adzic, *Specification by Example*.
- Jeff Patton, *User Story Mapping*.

## Your next step

Take a wish that feels too big and split it once, so that the first piece could be shown to somebody this week. You
will be surprised how often that is possible.

[Previous in depth](08-writing-requirements.md) | [Back to the chapter](../09-user-stories.md) | [Course index](../README.md) | [Next in depth](10-traceability.md)

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
