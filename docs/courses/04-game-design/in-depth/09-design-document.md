# In depth: the design document

[Back to chapter 9](../09-design-document.md) | [Course index](../README.md)

Welcome. A design document is simply a way of remembering what you decided and why, and of letting others help you. This
page shows lighter and heavier forms, so that you can pick one that you will really keep up to date. Read it at your
leisure.

## Forms of design documentation

The industry once favoured very large "design bibles". They were hard to keep true and were seldom read in full, so you
need not write one. Lighter forms are now common:

| Form | Idea | Suits |
|---|---|---|
| One-page design (Stone Librande, talk at GDC 2010) | one large annotated drawing per system | systems with relationships; wall posters |
| Living wiki | many small linked pages | teams; needs gardening |
| Specification with numbers | rules as tables | small games; testing |
| The data itself | tables and levels are the reference | games built on editors |
| Executable examples | test scripts that state expected results | rules that must not change by accident |

The last two are unusually strong in this repository: the numbers live in `assets/`, and each ending of a game has a test
script. A document that repeats the numbers will drift; a document that says *where* they are and *why* they have their
values does not.

## Writing rules that can be tested

A requirement is testable when two people would agree whether it was met. This matters because you can only finish what
you can check.

| Vague | Testable |
|---|---|
| Enemies are smart | Unless frightened, the pink ghost steps to the neighbouring cell nearest the keeper, even if that means turning back |
| Trading is balanced | No port sells a cargo for more than it charges for it |
| The game is not too long | A complete investigation takes about 15 minutes of play |

The third is testable only by watching players. Say how you will check each rule: by the program, by a script, or by a
person.

## Diagrams that earn their place

Draw your screens as a state diagram and you will find missing exits faster than by writing sentences.

```mermaid
stateDiagram-v2
    [*] --> Title
    Title --> Docked: choose to start
    Docked --> Chart: open chart
    Chart --> Docked: back
    Chart --> Flight: launch
    Flight --> Docked: reach the lantern
    Flight --> Ending: hull is gone
    Docked --> Ending: credits reach the goal
    Ending --> [*]
```

This one follows the Lantern Reach manual: you move between dock, chart and flight, you can lose in flight and you win
while docked.

## A skeleton you can copy

Please do copy it. An empty heading is a helpful question that you have not answered yet.

1. Premise in three sentences.
2. The loop, at moment and session scale.
3. Screens and how to get between them.
4. Rules, in tables with units; mark which values are editable.
5. Controls.
6. Content list and the editor for each.
7. Platforms, and what differs.
8. Tests: how each ending is reached.
9. Out of scope.
10. Open questions, with the date on which each will be decided.

Items 8 and 10 are the ones most often left out. The [editor contract](../../../editor-specs.md#17-standing-rule-a-game-keeps-its-content-in-editable-assets-all-future-games)
of the repository asks for a specification before any large game.

## Recording decisions

A short **decision record** saves you from fighting the same argument twice: the question, the options, what was chosen,
why, and what would make you reconsider. The idea is well known in software as the *architecture decision record*,
described by Michael Nygard in 2011.

## When documents and games disagree

One of them is wrong, and somebody must decide which. This happens in every project: in this repository a specification
once still gave an old number of ports after the data had grown. These cheap habits limit it:

- keep numbers in one place;
- change document and code in the same commit (rule 1 of this repository);
- let a test read the data rather than copy it;
- date anything that describes the present state.

## Audiences of one document

| Reader | Wants |
|---|---|
| programmer | exact rules, edge cases, data formats |
| artist | sizes, colours per platform, list of pictures |
| tester | endings, expected results, known omissions |
| you in six months | the reasons |

Put the reasons next to the rules. A number without a reason is either never changed or changed carelessly.

## Your next step

Fill in just items 1, 2 and 8 of the skeleton for your game. Half a page is a good start, and you can grow it as you
learn. Chapter 10 then shows you how to try the ideas before you build them.

## Further reading

- Stone Librande, "One-Page Designs" (GDC 2010).
- Karl Wiegers and Joy Beatty, *Software Requirements*.
- [Course 5](../../05-requirements-testing/README.md) of this repository, on requirements and testing.

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
