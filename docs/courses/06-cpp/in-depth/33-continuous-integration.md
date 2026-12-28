# 33. Continuous integration and release: in depth

[Back to the chapter](../33-continuous-integration.md)

Welcome! Letting a computer build and test your work after every change is a great comfort. Here are the words, the
habits behind a trustworthy release and the pipeline of this repository.

## The idea

The term was used by Grady Booch and was made an everyday practice by Extreme Programming: integrate work into the main
line often, and verify each integration with an automated build and tests.

## Integration, delivery, deployment

These three sound alike and are often mixed up. The difference is how far the machine goes on its own.

| Term | Meaning |
|---|---|
| continuous integration | every change is built and tested |
| continuous delivery | every good build could be released |
| continuous deployment | every good build is released automatically |

## Reproducible builds

The same sources should give the same program. Pin tool versions, start from a clean tree, avoid embedding the time of
day and the build folder's path, and record what was used. Byte-identical output is a stricter goal that some toolchains
make hard.

## Version numbers

In **semantic versioning**, `MAJOR.MINOR.PATCH`: the major number changes for incompatible changes, the minor for new
compatible features, the patch for repairs. For a game, saved-file compatibility is what users notice.

## Checksums

Publish a SHA-256 checksum with each release file, so that a user can detect a damaged or altered download. This
repository's installer script writes one (`build-installer.ps1`). A checksum beside the file does not prove who made it;
that needs a signature.

## The pipeline in this repository

The files are [`.gitlab-ci.yml`](../../../../.gitlab-ci.yml), `scripts/ci` and [docs/ci.md](../../../ci.md). It has not
yet run on a GitLab server, so treat it as a design.

```mermaid
flowchart LR
    A[preflight] --> B[unit, cpp, ide]
    B --> C[installer]
    C --> D[report]
```

## Your next step

Make your one build command run from a fresh copy of your project. If it works there, you are ready for any pipeline.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
