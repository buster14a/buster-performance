Two families of invalid programs that both drivers compile: a direct call whose arguments don't fit its prototype, and faults in the associations that a `_Generic` doesn't choose.

## Direct calls (#6492)

```c
int f(int* p);
void g(double d) { f(&d); f(5); f(d); }     // compiled
```

The reader of a direct call is the hottest code of the engine and compares no types, so `f(&d)`, `f(5)`, `f("text")` for an `int*`, a struct for a pointer and `f(i && 0)` compiled. Computed callees have been checked since #6687 and #6712.

- **The check stands apart from the reader.** Each call adds one row to a log: its function, its number of arguments and their values as they were read. Behind the end of a function, once there are 64 calls or more, or the last function has been read, a vector loop compares the words of all of them with the words of their parameters. Only a pair that differs goes to the check of an assignment. That is 23 cache lines of code, and none of it runs in between.
- **In front of an expanded call** (`always_inline` in `buster-cc`) the caller's calls are checked with the caller's tokens and pragmas, and the body's at its end with those of the body. 46 of 1,500 generated units were refused wrongly before that, by a string literal of the wrong text.
- **A function whose parameter list computes a size** reads that list again at its entry and got other records for the tags in it, so `t(n - 1, a)` in `t(int n, struct r { char c; } (*a)[n])` would pass another type. The kept list has the numbers of its records and enums now, and the entry takes the same ones. `main` refuses that call through a pointer, `(&t)(n - 1, a)`, and doesn't any more.

## `_Generic` (#6489)

```c
int f(int x) { return _Generic(x, int: 1, default: missing); }     // compiled
```

C17 6.5.1.1p3 evaluates only the chosen association, and the constraints of all of C hold in the others. Both drivers stepped over their tokens. They are typed now, in the order of the text, as the operand of a `sizeof` is. A selection without a match and without a `default` took the first association, and only the first 128 types were compared with the ones behind them: both are refused now, whatever the number.

## Checks

- 240 rows for both drivers in `errors.txt`, valid ones among them, and the clauses of the audit that this ends.
- Generators against clang: direct calls (parameter types x arguments x positions x kinds of functions), calls in `always_inline` bodies in each other, selections with faults in any association, and names that associations declare. The numbers are in the record.
- All objects of the corpora are `main`'s, byte for byte.

**What stays:** a `static inline` function that nothing calls is not read by `-O0` (#6501), the qualifiers of a transparent union's members, and what clang only warns about.
