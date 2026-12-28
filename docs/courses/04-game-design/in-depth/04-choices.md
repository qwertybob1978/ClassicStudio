# In depth: meaningful choices, risk and reward

[Back to chapter 4](../04-choices.md) | [Course index](../README.md)

Welcome. Choices are where your player stops watching and starts playing, so they reward a closer look. You will see
some real sums, including one mistake that this repository made and repaired. One friendly warning: this page answers
some of the chapter's design questions, so have a go at those first.

## Interesting decisions

The designer Sid Meier is widely credited with the saying that a game is a series of interesting decisions; he referred
back to it in a lecture of that title at the Game Developers Conference in 2012. The wording varies between sources. The
idea is usually unpacked as follows: a decision is interesting when no option is obviously right, you can reason about
it, you feel the consequences, and different sensible players may choose differently. You can use the table below to
test each choice in your game.

| Kind of choice | Test | Failure |
|---|---|---|
| Blind | no information | it is a lottery |
| Obvious | one option dominates | it is a chore |
| Calculable | one right answer after sums | interesting once, then a chore |
| Trade-off | two goods that cannot both be had | the desired kind |
| Risk | a sure small gain against an unsure large one | the desired kind |
| Expression | no better option, only taste | fine, if it shows later |

## Dominant strategies and expected value

Why learn these two terms? They let you find a broken choice with pencil and paper, before a player finds it for you. In
game theory a strategy **dominates** another when it is at least as good in every situation and better in some. A
dominated option is dead weight: experienced players never pick it. When chance is involved, the usual yardstick is the
**expected value**, the average result over many repetitions: the sum of each result times its probability.

Expected value is not the whole story. People dislike losses more strongly than they like equal gains, a finding of
Daniel Kahneman and Amos Tversky's prospect theory (1979), and a player who is one hand from the goal may rightly prefer
the safer option even if its average is lower.

## Worked example: standing on 12

Let us check one close decision properly. Twenty-One Table follows the usual rules of Twenty-One: the dealer draws to 17
and stands. The figures below were computed for this page with a short program that assumes an endless deck (so no card
counting), and knows that the dealer does not hold a natural, because in this game a natural ends the hand at once.
Results are per unit staked.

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

This example is a warning, taken from the history of this game. Mistakes like it are normal, and you learn a lot by
seeing how one was found. The reels in
[reels.cmdata](../../../../src/ClassicMacIde.Core/Platforms/Source/Games/reels.cmdata) have 16 stops each, so there are
4096 equally likely lines. An early version added up the pay table over all of them, found a return of 92.4 %, and had
an automatic test to keep the figure between 85 and 98 %.

The test did not include the **hold** buttons. In that version any reels could be held after any spin (though not twice
in a row), and the bet could be changed before the held spin. A cherry on the left reel paid 2 by itself, so holding it
gave a spin that could not lose, with an expected pay of 2.625 per credit. A player who bet 1 on free spins and the
maximum on good holds received about 2.2 times the money staked, and reached the target in 972 of 1000 simulated
sessions. The statement that no choice made the player a winner was simply false.

The repair changed both the rules and the pays:

| Rule now | What it prevents |
|---|---|
| hold only after a spin that paid nothing | collecting a winning line a second time |
| one reel only | keeping a good pair while the third reel turns |
| the held spin costs the bet of the spin before | raising the stake only when the odds are good |
| never twice in a row (as before) | keeping one symbol for ever |

With the present table the return is 88.3 % for a player who never holds and 92.4 % with the best possible holding. The
second figure is computed, not sampled: a free spin and the held spin that may follow share one bet, so the best return
*r* is found by holding exactly when the expected pay of the best reel exceeds *r*, and repeating the calculation until
*r* no longer changes. The test now does this.

The general lessons are these:

1. Test the game **with** all its decisions, not only its random part.
2. A choice made after seeing a result, followed by a free choice of stake, is very powerful.
3. There are other repairs, such as offering the hold only now and then, which real gambling machines often do. Try one
   in the Data editor and the engine as an exercise, and compute the new return.

## Risk curves

```mermaid
flowchart TD
    S["Current state"] --> A["Safe option: small, certain gain"]
    S --> B["Risky option"]
    B -->|success| C["Large gain"]
    B -->|failure| D["Loss"]
```

This fork appears in game after game. Three numbers decide whether yours is a real one: the chance of success, the size
of the gain and the size of the loss. Set them so that the averages are close, and let the player's situation (lives
left, distance to the goal) decide which is wise. In Orbit Pinball, nudging is such a fork: it can save the ball, and
four nudges in a row tilt the table.

## Your next step

Pick one choice in your game and write down what each option gains, what it can lose and how likely each is. If one
option always wins the sum, change a number and try again. It is satisfying work, and chapter 5 shows you how to make
the result visible.

## Further reading

- Edward O. Thorp, *Beat the Dealer*.
- Daniel Kahneman, *Thinking, Fast and Slow* (2011).
- Ian Schreiber and Brenda Romero, *Game Balance* (2021).

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
