# 25. User stories, the planning game, acceptance tests

## Goal

At the end your application has a list of stories in order, each with a test that says when it is done.

## Explanation

A **story** is what a user wants, in the user's words: "As a teacher I add a mark and see the new average." It is small
enough for a few hours. [Course 5, chapter 9](../05-requirements-testing/09-user-stories.md) teaches writing them; do
not skip its "INVEST" list.

**The planning game.** The user says what is worth most; the programmer says what it costs. Together they choose what
the next small release holds.

An **acceptance test** is the story as an example: *given* marks 6 and 8, *when* I add 10, *then* the average is 8.

**Design lesson: build a thin slice through all layers** first: one story from button to file.

**Coding standard rule.** A test's name says the story: `adding_a_mark_changes_the_average`.

**Testing: acceptance tests against the window.** With `FakeBackend` they click the buttons the user clicks (chapter
16), so they run in seconds.

## Follow along

Take the stopwatch: write three stories it satisfies and one it does not.

## Exercises

1. Write five stories for your application, with an example each. Put them in order.
2. Turn the first example into a test with `FakeBackend`. *Check:* it fails before the code exists.

## What can go wrong

- Stories that are tasks: "make the class" is not something a user sees.
