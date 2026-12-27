# C++ coding standard

The [C coding standard](coding-standard.md) applies to C++ too: four spaces, 100 columns, braces on every block,
`/* */` comments, and the same `.clang-format`. This page adds what C++ needs. PanelsPP
(`platforms/panelspp/`) follows it.

## The language

- **C++98.** It is what Open Watcom accepts for MS-DOS.
- No exceptions, no run time type information, no standard library. Programs must fit a 16-bit machine, and not every
  compiler here has a usable library.
- A template is small and kept in a header. Do not pass a member function pointer as a template argument: Open Watcom
  cannot do it.

## Names

| What | Style | Example |
|---|---|---|
| Class, struct | PascalCase | `TemperatureWindow` |
| Function, variable | lower_snake_case | `set_value` |
| Data member | lower_snake_case and `_` | `value_` |
| Constant, enumerator | UPPER_CASE | `CAPACITY` |
| Namespace | short, lower case | `pp` |
| Getter and setter | the property's name, and `set_` | `value()`, `set_value()` |

Files are `.hpp` and `.cpp`, named after what they hold. Include guards are `CMS_PP_NAME_HPP`.

## Classes

- One class, one job. Keep the model (rules, numbers) apart from the window, so tests need no screen.
- Data is private. Give a getter only when a caller needs it, and a setter only when it can keep the object valid.
- A constructor with one argument is `explicit`.
- A getter is `const`. Pass objects as `const` references.
- A class that is deleted through a base pointer has a virtual destructor.
- A class that owns something cannot be copied: derive it from `pp::NonCopyable`.

## Memory

- Every `new` has one owner, and the owner's destructor deletes it. A window owns its widgets.
- `new` can return null: there are no exceptions. Check the result before you use it.
- Prefer a member or a fixed capacity (`pp::Text<N>`, `pp::List<T, N>`) to the heap.
- Acquire in a constructor and release in the destructor, as `pp::UiLock` does.
- No global objects with constructors.

## Tests

Each model and each window has tests that run on the PC, against `pp::FakeBackend`. Write the test first. Build with
`-std=c++98 -Wall -Wextra -Werror`, and for MS-DOS with `-wx -we`.
