# In depth: project layout and the asset pipeline

[Back to chapter 19](../19-project-layout.md) | [Course index](../README.md)

Welcome. A tidy project is a gift to your future self. This page explains why the content of a game is kept apart from
its code, and what happens on the way from an editor to a program. It is extra, and worth reading when your project
starts to grow.

## The idea: one source of truth

A game project mixes two kinds of work with different rhythms. Code changes by editing text; content (pictures, maps,
numbers, words) changes by looking at it. Why keep them apart? Each then gets the right tool, and you can change a level
without touching the program's code. The price is a **pipeline**: a step that turns content into something the program
can use.

```mermaid
flowchart LR
    E["Editor"] --> A["Asset file under assets"]
    A --> X["Exporter"]
    X --> H["Generated header in src"]
    H --> C["Compiler"]
    S["Hand-written code"] --> C
    C --> P["Program in build"]
```

Two streams meet in your compiler: the code that you write by hand, and your content, which is first turned into
headers.

## Folders

| Folder | Contents | Edited by | In version control |
|---|---|---|---|
| `src/` | code and generated headers | people; the exporters | yes (see below) |
| `assets/<kind>/` | levels, sprites, data, sound and so on | the editors | yes |
| `docs/` | design and manual | people | yes |
| `build/` | objects, programs, disk images | the build | no |

You may wonder whether generated files belong in version control. It is a real trade-off. Committing them lets someone
build without the exporters and shows content changes in a diff; it also allows the two to disagree. Whichever you
choose, never edit a generated file, and let a test regenerate and compare.

## Formats in the repository

| Extension | Holds | Example |
|---|---|---|
| `.cmdata` | typed tables | `ledge.cmdata`, `reels.cmdata` |
| `.cmlevel` | tile maps with objects | `maze.cmlevel` |
| `.cmsprites` | pictures and animation frames | `maze.cmsprites` |
| `.cmrules` | card and board rule packs | `flip.cmrules` |
| `.cmhex` | strategy maps and scenarios | `watershed.cmhex` |
| `.cmscene` | rooms, hotspots, topics | `hcm_rooms.cmscene` |
| `.cmsound` | tunes and effects | `race.cmsound` |
| `.cmtrack`, `.cmmesh` | race tracks, 3D models | `race.cmtrack` |
| `.cmtest` | scripted play with assertions | `assets/tests` |

They are JSON text. Why? It is a deliberate choice: a text format can be compared and merged, inspected with any editor,
and given a version number so that a newer file is reported as such rather than misread.

## Why export to C instead of loading files

Both ways work. The table helps you choose for your machine.

| Compile the content in | Load it at run time |
|---|---|
| no file code, no errors at run time | change content without rebuilding |
| one program file to copy | smaller program, content fetched when needed |
| the compiler checks sizes | needs checking code and error messages |
| memory holds everything at once | memory can be reused |

For small games on 8-bit and 16-bit machines compiling in is usually right. Mars Conquest still has to care about size:
it stores its terrain run-length encoded and unpacks it per mission.

**Run-length encoding** stores "how many, of what" instead of each cell. A row `~~~~~~~~....` becomes
(8, water)(4, grass). It wins on large even areas and loses on noise.

## Determinism

The editor contract asks that the same document produce byte-identical output on every machine. This matters to you
because it makes builds reproducible, keeps version history quiet and allows golden-text tests of exporters. It excludes
time stamps, random order of dictionary entries and floating point rounding in exporters.

## Licence headers

Generated C files get the project's licence header again after each regeneration; data files have none and are covered by
`LICENSE-NOTICE.md`. See [the user manual](../../../userManual.md#licence-header-and-notice).

## Your next step

Open one asset file in a text editor, change one number, export and build. Then check what changed in the generated
header. Once you have followed the path yourself, it is no longer mysterious. Chapter 20 turns to the pictures that
travel along it.

## Further reading

- Jason Gregory, *Game Engine Architecture*, on resource pipelines.
- Robert Nystrom, *Game Programming Patterns*, on data locality and type objects.
- [Editor contract](../../../editor-specs.md) and [developer manual](../../../developerManual.md) of this repository.

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
