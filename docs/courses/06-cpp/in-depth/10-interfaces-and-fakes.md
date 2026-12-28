# 10. Interfaces and fakes: in depth

[Back to the chapter](../10-interfaces-and-fakes.md) | Reference material for advanced readers.

## Interfaces in C++

C++ has no `interface` keyword; a class with only pure virtual functions serves. Give it either a public virtual
destructor (if objects are deleted through it) or a **protected, non-virtual** destructor (if they never are), so that the
mistake cannot compile.

## Kinds of test double

The terms are those popularized by Gerard Meszaros in *xUnit Test Patterns*:

| Double | Purpose |
|---|---|
| dummy | fills a parameter and is never used |
| stub | returns prepared answers |
| spy | a stub that records what happened |
| mock | knows in advance what calls to expect and fails otherwise |
| fake | a working but simplified implementation |

By this scheme PanelsPP's `FakeBackend` is a fake that also records (locks, changes), so it has something of a spy.
Martin Fowler's essay "Mocks Aren't Stubs" contrasts testing **state** (what happened to the result) with testing
**interaction** (which calls were made). State tests survive refactoring better.

## Dependency inversion

```mermaid
flowchart LR
    R[rules] --> I[interface]
    H[hardware code] -->|implements| I
```

The rules own the interface and state it in their own terms; the hardware code adapts to it. The arrow of the source
dependency then runs from detail to policy.

## Other seams

An interface with virtual calls is one "seam" at which behaviour can be replaced. Others are **templates** (a type
parameter is the clock; no virtual call, but the code moves to a header) and **link-time substitution** (another `.cpp`
file defines the same functions, as C programs do).

## Time and numbers that wrap

With unsigned arithmetic `now - then` gives the elapsed time correctly even after the counter has wrapped, as long as the
true interval is shorter than one full period. A 32-bit millisecond counter wraps after about 49.7 days. Compare
*differences*, never absolute times.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
