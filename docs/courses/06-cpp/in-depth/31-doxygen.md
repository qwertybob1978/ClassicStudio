# 31. Doxygen: in depth

[Back to the chapter](../31-doxygen.md) | Reference material for advanced readers.

## The tool

Doxygen, by Dimitri van Heesch, first appeared in 1997. It reads C, C++ and several other languages and writes HTML, LaTeX
and XML among others. Diagrams of classes and calls need Graphviz.

## Common commands

| Command | Use |
|---|---|
| `\brief` | one-line summary |
| `\param name` | describe a parameter |
| `\return` | describe the result |
| `\note`, `\warning` | things to watch |
| `\file` | document a file (needed before its global functions appear) |
| `\mainpage` | the front page |

`@` may be used instead of `\`.

## Settings that matter

| Setting | Effect |
|---|---|
| `INPUT` | what to read |
| `RECURSIVE` | include subfolders |
| `EXTRACT_ALL` | document undocumented things too (which also silences their warnings) |
| `WARN_IF_UNDOCUMENTED` | report what lacks a comment |
| `WARN_AS_ERROR` | fail the run on a warning |

Note the interaction: with `EXTRACT_ALL = YES` you will not be told what is undocumented. Use it to browse, and switch it
off to enforce documentation.

## What generated documentation cannot do

It describes interfaces one by one. The reasons for the design, how the parts work together and how to begin need prose
written by a person.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
