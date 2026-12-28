# 26. Acceptance testing: in depth

[Back to the chapter](../26-acceptance.md) | [Course index](../README.md)

Welcome. Acceptance is the moment when somebody else decides. That can make you nervous, and good preparation helps
everyone to stay calm and fair. Here is how to prepare.

## Forms of acceptance testing

Different people care about different things, so ask early who has to say yes.

| Form | Who | Question |
|---|---|---|
| User acceptance | intended users | can we do our work with it? |
| Operational acceptance | those who run it | can it be installed, backed up, restored, updated? |
| Contractual | customer against a contract | are the agreed criteria met? |
| Regulatory | against law or standard | may it be used at all? |
| Alpha | potential users at the developer's site | early reactions under observation |
| Beta, field | users at their own sites | what happens in real conditions? |

Names and boundaries differ between organisations. Large contracts also distinguish a **factory acceptance test** (at
the supplier) and a **site acceptance test** (after installation).

## Preparing

Agree **before** the session: the criteria, the version, the environment, the data, who decides, and what counts as a
reason to reject. Criteria invented during the session are new requirements.

Entry conditions protect the user's time: system tests passed, known faults listed, installation checked. The user
should not be the first to try to start the program.

```mermaid
sequenceDiagram
  participant Developer
  participant User
  participant Owner as Decision maker
  Developer->>User: version, known faults, criteria
  User->>User: perform tasks with own data
  User-->>Developer: observations
  User->>Owner: results per criterion
  Owner-->>Developer: accept, accept with remarks, or reject
```

The diagram shows the developer handing over, the user working, and the decision being made by a named person.

## During the session

Let the user hold the keyboard. Write down what they do, hesitate over and say; do not explain unless they are stuck, and
record that they were. Separate three things in your notes: **fault** (differs from the agreed requirement), **change**
(the requirement was met and is not what they need), and **question** (nobody decided).

The teacher's remark in the exercise ("I wanted the mark itself for an even count") is valuable: statisticians know the
*low median* and *high median*, which pick one of the two middle values. R2 was verified and failed validation. Handle it
as a change: new requirement, impact analysis (chapter 10), new tests.

## The record

| Field | Example |
|---|---|
| Product and version | spreadsheet, tag v1.1 |
| Environment | DOSBox version, profile |
| Criteria | each with pass, fail or not tried |
| Deviations and remarks | with fault report numbers |
| Decision | accepted with remarks |
| Name, role, date | |

"Not tried" is a result of its own.

## Acceptance test-driven development

In **ATDD** the criteria are turned into executable tests before coding, so that acceptance holds few surprises. It does
not remove the session with the user: a passing script shows that the agreed examples work, not that they were the right
examples.

## Beta tests in practice

State what testers should try, how to report, which data may be lost, and when the test ends. Collect environment facts
automatically where possible, and only with consent. A silent beta tester is not a satisfied one; ask.

## Pitfalls

Each of these makes a "yes" worth less than it looks.

- The developer demonstrating instead of the user testing.
- Sample data supplied by the developer: real data has the odd cases.
- Pressure to sign: "accepted" with an unwritten list of remarks becomes a dispute.
- Treating silence after delivery as acceptance, unless a contract says so.

## Further reading

- Gojko Adzic, *Bridging the Communication Gap*.
- Rex Black, *Managing the Testing Process*.
- ISO/IEC/IEEE 29119-1, on test levels and terminology.

## Your next step

Ask a friend to do one task with your program and their own data while you only watch. It is hard to stay silent, and
you will learn a great deal.

[Previous in depth](25-nonfunctional.md) | [Back to the chapter](../26-acceptance.md) | [Course index](../README.md) | [Next in depth](27-faults.md)

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
