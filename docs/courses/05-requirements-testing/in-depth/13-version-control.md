# 13. Version control, review and coding standards: in depth

[Back to the chapter](../13-version-control.md) | [Course index](../README.md)

Welcome. Git can feel like a box of magic words. Once you see what it stores, most commands start to make sense. This
page takes you from there to merging, review and coding standards.

## A short history

Each system solved a pain of the one before, which explains many habits you still meet.

| Around | System | Idea |
|---|---|---|
| 1970s | SCCS (Marc Rochkind, Bell Labs) | stored changes per file |
| 1982 | RCS (Walter Tichy) | per-file history with locking |
| 1986 onwards | CVS (begun by Dick Grune) | many files, concurrent editing, central server |
| 2000 onwards | Subversion (CollabNet) | atomic commits, directories versioned |
| 2005 | Git (Linus Torvalds), Mercurial (Olivia Mackall) | distributed: every clone holds the history |

Git was written when the Linux kernel project lost the free use of the BitKeeper system.

## How Git stores things

Git keeps four kinds of **object**, each named by a hash of its content (SHA-1 traditionally; a SHA-256 format exists):
a **blob** (file content), a **tree** (a directory: names pointing to blobs and trees), a **commit** (a tree, parent
commits, author, date, message) and an annotated **tag**.

```mermaid
flowchart RL
  branch[Branch main] --> c3[Commit 3]
  c3 --> c2[Commit 2]
  c2 --> c1[Commit 1]
  c3 --> tree[Tree]
  tree --> blob[File content]
```

The diagram shows that a branch is only a name pointing at a commit, each commit points at its parent, and a commit
points at a tree of file contents.

So a commit is a **snapshot**, not a difference (differences are computed when you ask, although storage is compressed
with deltas). A branch is cheap because it is a movable pointer.

## Merge and rebase

Given your branch and a main branch that has moved on:

- **Merge** creates a commit with two parents. History shows what really happened.
- **Rebase** replays your commits on top of the new main, creating **new** commits. History is straight.

Do not rebase commits that others already build on. A **three-way merge** compares both sides with their common
ancestor; a conflict arises where both changed the same place. A merge without conflicts can still be wrong: one side
renames a function, the other adds a call to the old name. Only building and testing the result shows that.

Branching strategies differ mainly in how long branches live. **Trunk-based development** integrates at least daily;
long-lived models such as *git-flow* (Vincent Driessen, 2010) suit products with several released versions. The longer
a branch lives, the harder its merge.

## Good commits

One purpose, builds, passes the tests. A common message shape: a summary line of about 50 characters, an empty line,
then why the change was needed and what else a reader must know.

`git bisect` shows why this pays: it searches history by halving. Among 1000 commits it needs about 10 test runs to
find the one that introduced a failure, provided each commit builds.

```text
git bisect start
git bisect bad HEAD
git bisect good v1.0
git bisect run ./check.sh
```

Here `check.sh` stands for a script of your own that returns 0 for a good version and 1 for a bad one.

## Review

Research on reviews at companies (for example Bacchelli and Bird at Microsoft, 2013) found that besides finding
defects, review spreads knowledge and improves code, and that understanding the change is the main difficulty. So:

- keep changes small; long reviews degrade into skimming;
- describe intent in the request;
- let tools handle format and simple mistakes;
- comment on the code, not the person; say whether a comment blocks.

A checklist for C on small machines: array bounds; integer width (`int` is 16 bits with a DOS compiler); signedness of
`char`; stack use; near and far pointers; error paths; files closed.

## Coding standards

A standard removes arguments about taste and forbids constructs that cause faults. **MISRA C** is the best known set of
rules for safety-related C; it classifies rules and requires documented deviations. The **SEI CERT C** standard focuses
on security. Adopt a standard with tool support, or it will not be followed.

## Pitfalls

Most people meet at least one of these once. Now you can avoid them.

- Secrets committed once stay in history; change the secret, do not only delete the file.
- Large binary files make every clone heavy.
- Generated files in version control cause conflicts.
- Line endings differ between systems; a `.gitattributes` file states the intention.

## Further reading

- Scott Chacon and Ben Straub, *Pro Git* (free at git-scm.com).
- Titus Winters, Tom Manshreck and Hyrum Wright, *Software Engineering at Google*, on review and trunk development.

## Your next step

Run `git log --oneline` on a project of your own and read your last five messages as a stranger would. Make the next
one say why. Your future self will thank you.

[Previous in depth](12-estimating-risk.md) | [Back to the chapter](../13-version-control.md) | [Course index](../README.md) | [Next in depth](14-testing-principles.md)

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
