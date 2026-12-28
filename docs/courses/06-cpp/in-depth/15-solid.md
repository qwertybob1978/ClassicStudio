# 15. SOLID and design review: in depth

[Back to the chapter](../15-solid.md)

Welcome! SOLID gives you words for talking about design. Here you can learn where those words come from, what they cost
and when it is wiser to wait.

## Where the names come from

Robert C. Martin assembled these principles around the turn of the century from earlier work; the acronym is credited to
Michael Feathers. The open/closed principle was stated by Bertrand Meyer in 1988, and the substitution principle rests on
Liskov's work.

How do you notice a problem in real code? Look for these signs:

| Principle | A symptom that it is being broken |
|---|---|
| single responsibility | unrelated changes keep touching one class |
| open/closed | every new kind means editing old `switch`es |
| Liskov substitution | callers test which derived class they have |
| interface segregation | implementations with empty or failing functions |
| dependency inversion | logic cannot be tested without hardware |

## Costs

Each principle buys flexibility with indirection: more classes, more virtual calls, more headers. On an 8088 those are not
free, and in any program an abstraction with a single implementation and no test double is often noise. A useful
counterweight is **YAGNI**, "you aren't gonna need it", from Extreme Programming.

## Related measures

**Coupling** (how much one unit knows of another) and **cohesion** (how well a unit's parts belong together) predate
SOLID and are what it tries to improve.

## Reviews

Formal **inspections** in the manner of Michael Fagan (IBM, 1976) assign roles and use checklists; lighter reviews of
small changes are common today. Whatever the form, review small amounts, look for design faults rather than layout, and
record what was found so that the checklist improves.

## Your next step

Review one class of yours against the table of symptoms. Change one thing only if you find a sign you recognise, and be
happy to change nothing if you do not.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
