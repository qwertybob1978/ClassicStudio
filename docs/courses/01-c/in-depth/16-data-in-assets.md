# 16. Data in assets, not in code: in depth

[Back to the chapter](../16-data-in-assets.md)

Welcome! Putting levels and rules in files lets you shape your game without touching its code. Here you can read about
the choices behind that idea, including how old games squeezed their data.

## Data-driven design

When levels, prices and speeds are data, a designer can change them without touching logic, and tools can edit them
safely. In this project the editors write asset files under `assets/`, and the build converts them into C headers (the
[developer manual](../../../developerManual.md) describes the formats).

```mermaid
flowchart LR
    A[editor] --> B[asset file]
    B --> C[build step]
    C --> D[C header]
    D --> E[program]
```

## Build time or run time

Which should you choose? It depends on who changes the data and when, so compare the two:

| | compiled into the program | loaded from a file |
|---|---|---|
| failure | found at build time | must be handled at run time |
| memory | part of the program | only what is in use |
| change | needs a rebuild | edit the file |

Whichever is chosen, **validate**: a build step can reject a map without a start point, and a loader must check every
count and index before use. A generated header is not to be edited by hand, since the next build replaces it.

## Endianness and padding, again

A binary asset shared between an x86 and a 68000 build must define its byte order, and must be read field by field, not
by overlaying a structure.

## Compression used in old games

**Run-length encoding** replaces a run of equal bytes by a count and a value, and suits flat graphics and sparse maps:

```text
AAAAAAABBB  ->  7 A 3 B
```

It can make noisy data *larger*, so formats include a way to store literal runs. The **LZ** family replaces a repeated
sequence by a reference to an earlier occurrence; it compresses better and needs a window of previous output while
decoding. Decompression cost matters on a slow processor, since loading happens while the player waits.

See [file formats](../../../retro-reference/file-formats.md) and
[game techniques](../../../retro-reference/game-techniques.md).

## Your next step

Write a few lines of run-length encoding for one of your maps and compare the sizes. Then try it on random bytes, and
see why the warning above is there.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
