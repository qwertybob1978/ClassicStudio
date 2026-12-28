# 30. Release, support and maintenance: in depth

[Back to the chapter](../30-release.md) | [Course index](../README.md)

A release is a promise that a particular set of bytes does a particular thing, and that someone will answer for it. This
page covers versioning, release content, distribution, maintenance and end of life.

## Semantic versioning

**Semantic Versioning 2.0.0** (semver.org) writes `MAJOR.MINOR.PATCH`: MAJOR for incompatible changes to the public
interface, MINOR for compatible additions, PATCH for compatible fixes. Versions before 1.0.0 may change at will. A
pre-release suffix sorts before the release:

`1.0.0-alpha < 1.0.0-alpha.1 < 1.0.0-beta.2 < 1.0.0-beta.11 < 1.0.0-rc.1 < 1.0.0`

For an application, decide what the "public interface" is: often the **file format** and command line. If version 1.1
saves sheets with `MEDIAN` that 1.0 cannot evaluate, say so in the change list: old programs will show an unknown name.
Other schemes use dates (*calendar versioning*).

## What goes in a release

Built files; checksums; version visible inside the program; change list written for users (added, changed, fixed,
removed, known faults, as in the *Keep a Changelog* convention); manual of the same version; licence and the notices of
third-party parts; how to report faults; and the tag from which it was built.

```mermaid
flowchart TB
  tag[Tag the commit] --> build[Build from the tag]
  build --> test[Test the built files]
  test --> publish[Publish with checksums]
  publish --> watch[Watch for reports]
  watch --> patch[Patch release if needed]
  patch --> tag
```

The diagram shows that the files tested are the files published, and that a patch goes round the same path.

Test the **package**, not only the build folder: install on a clean machine, run, uninstall. This repository has a script
that does this in Windows Sandbox (`scripts/ci/sandbox-test.ps1`). Missing run-time libraries show only on a clean
machine.

## Releasing for old computers

Disk images must match drive and capacity; names follow 8.3 rules on DOS; line endings and character sets differ; a
floppy should be verified after writing and tried in a second drive. Never include ROMs or vendor system files that you
have no right to distribute.

## Maintenance

E. Burton Swanson (1976) distinguished kinds of maintenance; today's usual four, as in ISO/IEC/IEEE 14764, are
**corrective**, **adaptive** (new environments), **perfective** (improvements) and **preventive**. Meir Lehman's **laws
of software evolution** observe that a system in real use must keep changing to stay useful, and grows more complex
unless effort is spent against it.

Plan **branches** for support: a fix for version 1 may need to be applied to the main line too. Each extra supported
version multiplies testing.

Keep what is needed to rebuild: source tag, exact compiler versions, build scripts. A tag alone does not preserve the
compiler.

## Law and duty

In the European Union, the **Cyber Resilience Act** (Regulation (EU) 2024/2847) places duties on those who place
products with digital elements on the market: reporting of actively exploited vulnerabilities and severe incidents from
11 September 2026, and the main obligations from 11 December 2027. There are exclusions, for example for much open-source
software developed outside commercial activity. This is a pointer, not legal advice.

## End of life

Say in advance how long a version is supported. When support ends, state the last version, keep it available if you can,
and document file formats so that users can take their data elsewhere. A rollback path (the previous release, and files
it can still read) is worth testing before it is needed.

## Further reading

- [semver.org](https://semver.org) and [keepachangelog.com](https://keepachangelog.com).
- Michael Nygard, *Release It!*
- Meir Lehman's papers on software evolution.

[Previous in depth](29-test-reporting.md) | [Back to the chapter](../30-release.md) | [Course index](../README.md) | [Next in depth](31-final.md)

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
