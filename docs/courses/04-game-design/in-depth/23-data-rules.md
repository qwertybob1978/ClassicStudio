# In depth: tables, text and rules as data

[Back to chapter 23](../23-data-rules.md) | [Course index](../README.md)

Welcome. When your numbers and words live in tables, you can tune a game without rebuilding it in your head each time.
This page shows how far to take that idea and how to stay safe. It is optional, and useful the first time a typing
mistake costs you an evening.

## How far to go

"Data-driven design" places behaviour in data that a program interprets. You can picture it as a ladder:

| Step | Data holds | Example here | Cost |
|---|---|---|---|
| Constants | single numbers | `tuning` rows | almost none |
| Tables | many like things | pay table, ports, waves | a schema and checks |
| Grammars of content | maps in characters | level rows | a validator |
| Rules packs | named rules a program understands | `twentyone.cmrules`, `flip.cmrules` | design of the vocabulary |
| Scripts | logic | not used | an interpreter, debugging, errors at run time |

Each step buys freedom for the designer and costs testing: a new combination of data is a program nobody has run. Stop at
the lowest step that serves you. A warning often given to programmers is the **inner-platform effect**: a data format that
grows until it is a poor programming language.

## A schema does most of the checking

Why let the computer check your data? Because you will make typing mistakes, as everybody does.

A `.cmdata` column has a type, optional `Min` and `Max`, a string length, and may be a **reference** to another table (as a
reel stop refers to a symbol). References catch spelling mistakes that plain text would accept.

```mermaid
classDiagram
    class Symbol {
        name
        letter
    }
    class StripStop {
        reel1
        reel2
        reel3
    }
    class PayRow {
        three
        two
        one
    }
    StripStop --> Symbol : shows
    PayRow --> Symbol : pays for
```

In Lucky Reels, both the stops on the strips and the rows of the pay table point at a symbol, so a misspelt name is
caught at once.

Checks come in three layers: **type and range** (the schema), **consistency** (every symbol has a pay row; the right
number of rows), and **playability** (a level can be solved; return to player within bounds). The first is free, the second
is a few lines, and the third is where the faults are. The reels engine stops the build with `#error` when the tables do
not have the expected shape, a cheap and effective second layer. The third layer has a lesson of its own on the
[chapter 4 page](04-choices.md): an early automatic check computed the return without the
hold buttons, and so passed a game that the player could always beat.

## Numbers that should not be editable

Not everything should be open to change. Keep these out of the tables, or check them carefully:

- numbers that the code relies on in a way no check covers (array sizes, fixed layouts);
- numbers whose change breaks recorded tests, unless tests follow them;
- numbers that only mean something together (change one, get nonsense).

For a reader of your data, a column name with a unit saves guessing: `jump_speed` in eighths of a pixel per frame is not
obvious. Say it in the documentation or the name.

## Text

Even if you write only in English today, a little care now makes a translation possible later.

Keeping all words in tables makes translation, proofreading and length checks possible. Plan for longer languages: a
common rule of thumb is to allow 30 % or more extra room over English, and more for very short strings. Watch for
accented characters, which old character sets may lack, and never build sentences by gluing fragments, since word order
differs between languages.

## Randomness with a seed

A seed lets you replay a game exactly, which is a great help when you hunt a fault.

Tables plus a seed reproduce a game exactly. The table games use a 32-bit **linear congruential generator**
(`state = state * 1103515245 + 12345`, masked to 32 bits) and take bits from the upper half, because the low bits of such
a generator repeat quickly: the lowest bit simply alternates. It is fine for card shuffles in a game and unsuitable for
anything where money or security depends on it: the sequence can be predicted.

**Shuffling** uses the Fisher-Yates method: walk from the last card down, swapping each with a random one at or below it.
Swapping each card with any card, a common mistake, favours some orders over others.

## Versions

Your players keep their files, so plan for old data.

Data lives longer than code assumes. Give every format a version number; refuse newer files with a clear message; convert
older ones or say that you cannot. Mars Conquest states which old projects no longer build.

## Your next step

Move one fixed number from your code into a table, give it a clear name and a minimum and maximum, then try a silly
value and see what happens. A clear error message is a success. Chapter 24 looks at the program that reads these tables.

## Further reading

- Robert Nystrom, *Game Programming Patterns*, chapters "Type Object" and "Bytecode".
- Donald E. Knuth, *The Art of Computer Programming*, volume 2, on random numbers and shuffling.
- [Editor contract](../../../editor-specs.md).

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
