# 14. Enemies and simple artificial intelligence

## Goal

At the end you can describe an enemy behaviour as rules and predict it.

**In depth:** [background and reference for advanced readers](in-depth/14-enemies-ai.md).

## Words you need

- **AI** (artificial intelligence): in games, the rules that decide what a computer-controlled thing does.
- **Behaviour**: what it does in a given situation.

## Explanation

A good enemy is understandable and not perfect. In [Cellar Chase](../../games/types/maze/maze/maze-chase.md) the pink ghost always takes the shortest way to you.
The cyan ghost mostly does the same, but at one crossing in four it chooses a way by chance. So the two often come from
different sides. Both are slower than you. A ghost does turn back when that is the shortest way to you. When you eat a
power lantern, both ghosts move by chance and even more slowly. These rules are simple, so you can learn them and plan.

The computer player of [Flip Fields](../../games/types/board/reversi/flip-fields.md) shows another kind. On easy it takes the move that flips the most
discs. On medium and hard it looks several moves ahead and values corners highly. The easy rule is simple and plays
badly, which is useful.

![The ghosts of Cellar Chase are the enemies studied here.](../../images/overview/cellar-chase-c64.png)

*The ghosts of Cellar Chase are the enemies studied here.*

## Follow along

Play Flip Fields on easy and on hard. In Cellar Chase, stand still in one place and watch the two ghosts.

## Design questions

There is no single right answer. Write your answer and your reason.

1. Why is "take the most discs now" a weak strategy?
2. The pink ghost may turn back when that is the shortest way. What would change if it could never turn back?
3. Design an enemy with two rules that looks cleverer than it is.

## Your game

Describe each enemy or obstacle of your game in two or three "if ... then" rules.

## Common mistakes

- An enemy that knows things the player cannot.
- So much cleverness that the player cannot see it; it looks like chance.

## Worked example

[Reasoning for chapter 14](solutions/14-enemies-ai.md). Try the questions first.

[Previous chapter](13-difficulty.md) | [Course index](README.md) | [Next chapter](15-economy.md)

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../LICENSE.md).*
