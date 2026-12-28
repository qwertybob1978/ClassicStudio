# 12. Final project: in depth

[Back to the chapter](../12-final-project.md)

Welcome, and well done for getting this far. This page gives you ideas for making your adventure bigger and kinder to
its player: a little history, states, data tables, understanding words, saving and testing.

## A short history of the text adventure

*Adventure* (Colossal Cave Adventure) was written by Will Crowther in the mid-1970s, drawing on his knowledge of caves,
and greatly extended by Don Woods in 1977. It inspired *Zork*, whose authors went on to found Infocom. Infocom wrote
its games for a small virtual machine, the Z-machine, so that one game file ran on many different home computers, each
with its own interpreter. Home-computer magazines printed countless smaller adventures in BASIC, commonly built the way
this chapter's is: tables of rooms and a loop that obeys words.

## The game as a state machine

Thinking in *states* helps you to see what can go wrong. The *state* is everything that can differ from one moment to another: here `room`, `hasKey` and `finished`. Everything
else (names, exits) is fixed data.

```mermaid
stateDiagram-v2
    [*] --> Cellar
    Cellar --> Kitchen: north
    Kitchen --> Cellar: south
    Kitchen --> Hall: north
    Hall --> Kitchen: south
    Hall --> Free: open, with key
    Free --> [*]
```

The diagram shows the three rooms and the way out. It leaves out `take`, which changes what you carry but not where you
are.

Counting states is a useful check. Three rooms and one key, held or not, give six situations, few enough to try by
hand. Five rooms and two things that can be
dropped anywhere give 5 x 6 x 6 = 180; playing at random will not visit them all.

## Data rather than code

Why keep the map in `DATA`? The exits are numbers in a table, so a new room is a new `DATA` line and not a new branch. The same idea applies to the
things. Give each thing a place, and let a special number mean "carried":

<!-- basic: d12a -->
```basic
OPTION EXPLICIT
CONST Things = 2, Carried = 0
DIM SHARED thing$(Things)
DIM SHARED place(Things) AS BYTE
DIM SHARED room
DIM i

FOR i = 1 TO Things
  READ thing$(i), place(i)
NEXT

room = 2
Take "key"
Take "lamp"
Take "key"

SUB Take(word$)
  DIM i
  FOR i = 1 TO Things
    IF thing$(i) = word$ AND place(i) = room THEN
      place(i) = Carried
      PRINT "You take the "; word$; "."
      EXIT SUB
    END IF
  NEXT
  PRINT "There is no "; word$; " here."
END SUB

DATA "key", 2
DATA "lamp", 1
```

<!-- output: d12a -->
```text
You take the key.
There is no lamp here.
There is no key here.
```

The second attempt at the key fails without any extra code, because a carried key is no longer in room 2. One table
answers "where is it?", "may I take it?" and, with a loop for places equal to `Carried`, "what do I have?". A `drop`
command is one assignment.

## Words from the player

The chapter's program obeys exact words (in any mix of capitals). Players type `Go North`, `n` or `take the key`. Three small steps help a great
deal:

1. Tidy the line: `LCASE$` (the chapter does this already), `LTRIM$` and `RTRIM$`.
2. Split it at the first space, with `INSTR`, into a verb and an object.
3. List synonyms in one `CASE`: `CASE "north", "n"`.

<!-- basic: d12b -->
```basic
line$ = "  Take KEY "
line$ = LCASE$(RTRIM$(LTRIM$(line$)))
gap = INSTR(line$, " ")
verb$ = line$
object$ = ""
IF gap > 0 THEN
  verb$ = LEFT$(line$, gap - 1)
  object$ = LTRIM$(MID$(line$, gap + 1))
END IF
PRINT "["; verb$; "] ["; object$; "]"
```

<!-- output: d12b -->
```text
[take] [key]
```

When a command fails, say why: "You see no lamp here" teaches the player more than "I do not understand".

## Saving a game

Save the state and nothing else: the room, the places of the things, the flags. Write them with `WRITE #` in a fixed
order, preceded by a version number, so that a later version of your game can recognize an old file. Check what you read
back (is the room between 1 and `Rooms`?): `INPUT #` rejects what is not a number (see
[chapter 6](06-data-and-files.md)), but it cannot know which numbers make sense in your game.

## Testing

- **A map check.** For every exit from room A north to room B, B's south exit should lead back to A, unless you meant a
  one-way passage. A loop can test this and every exit number at the start of the program.
- **A walkthrough.** Keep a list of commands that wins the game, with the output you expect. Run it after every change.
  The repository's tests do this with the course programs: they feed the input and compare the whole output.
- **A stranger.** Watch someone play without helping. Each wrong word that they try is a candidate synonym.

## Design

Every room needs a reason to exist: a thing, a clue or an atmosphere. Puzzles should be fair, which means that the clue
appears before it is needed and that no action makes winning impossible without saying so. Write the map and the winning
path on paper first; it is far cheaper to move a line on paper than a room in the program.

## Further reading

- Nick Montfort, *Twisty Little Passages: An Approach to Interactive Fiction*.
- Ian Millington and John Funge, *Artificial Intelligence for Games*, on state machines.

## Your next step

Pick just one idea from this page, such as synonyms or a `drop` command, and add it to your game. Then let somebody else
play it. You can build real programs now; enjoy making this one your own.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
