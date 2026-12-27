# C coding standard

This is the standard for the C code of this repository: course code, solutions, templates, examples, tutorials and
runtimes. Write new code this way.

The older sources that the IDE ships as templates or rewrites as text are **not converted yet**: the platform
generators and tests match their exact lines. `.clang-format-ignore` lists them. Third-party code and headers generated
from asset files are left as they are too.

## Why have a standard

- **Reading is easier.** When all code looks the same, your eyes find the meaning, not the style.
- **Fewer faults.** Several rules below exist because the other way often causes mistakes.
- **Portability.** The same source is built by different compilers for 16-bit DOS, 8-bit machines and modern PCs.

A rule in a standard is a decision that you do not have to make again.

## Language and compilers

1. Write C that both Open Watcom (`-za99`) and GCC accept.
2. Declare variables at the start of a block. Some older compilers used here (for 8-bit machines) need this.
3. Use `/* ... */` comments.
4. Code must build with **no warnings**: `wcl -wx -we` for DOS, `gcc -std=c99 -Wall -Wextra -Werror` on a PC.
5. Do not depend on the size of `int`. It is 16 bits under DOS and 32 bits on a modern PC.

## Layout

The file `.clang-format` in the repository root holds these rules for the `clang-format` tool. Run it on the files you
change. Check the result: keep sprite and data tables readable, and do not let it reformat `#asm` blocks.

- Indent with 4 spaces. Never use tab characters.
- Lines are at most 100 characters.
- One statement per line. One declaration per line, unless the names are closely linked (`x`, `y`).
- Always use braces for `if`, `else`, `for`, `while` and `do`, even for one line.
- The opening brace of a function is on its own line. All other opening braces end the line that starts the block.
- One space after `if`, `for`, `while` and `switch`, and around binary operators.

```c
static int clamp(int value, int low, int high)
{
    if (value < low) {
        value = low;
    } else if (value > high) {
        value = high;
    }
    return value;
}
```

## Names

| Thing | Style | Example |
|---|---|---|
| Functions and variables | `lower_snake_case` | `load_level`, `history_count` |
| Constants and macros | `UPPER_SNAKE_CASE` | `DEPOT_WIDTH` |
| Types (`typedef`) | `PascalCase` | `DepotMove` |
| Enumeration values | `UPPER_SNAKE_CASE` with a common prefix | `BJ_WIN`, `BJ_LOSE` |
| Files | `lower_snake_case` | `depot_engine.h` |

Some names are fixed by something outside the file and keep their own style: an operating system or library
interface (FreeRTOS and its hooks, the Macintosh Toolbox), the form designer's events and bridge functions, and names
that projects made with earlier versions already use.

- Give a module a short prefix for its public names (`bj_`, `wp_`, `ss_`).
- A name says what the thing is for. Short names (`i`, `x`) are good only in a few lines of code.
- No magic numbers: give a number a name when its meaning is not obvious. `0` and `1` are usually obvious.

## Types

- Use `int` for ordinary counting and arithmetic, `long` when values can pass 32,767.
- Use `unsigned char` for small values that are stored many times, such as map cells.
- Add `u` or `ul` to unsigned constants (`40000u`, `100000ul`).
- When a conversion can lose information, check the value first, then cast.

## Functions

- One function, one job. If you need the word "and" to describe it, consider splitting it.
- A function that can fail returns a value that says so, and the caller checks it.
- Mark pointer parameters `const` when the function does not change what they point to.
- A function with no parameters is written `f(void)`.
- Aim for functions that fit on one screen.

## Files and modules

- A **module** is a header (`name.h`) and a source file (`name.c`). The header holds what other files may use; the
  source holds the rest.
- Every header has an include guard: `#ifndef CMS_NAME_H`, `#define CMS_NAME_H`, `#endif`. `NAME` may include the
  folder or product when two headers have the same file name. A name that a library looks for keeps the library's
  spelling: LVGL checks for `LV_CONF_H` in `lv_conf.h`.
- Helpers used only in one file are `static`.
- A header includes what it needs itself.
- Keep the game rules (the *model*) apart from drawing and input (the *view* and *controller*). Rules that do not draw
  can be tested on your PC.

The templates put whole engines in headers with `static` functions. That keeps each template to few files. In your own
programs, prefer a header and a source file.

## Safety

- Check every array index that comes from input or from a file.
- Never use `gets`. Limit the length of every string you read or build.
- Check the result of `fopen`, `malloc` and similar calls. Release what you acquire, on every path.
- Initialise variables before use.
- In a `switch`, end each case with `break` or `return`, and write a `default`.

## Comments

- A comment says **why**, or states a rule that the code cannot show.
- Start a file with one or two sentences about its job.
- Do not keep old code in comments. Version control remembers it.

## Design patterns used here

A **design pattern** is a named, common solution to a common design problem. You will meet these:

| Pattern | Idea | Where |
|---|---|---|
| Model and view | Rules and drawing are separate | `depot_engine.h` and `depot_gfx.h` |
| Game loop | Read input, update, draw, repeat | every game's `main.c` |
| State machine | A named current state decides what input does | the `phase` of Twenty-One Table |
| Command history | Store what was done so it can be undone | the undo of Depot Shift |
| Data-driven design | Numbers and maps live in asset files | `.cmdata` files and the generated headers |
| Back end (adapter) | One interface, one implementation per machine | `retro_gfx.h` and its `retro_gfx_*.c` files |
