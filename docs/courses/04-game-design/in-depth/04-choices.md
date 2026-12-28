# In depth: meaningful choices, risk and reward

[Back to chapter 4](../04-choices.md) | [Course index](../README.md)

*Background and reference for advanced readers. Nothing on this page is needed to finish the course. It contains
answers to some of the design questions of the chapter, so try those first.*

## Interesting decisions

The designer Sid Meier is widely credited with the saying that a game is a series of interesting decisions; he referred
back to it in a lecture of that title at the Game Developers Conference in 2012. The wording varies between sources. The
idea is usually unpacked as follows: a decision is interesting when no option is obviously right, the player can reason
about it, the consequences are felt, and different sensible players may choose differently.

| Kind of choice | Test | Failure |
|---|---|---|
| Blind | no information | it is a lottery |
| Obvious | one option dominates | it is a chore |
| Calculable | one right answer after sums | interesting once, then a chore |
| Trade-off | two goods that cannot both be had | the desired kind |
| Risk | a sure small gain against an unsure large one | the desired kind |
| Expression | no better option, only taste | fine, if it shows later |

## Dominant strategies and expected value

In game theory a strategy **dominates** another when it is at least as good in every situation and better in some. A
dominated option is dead weight: experienced players never pick it. When chance is involved, the usual yardstick is the
**expected value**, the average result over many repetitions: the sum of each result times its probability.

Expected value is not the whole story. People dislike losses more strongly than they like equal gains, a finding of
Daniel Kahneman and Amos Tversky's prospect theory (1979), and a player who is one hand from the goal may rightly prefer
the safer option even if its average is lower.

## Worked example: standing on 12

Twenty-One Table follows the usual rules of Twenty-One: the dealer draws to 17 and stands. The figures below were
computed for this page with a short program that assumes an endless deck (so no card counting), and knows that the
dealer does not hold a natural, because in this game a natural ends the hand at once. Results are per unit staked.

| Dealer shows | Dealer goes bust | Stand on 12 | Hit on 12 |
|---|---|---|---|
| 2 | 35 % | -0.29 | -0.25 |
| 3 | 37 % | -0.25 | -0.23 |
| 4 | 39 % | -0.21 | -0.21 |
| 5 | 42 % | -0.17 | -0.19 |
| 6 | 42 % | -0.15 | -0.17 |
| 7 | 26 % | -0.48 | -0.21 |
| 10 | 23 % | -0.54 | -0.38 |
| ace | 17 % | -0.67 | -0.35 |

Against a 4, 5 or 6, standing is better or equal; against everything else, hitting is. The differences at the low cards
are tiny, while those from 7 upwards are large. This is a model of good decision design: one rule of thumb gets a
beginner most of the way, and the close calls remain for those who care. The mathematics of the game was worked out in
the 1950s by Roger Baldwin and colleagues, and popularized with card counting in Edward Thorp's *Beat the Dealer* (1962).

## Worked example: the hold button of Lucky Reels

This example is a warning. The reels in [reels.cmdata](../../../../src/ClassicMacIde.Core/Platforms/Source/Games/reels.cmdata)
have 16 stops each, so there are 4096 equally likely lines. Adding up the pay table over all of them gives a return of
92.4 % without holding, which agrees with the manual and with the test that keeps it between 85 and 98 %.

The test does not include the **hold** buttons. A cherry on the left reel pays 2 by itself. If it is showing and you
hold that reel, the next spin cannot lose:

| Result of a held left cherry | Probability | Pays per credit |
|---|---|---|
| cherry only | 12 of 16 | 2 |
| two cherries | 3 of 16 | 4 |
| three cherries | 1 of 16 | 6 |
| expected | | **2.625** |

The bet may also be changed between spins. So the player bets 1 on free spins and the maximum when a good hold is
available. A simulation that compiled the real engine and played this way (choosing the best hold each time) returned
about 2.2 times the money staked over 200,000 spins, and reached the target in 972 of 1000 sessions. The limit "not
twice in a row" slows the method down but does not stop it.

So, in the game as it stands, the choice to hold is strongly **dominant**, and the statement that no choice makes you a
winner in the long run holds only for a player who never holds. The lessons are general:

1. Test the game **with** all its decisions, not only its random part.
2. A choice that is made after seeing the result, followed by a free choice of stake, is very powerful. Real gambling
   machines with holds are designed around this, typically by offering the hold only at random.
3. Possible repairs: offer the hold only now and then; fix the bet at its old value on a held spin; do not let a held
   symbol pay alone; or lower the pays until the best strategy returns less than 100 %.

Try repairing it in the Data editor and the engine as an exercise, and compute the new return.

## Risk curves

```mermaid
flowchart TD
    S["Current state"] --> A["Safe option: small, certain gain"]
    S --> B["Risky option"]
    B -->|success| C["Large gain"]
    B -->|failure| D["Loss"]
```

The diagram shows the usual fork. Three numbers decide whether it is a real one: the chance of success, the size of the
gain and the size of the loss. Set them so that the averages are close, and let the player's situation (lives left,
distance to the goal) decide which is wise. In Orbit Pinball, nudging is such a fork: it can save the ball, and four
nudges in a row tilt the table.

## Further reading

- Edward O. Thorp, *Beat the Dealer*.
- Daniel Kahneman, *Thinking, Fast and Slow* (2011).
- Ian Schreiber and Brenda Romero, *Game Balance* (2021).

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
