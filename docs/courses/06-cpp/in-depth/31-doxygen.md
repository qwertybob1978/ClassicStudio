# 31. Doxygen: in depth

[Back to the chapter](../31-doxygen.md)

Welcome! Doxygen turns the comments you already write into pages that others can read. Here are the commands and
settings you are most likely to need.

## The tool

Doxygen, by Dimitri van Heesch, first appeared in 1997. It reads C, C++ and several other languages and writes HTML, LaTeX
and XML among others. Diagrams of classes and calls need Graphviz.

## Common commands

You need only a few of these to get far, so start with `\brief`, `\param` and `\return`.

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

Why look at these? The default file is very long, and these are the lines that change what you get.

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

## Your next step

Document one header, run Doxygen and read the page as a newcomer would. Whatever you still wanted to know is your next
comment.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
