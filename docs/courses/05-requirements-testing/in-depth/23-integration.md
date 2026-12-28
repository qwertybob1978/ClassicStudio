# 23. Integration testing: in depth

[Back to the chapter](../23-integration.md) | [Course index](../README.md)

Welcome. "It worked on my side" is how many integration faults begin. This page shows you where two good parts can
still disagree, and how to make that disagreement visible early.

## Strategies

The order of joining decides how easy a failure is to find, so it is worth choosing on purpose.

| Strategy | How | Trade-off |
|---|---|---|
| Big bang | join everything, then test | no scaffolding; failures hard to locate |
| Top-down | start with the top, stub what is below | early view of the whole; many stubs |
| Bottom-up | start with low parts, use drivers | solid base; the whole appears late |
| Sandwich | from both ends | more coordination |
| Thread or walking skeleton | one thin path through all layers first | early proof that the parts connect |

A **driver** calls the part under test; a **stub** is called by it. "Walking skeleton" is Alistair Cockburn's term.
Continuous integration makes the big bang unnecessary: integrate small changes often.

## Kinds of interface fault

Use this as a checklist when two parts meet. Each item is an assumption that one side holds silently.

Wrong units (Mars Climate Orbiter), wrong order of calls, different assumptions about who frees memory, different
structure layouts, byte order, character sets and line endings, limits known to one side only, and error codes ignored.

## Contract tests

When the two sides are built separately, write the agreement down as tests that **both** run: the producer proves it
produces what is described, the consumer that it accepts it. Consumer-driven contracts (tools such as Pact) are common
for web services; for two C files a shared header plus a test like the chapter's level test plays the role.

The level test checks each row length **before** reading the characters. Note that after a failure it still loops over
the row until the terminator, which is safe only because the rows are C strings; with fixed arrays without a terminator
it would not be. Tests of bad data must themselves survive bad data.

## File formats

For R8 the interface is time as well as code: a file saved by one version must be read by the next.

| Test | Finds |
|---|---|
| Round trip: save, clear, load, compare | asymmetry of writer and reader |
| Golden file: load a file kept from an older version | broken compatibility |
| Damaged file: truncated, wrong header, huge numbers | crashes and overflows |
| Cross-platform: save on one target, load on another | byte order, line ends, number format |

A round trip alone cannot find a fault that writer and reader share. Keep golden files in version control. Note that the
68000 machines are big-endian and the PC little-endian: binary formats must fix an order and convert.

## Protocols

For a serial link, test the good path and then the channel's bad habits: lost bytes, repeated blocks, a changed bit, a
silent partner. A fake channel that corrupts on purpose, with a fixed seed, finds these quickly; an emulator with a
simulated null modem, as `RetroLinkEmulatorTests` uses, checks the real programs; real hardware checks timing.

```mermaid
sequenceDiagram
  participant Sender
  participant Receiver
  Sender->>Receiver: block 1 with checksum
  Receiver-->>Sender: acknowledge 1
  Sender->>Receiver: block 2 damaged
  Receiver-->>Sender: reject 2
  Sender->>Receiver: block 2 again
  Receiver-->>Sender: acknowledge 2
```

The diagram shows a generic block protocol with one damaged block; it is an illustration, not the RetroLink protocol.

A plain sum of bytes misses swapped bytes; a **CRC** detects many more kinds of damage. Neither protects against a
deliberate change.

## Further reading

- Alistair Cockburn, *Crystal Clear*, on the walking skeleton.
- Gregor Hohpe and Bobby Woolf, *Enterprise Integration Patterns*.
- The repository's `docs/serial-agent-protocol.md` as an example of a written protocol.

## Your next step

Pick one file that your program saves, keep a copy, and load that old copy after your next change. You have made your
first compatibility test.

[Previous in depth](22-test-doubles.md) | [Back to the chapter](../23-integration.md) | [Course index](../README.md) | [Next in depth](24-system-testing.md)

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
