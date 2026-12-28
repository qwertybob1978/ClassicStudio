# 24. Extreme Programming as a whole

## Goal

At the end you can name the values and practices of Extreme Programming, and plan your application with them, alone or
with a partner.

## Words you need

- **Extreme Programming**, or **XP**: a way of building software in small steps, with a lot of feedback.
- **Practice**: something you do again and again, on purpose.
- **Feedback**: finding out quickly whether what you did was right.

## Why this way of working?

The longer you wait to find out that something is wrong, the more work you have built on top of it. A mistake found
after a minute costs a minute. The same mistake found after three months may cost weeks. XP shortens that wait: tests
answer in seconds, a partner answers at once, the user answers after every small release.

XP names five **values**: communication, simplicity, feedback, courage and respect. Courage means that you dare to
change code, and throw away what is wrong. Your tests are what make that safe.

```mermaid
flowchart LR
    A[story] --> B[test]
    B --> C[code]
    C --> D[refactor]
    D --> E[build all]
    E --> F[release]
    F --> A
```

## You have already practised most of it

| Practice | Chapter |
|---|---|
| Coding standard | 1 |
| Small steps, test first | 2, 4 |
| Simple design, refactoring | 3, 5, 9 |
| Pair programming, review | 6, 15 |
| Collective ownership, metaphor | 7, 8 |
| Small releases, continuous integration | 10, 23, 33 |
| User stories, planning game | 13, 25 |
| Sustainable pace | 20 |

The practices hold each other up. Refactoring is risky without tests. Collective ownership is hard without a coding
standard. So if you drop one, look at what was leaning on it.

## Alone or with a partner

With a partner, one writes and one reviews, and you change places often. Alone, the test is your partner: write it
first, leave the code for an hour, then read it as if somebody else wrote it.

Design all the time, a little at once, not only at the start. You know more in week three than on day one.

## Follow along

Read [course 5](../05-requirements-testing/README.md), chapters 5 and 6, about Scrum and Kanban. Which of the practices
above do they leave to the team to choose?

## Exercises

1. **This week.** Write one page: how you work on your application. *Check:* it says when you test and when you release.
2. **The skipped one.** Pick the practice you skip most often. Use it for one day and write down what changed.

[Notes on the solutions](solutions/24-extreme-programming.md)

## Common mistakes

- Doing the practices without the feedback: a build that nobody looks at helps nobody.
- Calling long hours "extreme". The name has nothing to do with that.

**In depth:** [background and reference for advanced readers](in-depth/24-extreme-programming.md).

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../LICENSE.md).*
