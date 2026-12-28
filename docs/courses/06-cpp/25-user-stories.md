# 25. User stories, the planning game, acceptance tests

## Goal

At the end your application has a list of stories in order of worth, each with a test that says when it is done.

## Words you need

- **User story**: one thing a user wants, told in the user's words.
- **Acceptance test**: an example that shows the story works.
- **Release**: a version that somebody can really use.

## A story

"As a teacher I add a mark and see the new average." It says **who** wants it, **what** they do and **why** it is useful
to them. It does not say which classes to write. A good story fits in a few hours of work.
[Course 5, chapter 9](../05-requirements-testing/09-user-stories.md) teaches how to write them; read its "INVEST" list,
a short check for a good story.

## The planning game

The user says what is worth most. The programmer says what each story costs. Neither decides the other's part. Together
they choose what goes into the next small release. Why share it like this? The user cannot know what is hard, and the
programmer cannot know what is useful.

## The story as a test

Write an example in three parts:

```mermaid
flowchart LR
    A["given: marks 6 and 8"] --> B["when: add 10"]
    B --> C["then: average is 8"]
```

Now it can be a test. With `FakeBackend` the test clicks the same buttons the user clicks (chapter 16) and reads the
labels. It runs in a second, so you can run it after every change.

Name the test after the story: `adding_a_mark_changes_the_average`. A list of test names then reads like a list of what
your program can do.

## A thin slice first

Build your first story through **all** parts: button, model, file. Do not build the whole model first. A thin slice
shows early whether the parts fit together, which is where surprises live.

## Follow along

Take the stopwatch. Write three stories that it satisfies, and one that it does not.

## Exercises

1. **Five stories.** Write five for your application, with one example each, and put them in order.
2. **First test.** Turn the first example into a test with `FakeBackend`. *Check:* it fails before the code exists.

[Notes on the solutions](solutions/25-user-stories.md)

## Common mistakes

- Stories that are really jobs: "make the class" is not something a user sees.
- An example without numbers, such as "shows the right average". Which average?

**In depth:** [background and reference for advanced readers](in-depth/25-user-stories.md).

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../LICENSE.md).*
