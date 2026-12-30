A function sees only the names that the file has declared in front of it, with `buster-cc` too, and `static inline int *(f)(int)` is a function.

## Names that the file declares later (#6172)

```c
int f(void) { return A; }     // compiled
enum { A = 3 };
```

`buster-cc` reads a function's body later than it stands: a few functions wait in a queue, and `static` and `inline` ones until something names them. By then the file may have gone on, and the body saw what it declared: enumerators, typedef names, objects and functions, all of which C17 6.2.1p7 begins at their declaration. `buster-opt` has had this right since #7005.

- A name that the file declares while a function waits gets a row: what it is bound to, and how many of the waiting functions stand in front of it. A name that no waiting body has gets none: names are numbered as they appear, so one with a higher number than the bodies' highest can't be in them.
- Before a body is read, the names behind it are hidden, and those in front of it are shown again. The rows are in the file's order, so a step from one body to the next moves only the rows between them.
- An `always_inline` body that is expanded sees the names at its own definition. Its rows are found once while they stay the same, by a vector scan with a filter of 512 bits.
- A call of a function whose result type is completed behind the caller is refused as an incomplete type.

`names.txt` had 43 known failures under #6172 and has 6 left: a function that is held back still sees the *body* of a structure, union or enumeration whose tag was declared before it and completed behind it.

## Specifiers of a declaration

`static inline int *(f)(int);` was refused as "inline on something that isn't a function", and `inline int x, f(void);` compiled. The check looks at each declarator now, with the parentheses around its name.

## Checks

- 19 rows in `errors.txt`, 40 more cells in `names.txt`, and `inline_waiting.c`, which doesn't link if an inline function's external definition is looked for while its name is hidden.
- `latefuzz.py`: units whose functions use names declared in front of them or behind them, in 13 kinds of declarations. Clang decides, and a valid unit has the object that `main` makes.
- `latebatch.py`: batches of units with common headers. Each object is that of the unit alone.
- `heldorder.py`: held-back functions of seven kinds that name each other, at five tile sizes. The object is the same at each, and the program prints what clang's does. It finds 65 wrong of 800 in a version without the last fix.
- `ailate.py`: `always_inline` bodies with names in front of them, behind them, and members and locals of the same names, nested, with up to 300 declarations in between.
- `specdecl.py`: 25,872 declarations. None is refused that clang takes.
- All objects of the corpora are `main`'s, byte for byte.
