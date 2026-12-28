# In depth: the design document

[Back to chapter 9](../09-design-document.md) | [Course index](../README.md)

*Background and reference for advanced readers. Nothing on this page is needed to finish the course.*

## Forms of design documentation

The industry once favoured very large "design bibles". They were hard to keep true and were seldom read in full. Lighter
forms are now common:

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

A requirement is testable when two people would agree whether it was met.

| Vague | Testable |
|---|---|
| Enemies are smart | The pink ghost takes the shortest route to the keeper at every junction, without reversing |
| Trading is balanced | No port sells a cargo for more than it charges for it |
| The game is not too long | A complete investigation takes about 15 minutes of play |

The third is testable only by watching players. Say how you will check each rule: by the program, by a script, or by a
person.

## Diagrams that earn their place

A state diagram of the screens finds missing exits faster than prose.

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

The diagram follows the Lantern Reach manual: dock, chart and flight, with the game lost in flight and won while docked.

## A skeleton you can copy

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

A short **decision record** prevents arguments from being fought twice: the question, the options, what was chosen, why,
and what would make you reconsider. The idea is well known in software as the *architecture decision record*, described
by Michael Nygard in 2011.

## When documents and games disagree

One of them is wrong, and it must be decided which. While preparing these pages, small disagreements between manuals,
specifications and data came to light (for example, documents giving different numbers of ports). This is normal. Cheap
habits that limit it:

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

## Further reading

- Stone Librande, "One-Page Designs" (GDC 2010).
- Karl Wiegers and Joy Beatty, *Software Requirements*.
- [Course 5](../../05-requirements-testing/README.md) of this repository, on requirements and testing.

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
