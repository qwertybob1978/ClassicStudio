# In depth: release and licences

[Back to chapter 29](../29-release.md) | [Course index](../README.md)

Welcome. Sharing your game is a proud moment, and a little preparation keeps it a happy one. This page covers versions,
a release checklist, licences and care after release. It is not legal advice, and it is not needed to finish the course.

## Version numbers

A version number matters because it tells you which program a tester was running when it failed. **Semantic versioning**
(`major.minor.patch`) was designed for libraries, but the habit of raising the last figure for a repair and the middle
one for new features serves games well. Show the version on the title screen, and tag the source so that you can rebuild
it.

## A release checklist

```mermaid
flowchart TD
    F["Freeze features"] --> B["Clean build from the tagged source"]
    B --> T["Run all test scripts"]
    T --> I["Make the disk image or archive"]
    I --> C["Try it on a clean setup"]
    C --> P["Publish with notes and checksum"]
```

Follow these steps in order, and do not skip the last trial: test the very file that you will give out.

| Item | Contents |
|---|---|
| read-me | what it is, machine needed, how to start, keys, known faults, contact |
| licence | the full text, not only its name |
| credits | everyone whose work is in it, with licences |
| checksum | lets people check the download |

## Media and images

| Machine | Usual container |
|---|---|
| MS-DOS | a folder, ZIP, or floppy image; names of 8 + 3 characters |
| Commodore 64 | `.d64` disk or `.crt` cartridge image |
| Amiga | `.adf` floppy image |
| Macintosh | disk image; files carry type and creator codes |

Never include system ROMs or a vendor's operating system files in your release.

## What copyright covers

Knowing this protects both your work and other people's.

Broadly, in many countries the **idea** of a game and its rules are not protected, while its **expression** is: art,
music, text, code, and the particular look. The line is not sharp. In *Tetris Holding v. Xio Interactive* (United States,
2012), a court found that a clone which copied the appearance closely infringed, although rules alone are not protected.
**Names** and logos may be **trademarks**, and patents can exist too. The repository's
[list of names to avoid](../../../retro-reference/games-and-rules.md#names-and-rights) shows the practical habit: maze
chase, not the famous name.

## Free and open licences

A licence tells others what they may do, so choose one on purpose.

| Licence | For | Main condition |
|---|---|---|
| MIT, BSD | code | keep the notice |
| Apache 2.0 | code | notice, patent grant |
| GPL v3 | code | give the source, under the same licence, to those you give the program |
| CC0 | art, music, text | none (dedication to the public domain where possible) |
| CC BY | art, music, text | credit the author |
| CC BY-NC | art, music, text | credit; non-commercial use only |

Projects created by the IDE carry a GPLv3 notice. If you distribute a program built from such code, the GPL asks you to
make the corresponding source available on its terms. Read the licence; when money or an employer is involved, take
advice. Check also the licences of your compiler's run-time libraries and of anything you link.

## Age ratings and players' data

Commercial release on stores and consoles can require age ratings (PEGI in much of Europe, ESRB in North America). A game
that collects data about players falls under privacy law such as the European GDPR. A small offline game that collects
nothing avoids the second entirely.

## After release

Give your players one way to report faults, and ask for the version, the machine and the steps. Keep the released files
and their source together. If saved games exist, a new version should read old ones or say clearly that it cannot.

## Your next step

Write a five-line read-me for your game today, even if it is not finished. It will show you what is still missing.
Chapter 30 looks ahead to larger engines.

## Further reading

- [choosealicense.com](https://choosealicense.com) and [creativecommons.org](https://creativecommons.org).
- [The GNU General Public License, version 3](https://www.gnu.org/licenses/gpl-3.0.html).
- [semver.org](https://semver.org).

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
