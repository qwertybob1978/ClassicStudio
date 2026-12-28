# 11. Composition: in depth

[Back to the chapter](../11-composition.md) | Reference material for advanced readers.

## Composition and delegation

*Design Patterns* by Gamma, Helm, Johnson and Vlissides (1994) advises preferring object composition to class
inheritance. Composition binds to a part's public interface only, can be changed at run time and does not expose
protected details. Its cost is forwarding functions.

## The Composite pattern

One of the patterns in that book: **component** (the common interface), **leaf** (no children) and **composite** (holds
components). Design choices recur:

| Question | Options |
|---|---|
| Where are `add` and `remove`? | in the composite only (type safe) or in the component (uniform) |
| Who owns the children? | the composite, usually |
| Parent links? | needed to remove or to forbid cycles |
| Child storage | array (locality, fixed limit) or linked list (no limit) |

## Intrusive lists

Storing the `next` pointer **inside** each item needs no separate node and no allocation when inserting. An item can
then be in only one such list at a time, which suits ownership: one owner, one list. PanelsPP's widgets form such a list.

## Aggregation in UML

The distinction between a filled diamond (composition) and an empty one (aggregation) is about **lifetime**. UML gives
aggregation a weak meaning, and many writers simply draw an association instead; what matters is that the reader learns
who deletes.

## Deep structures

Recursive traversal uses one stack frame per level. With stacks of a few kilobytes, a deeply nested tree can overflow.
Limit the depth, or keep an explicit stack of nodes to visit.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
