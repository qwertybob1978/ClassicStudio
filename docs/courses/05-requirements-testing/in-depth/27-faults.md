# 27. Faults: reporting, triage and regression: in depth

[Back to the chapter](../27-faults.md) | [Course index](../README.md)

Welcome. A good fault report is a kindness to the person who has to repair the fault, often you. This page shows you
how to write one, how to follow it through and how to debug calmly.

## The word

Engineers called defects "bugs" long before computers; Thomas Edison used the word in the 1870s. The famous moth is in
the logbook of the Harvard Mark II, dated 9 September 1947, taped beside the note "First actual case of bug being found".
The note is a joke precisely because the word was already in use. Grace Hopper worked on the machine and told the story;
it is not certain who found the insect. The logbook is in the Smithsonian's National Museum of American History.

## Content and quality of reports

Bettenburg and colleagues (2008, "What Makes a Good Bug Report?") surveyed developers of large open projects: the most
useful items were **steps to reproduce**, stack traces and test cases, and these were also hard for users to supply.

Make the example **minimal**: remove cells, lines and options while the failure remains. Andreas Zeller's **delta
debugging** automates that halving.

A good title states symptom and condition: "MEDIAN of an even count shows the upper middle value", not "median broken".

## The life of a report

```mermaid
stateDiagram-v2
  [*] --> New
  New --> Open : reproduced
  New --> Rejected : not a fault or duplicate
  Open --> Fixed : change made
  Fixed --> Closed : confirmed
  Fixed --> Open : still fails
  Open --> Deferred : decided to wait
  Deferred --> Open : picked up
  Closed --> Open : returns
```

The diagram shows usual states; trackers differ. Every move out of the normal path should carry a reason.

## Severity and priority

Why two words? How bad something is and how soon you must act are different questions.

| | High priority | Low priority |
|---|---|---|
| **High severity** | crash on saving for all users | crash on a machine almost nobody has |
| **Low severity** | misspelt product name on the first screen | untidy spacing in a rare dialog |

Define the levels with examples, or every report arrives as "critical". IEEE 1044 is a standard for classifying software
anomalies; IBM's **Orthogonal Defect Classification** (Ram Chillarege and others, 1992) tags each fault by type and
trigger, so that patterns across many faults show where the process leaks.

## Debugging methodically

When you are stuck, a fixed order of steps stops you from changing things at random.

1. **Reproduce** it; if you cannot, collect more facts.
2. **Simplify** the input.
3. **Hypothesise**, predict, and test the prediction.
4. **Locate**: halve the search space with prints, a debugger, or `git bisect` through history.
5. **Fix the cause**, not the symptom; look for the same error elsewhere.
6. **Add the regression test** and see it fail without the fix.

Some failures change when observed. A 1985 report by Jim Gray made the name *Heisenbugs* well known for faults that
vanish on retry: timing, uninitialised memory, order of tasks. Record everything about the run, since another may not
come.

## Triage

Triage meetings decide: is it real, how bad, how soon, who. Keep them short and keep the reasons. A backlog of hundreds
of old reports is noise; close what will never be done, and say so honestly. "Will not fix" with a reason and a
workaround respects the reporter.

## Security faults

Offer a private channel for reports that could be abused, acknowledge them, and publish the fix and the affected
versions. Public numbering uses **CVE** identifiers; severity is often scored with **CVSS**.

## Further reading

- Andreas Zeller, *Why Programs Fail*.
- David Agans, *Debugging: The 9 Indispensable Rules*.
- Cem Kaner's writing on bug advocacy.

## Your next step

Write your next fault note as if a stranger had to reproduce it. If you find the cause while writing, that is not
wasted time: it happens very often.

[Previous in depth](26-acceptance.md) | [Back to the chapter](../27-faults.md) | [Course index](../README.md) | [Next in depth](28-ci.md)

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
