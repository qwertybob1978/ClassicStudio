# 25. User stories and acceptance tests: in depth

[Back to the chapter](../25-user-stories.md)

Welcome! A good story is short, and much of its value lies in the talk around it. This page gives you more ways to write
stories and to cut large ones down to size.

## Card, conversation, confirmation

Ron Jeffries described a story as three things: the **card** (a short reminder), the **conversation** (in which details
are settled) and the **confirmation** (the acceptance tests). The written card is deliberately incomplete.

## INVEST

Why use a checklist? It takes a minute and catches stories that would later be hard to finish.

Bill Wake's checklist: **I**ndependent, **N**egotiable, **V**aluable, **E**stimable, **S**mall, **T**estable.

## Examples as specification

The "given, when, then" form is associated with behaviour-driven development. Good examples use concrete values, cover
the edges (no marks yet, a mark out of range) and avoid describing the screen's layout.

## Splitting large stories

A story that is too big hides risk. When you meet one, try these ways of cutting it:

| Split by | Example |
|---|---|
| steps of a task | enter a mark; correct a mark |
| data | whole numbers first, decimals later |
| rules | the plain average first, weighted later |
| quality | works first, then fast enough on an 8088 |

Do not split by technical layer: "the file format" delivers nothing a user can try.

## Estimating

Teams often estimate **relative** size rather than hours, and learn from what they actually finish (their velocity).
Estimates are not promises; the planning game manages scope, not the speed of typing.

See [course 5](../../05-requirements-testing/09-user-stories.md) for requirements in general.

## Your next step

Take your biggest story and split it in one of these ways. Then pick the first piece and enjoy finishing it.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
