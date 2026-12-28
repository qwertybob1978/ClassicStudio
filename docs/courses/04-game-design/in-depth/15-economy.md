# In depth: economies, numbers and balance

[Back to chapter 15](../15-economy.md) | [Course index](../README.md)

Welcome. An economy is anything your player gathers and spends, and getting its numbers right is very satisfying. This
page works through one trading game with real figures. It also answers a follow-along exercise of the chapter, so try
that first.

## Sources, sinks, converters

Ernest Adams and Joris Dormans, in *Game Mechanics: Advanced Game Design* (2012), describe economies as flows of
resources through a few kinds of node, and provide a notation and tool called *Machinations*. Why draw flows? A picture
shows you where something can pile up or run dry.

```mermaid
flowchart LR
    S["Source: a port sells cargo"] --> H["Pool: your hold"]
    H --> C["Converter: another port buys it"]
    C --> M["Pool: your cash"]
    M --> K["Sink: fuel, fees, repairs"]
    M --> S
```

In Breakwater Ledger your cash buys cargo, the cargo becomes more cash elsewhere, and travel drains it again. If the
drains are too small, money grows without limit (**inflation**); if they are too large, your player cannot recover.

## The routes of Breakwater Ledger

The figures use the shipped tables, buy at the starting port and sell at the destination, ignore rough seas and the small
daily variation of prices, and count fuel at the starting port's price, repairs at 3 per point and fees of 8 plus 5 a day.
The best cargo per route is shown.

| Route | Cargo | Gain per lot | Days | Trip costs | Profit with 12 lots | Profit per day |
|---|---|---|---|---|---|---|
| Cinder to Alderbay | tools | 34 | 3 | 104 | 304 | 101 |
| Cinder to Saltreach | tools | 21 | 2 | 72 | 180 | 90 |
| Merewick to Saltreach | grain | 24 | 3 | 86 | 202 | 67 |
| Cinder to Merewick | tools | 32 | 4 | 136 | 248 | 62 |
| Merewick to Alderbay | grain | 14 | 2 | 60 | 108 | 54 |
| Alderbay to Saltreach | timber | 23 | 4 | 124 | 152 | 38 |

Findings:

- Tools from Cinder are the richest trade. It is balanced by capital: 12 lots cost 336 to 372, most of the opening cash.
- You must get back to Cinder. A circuit is what counts, not one leg: Alderbay to Cinder with timber gains 16 a lot.
- Some routes (from Saltreach) lose money: a market with no bad choices has no choices.
- The hold upgrade costs 180 and adds 8 lots. On Cinder to Alderbay that is 272 more a trip, so it repays on the first
  one. A sink that pays back at once is not much of a decision; a price of several hundred would be.

So which sum should you do? Compare profit **per day** when time is the limit, and profit **per credit invested** when
cash is.

## Growth curves

| Shape | Cost of step n | Feel | Risk |
|---|---|---|---|
| Linear | a + bn | predictable | late steps become trivial if income grows faster |
| Quadratic | a + bn squared | gently steeper | |
| Exponential | a times r to the power n | each step is a goal | numbers explode; 1.15 to the power 50 is over 1000 |

Balance is the **ratio** of income to cost over time, not either number alone, so change one and look at both. Plot
"minutes until the next purchase".

In Metro Planner a power plant costs 1500 against 10 for a road, and needs 30 a month of upkeep. Such a large step is a
milestone that the player saves for, and a trap for the careless: the test script that reaches bankruptcy builds 13 of
them.

## Balance methods

Use more than one of these, because each catches mistakes that the others miss.

1. A spreadsheet of every unit, with cost and strength, and a column of strength per cost.
2. **Intransitive** relations (chapter 16) so that no unit is best.
3. Simulation: let the program play thousands of times.
4. Observation: players find the exploit you did not.

## Exploits

A circle of conversions that returns more than it takes is a money machine. The harbour manual's editor rule (no local
selling price above the purchase price) closes the shortest circle. Longer circles are meant to exist, since they are the
game, but must be limited by time: here, the deadline. The first hold button of Lucky Reels, analysed on
the [chapter 4 page](04-choices.md), was an exploit that no single number revealed.

## Chance, money and ethics

This section matters even if your game uses no real money: you should know which designs can hurt people.

A gambling machine's **return to player** is the long-run share of stakes paid back. Its variance says how wild the ride
is: two machines with the same return can feel entirely different. Frequent tiny wins, "near misses" and losses dressed
up with winning sounds can make losing feel like success; research on gambling harm has examined all three.

**Loot boxes**, random rewards bought with money, have drawn regulation: Belgium's gaming commission concluded in 2018
that certain paid loot boxes were illegal gambling. Laws differ and change. A sound rule for a designer: publish the
odds, never aim at children, and never sell what the game has made artificially unpleasant to earn.

## Your next step

Put your own prices and earnings in a small table and ask how many minutes a player waits for the next purchase. Adjust
until the wait feels right to you, then let someone else judge. Chapter 16 takes these ideas onto a map.

## Further reading

- Ernest Adams and Joris Dormans, *Game Mechanics: Advanced Game Design*.
- Ian Schreiber and Brenda Romero, *Game Balance*.
- Natasha Dow Schull, *Addiction by Design* (2012), on machine gambling.

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
