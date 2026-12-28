# 8. Writing requirements: functional, quality, constraints, testable: in depth

[Back to the chapter](../08-writing-requirements.md) | [Course index](../README.md)

Welcome. You write a requirement once and others read it many times, often when you are not there to explain. Here you
will find patterns and questions that make your meaning hard to miss.

## Standards and vocabularies

**ISO/IEC/IEEE 29148** covers requirements engineering; it replaced, among others, the older IEEE 830 recommendation for
software requirements specifications, which many templates still follow. The standard lists qualities of a good
requirement and of a good set, in substance: necessary, unambiguous, singular, feasible, verifiable, correct, and, for
the set, complete and consistent.

The keywords **MUST**, **SHOULD** and **MAY** have defined meanings in internet standards through RFC 2119, clarified by
RFC 8174 (the meanings apply only when the words are in capitals). Specifications in other fields often use *shall* for
the binding form. Pick one convention and state it at the top of the document.

## Sentence patterns: EARS

Why use a pattern? It makes you name the trigger and the response, which are the parts people most often leave out.

The *Easy Approach to Requirements Syntax*, presented in 2009 by Alistair Mavin and colleagues at Rolls-Royce, gives a
few shapes:

| Pattern | Shape | Example |
|---|---|---|
| Ubiquitous | The system shall ... | The spreadsheet shall accept `MEDIAN` in any letter case. |
| Event-driven | When *trigger*, the system shall ... | When a sheet is loaded, the spreadsheet shall recalculate. |
| State-driven | While *state*, the system shall ... | While a sheet is protected, the spreadsheet shall refuse edits. |
| Unwanted behaviour | If *condition*, then the system shall ... | If there is no number, then the cell shall show `#DIV/0!`. |
| Optional feature | Where *feature*, the system shall ... | Where a mouse is present, the user shall be able to select a range. |

(The protected-sheet line is only an illustration of the pattern.) The *unwanted behaviour* pattern is the valuable one:
it makes you think about what goes wrong.

## Quality requirements that can be tested

ISO/IEC 25010 offers a checklist of product qualities. The 2011 edition had eight characteristics; the 2023 edition has
nine, adding safety and renaming usability to interaction capability and portability to flexibility. Use it to ask "did
we forget a kind of quality?", not as a form to fill.

Tom Gilb's **Planguage** and the quality-attribute scenarios of the Software Engineering Institute both force numbers and
conditions. A scenario names a stimulus, the environment, and the measured response:

| Part | Example |
|---|---|
| Stimulus | the user changes one mark |
| Environment | 8088 at 4.77 MHz, sheet with 100 formulas |
| Response | all values are shown again |
| Measure | within 3 seconds in 95 of 100 trials |

The figure of 3 seconds is an example; a real one comes from users and from measurement.

## Ambiguity hunting

Use this table as a second reader. Each smell comes with the question that clears it up.

| Smell | Example | Question |
|---|---|---|
| Vague adjective | fast, friendly, robust | what number, under which condition? |
| Escape word | if possible, usually, as appropriate | when not? |
| Open list | etc., and so on | what exactly? |
| Passive without actor | the file is saved | by whom, when? |
| Pronoun | it is then deleted | what is "it"? |
| Universal | all, never, always | including which exceptions? |
| "and", "or" | the name and date or the number | how do they group? |

## Finding gaps: a worked example

Take R1 to R8 and cross kinds of input with kinds of position:

| Input | Direct argument | In a range |
|---|---|---|
| number | R1, R2 | R1, R2 |
| text cell | R3 | R3 |
| empty cell | R3 | R3 |
| error | R6 | R6 |
| literal text `"abc"` | **not decided** | not possible |
| formula giving an error inside `IF`, branch not taken | **not decided** | |

Also open: Does R5 count only numbers, or all cells of the range? (The wording says numbers; a test with 70 cells of
which 40 are empty should decide it.) Is 64 counted across several arguments together? What if two rules apply at once,
an error **and** more than 64 numbers: which error is shown? Each question is cheap now.

## Requirements and the existing system

A requirement that says "behaves like `AVERAGE`" is short and strong, but imports whatever `AVERAGE` does, including
surprises. Look it up and write the important cases out. In the engine of this repository, errors in used cells are
passed on, text cells in a range are skipped, and the average of no numbers is a division by zero.

## Managing change

Give each requirement a stable identifier that is never reused. Mark removed ones as removed. Keep the text under
version control, so that "when did R5 change and why?" has an answer. A **baseline** is a named, agreed version of the
set; changes after it are visible as changes.

## Trade-offs

More precision costs writing and reading time and can freeze choices too early. Formal notations (decision tables, state
machines, or specification languages such as Z and TLA+) remove ambiguity and demand skill. Use precision where a wrong
reading would be expensive.

## Further reading

- Karl Wiegers and Joy Beatty, *Software Requirements*.
- Tom Gilb, *Competitive Engineering*.
- Alistair Cockburn, *Writing Effective Use Cases*.
- RFC 2119 and RFC 8174.

## Your next step

Take one of your own requirements and hunt for a single vague word. Replace it with a number or an example. It is a
small step, and it is exactly what good requirements work feels like.

[Previous in depth](07-stakeholders.md) | [Back to the chapter](../08-writing-requirements.md) | [Course index](../README.md) | [Next in depth](09-user-stories.md)

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
