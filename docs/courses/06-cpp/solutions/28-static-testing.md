# Solutions for chapter 28

[Back to the chapter](../28-static-testing.md)

Remarks depend on what you see. Examples of useful ones: "what happens with an index below zero?" and "is this result
used by every caller?". A remark that only says "I would write it differently" is not useful without a reason.

**Exercise 3.** Use `delete[] cells_;`, set the cells in the constructor, and declare a private copy constructor and
assignment operator without a body, so that nobody can copy a `Level`.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
