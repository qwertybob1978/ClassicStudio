# 6. Arrays and strings: in depth

[Back to the chapter](../06-arrays-and-strings.md)

Welcome! Arrays and strings are where many C programs go wrong. If you understand what the compiler really does with
them, you can avoid most of those faults. Let us look more closely.

## Arrays and pointers are related, not identical

In most expressions the name of an array is converted to a pointer to its first element. The exceptions are the operand
of `sizeof`, the operand of `&`, and a string literal used to initialize a `char` array. As a consequence, a parameter
written `char p[10]` is really a `char *`. We measured this: inside such a function `sizeof p` was 4 in a large-model
Watcom build and 8 with a 64-bit GCC, while the array itself was 10 bytes. Pass the length as a separate argument.

By definition `a[i]` means `*(a + i)`, which is why pointer arithmetic moves in units of the element type.

## Two dimensions

`unsigned char map[20][40]` is 20 rows of 40, stored row after row (**row-major**). The element `map[y][x]` is at offset
`y * 40 + x`. A screen is exactly such an array, and drawing code computes the same expression by hand.

## Strings

A C string is a `char` array that ends with a zero byte. The length is found by searching, and every buffer needs one
extra byte. The classic Macintosh Toolbox used a different convention, the **Pascal string** (`Str255`): a length byte
followed by up to 255 characters. Each has its price: the first is slow to measure, the second is limited.

```mermaid
flowchart LR
    A["C: C A T 0"] --- B["Pascal: 3 C A T"]
```

## Unsafe functions and safer habits

Why single these out? Because each of them writes as much as it likes, or forgets the terminator, and C will not stop
you.

| Function | Hazard |
|---|---|
| `strcpy`, `strcat` | no limit at all |
| `strncpy` | does **not** terminate when the source is too long (measured here: it does not) |
| `gets` | cannot be used safely; removed in C11 |
| `sprintf` | no limit; `snprintf` is C99 and is missing or different in old libraries |

A small helper that copies at most `size - 1` characters and always writes the terminator costs little and can be tested
once.

## One byte, many alphabets

A `char` holds a code, not a letter. The meaning depends on the machine: code page 437 on the PC (which supplies the
box-drawing characters), PETSCII on Commodore machines, ATASCII on Atari 8-bit computers and Mac Roman on the classic
Macintosh. Only the ASCII range of 0 to 127 can be assumed to be roughly common, and even PETSCII and ATASCII depart from
it.

## Your next step

Write the small safe copy function described above, and test it with a source that is shorter than, equal to and longer
than the buffer. You will use it in every program from now on.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
