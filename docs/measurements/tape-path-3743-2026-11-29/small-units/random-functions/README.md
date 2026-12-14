# Random functions by the tape path against clang, and the evictions they found (buster#3743, 2026-11-30)

[Lua's test suite](../lua-suite/README.md) found wrong code that every earlier check had passed. This directory has
the check that followed it: functions of random expressions and statements, compiled by the tape path and by clang
and compared, the second fault it found (three routines that evict fixed registers in a row), the fix, and what
checks the fix.

Everything here but the `sqlite3.c` counts ran in the session's container: nothing here is a timing. "Before" is
buster#3821's head, `f8754b8dd` (`main` at `c4b00fb24` with the statement expression's fix); the fix is
`scripts/evict-1.patch` on it, which is buster#3823.

## The generators

`scripts/exgen.py SEED COUNT OUT.c` writes `COUNT` functions `long fN(long x, long y, long* cells, double dd)`.
Every function has the same locals (`long`, `int`, `unsigned`, `unsigned long`, `short`, `unsigned char`,
`signed char`, `unsigned short`, a `double`, a `float`, a record and a pointer to it, a pointer into `cells`, a
pointer to the `int`), four to eight random statements over them, and returns a checksum of all of them. An
expression is a tree to depth 3 or 4 of arithmetic, shifts, divisions, comparisons, `&&` and `||`, conditionals,
casts to every integer type, calls (one to eight arguments in registers and on the stack, a `double` between
integers, a record by value, a record returned, variadic), comparisons and conversions of floating values, the comma
operator, and statement expressions with an `if`, an `if` and `else`, and a `do`. Statements are assignments and
compound assignments to any of the locals, through the pointers and into `cells`, increments, `if` and `else`,
`for`, `while`, `do` and `switch` with a fall-through.

What keeps a difference meaningful:

- Nothing depends on the order operands are evaluated in: one assignment a statement (the statement's own), and
  calls that only add to one counter (`g_calls`, a different power of ten a function) and return what their arguments
  give.
- No undefined behaviour: signed arithmetic wraps (`-fwrapv` on both sides), a shift's count is masked, a left shift
  is of an unsigned value, a divisor is 1 to 8, and a floating value reaches an integer through `clampd`.
- clang must agree with itself first: `scripts/exrun.sh` builds the unit at `-O0`, at `-O2` and under
  `-fsanitize=undefined,float-cast-overflow,bounds`, and a function on which the three differ is set aside as the
  generator's own.
- The object must be the tape path's (`buster tape` in `.comment`); if the path leaves the unit, the script prints
  its reason. That is how the generators were kept inside what the path takes: it leaves a bit-field in a 64-bit
  unit, a 128-bit shift by a variable, a 128-bit comparison, a 128-bit operation with a signed 64-bit operand in a
  register, `a ?: b`, a case range, and a record holding a `long double` as a result.

`exrun.sh` runs each function in a process of its own over eight inputs (`scripts/ex_main.c`, always clang's), so
that one that crashes takes nothing with it.

`exgen2.py` adds bit-fields, a union, an array of records and their copies, `_Bool`, signed and unsigned 128-bit
integers, `long double`, a function pointer, an enum, builtins (`popcount`, `clz`, `ctz`, `bswap`, `expect`),
globals and a table, compound literals, forward gotos and pointer arithmetic. `exgen3.py` adds records of fifteen
shapes passed and returned by value (one to three eightbytes, integers, floats and doubles in every mix, a nested
one, a union, chars, an array of nine bytes; alone, after six integers, after eight doubles, between other
arguments, two at once), a record holding a `long double` as an argument, `long double` arguments and results,
variadic doubles and tagged variadic mixes, strings, a packed record and an aligned member, and loops with
`continue`, `break` and a backward goto. `exgen4.py` adds register pressure: an inner expression to the right of
three to eleven operators whose left operands are sums, which wait in registers while it is computed (general
registers, vector registers, or both by turns). Both faults of this record and of the Lua suite's needed values
waiting in registers, and a random tree of depth 4 seldom holds more than four: the fourth form finds the fault
below in 10 of 2,600 functions where the second finds it in 8 of 6,000.

## What they found

| | functions | differ, before | differ, with the fix |
| --- | ---: | ---: | ---: |
| `exgen.py`, seeds 1 to 12 | 2,400 | 0 | 0 |
| `exgen2.py`, seeds 1 to 30 | 6,000 | 8 | 0 |
| `exgen3.py`, seeds 1 to 13 | 2,600 | not run | 0 |
| `exgen4.py`, seeds 1 to 13 | 2,600 | 10 | 0 |

`results/seeds-*.log` have the runs (a line a seed, with the functions that differ); no function was set aside in
them. One was in an earlier run of `exgen2.py`'s seed 14: a NaN's bits read back through the union, which clang's
own `-O0` and `-O2` builds give different signs; the generator clamps what it stores there since.

Thirty-two more seeds of the fourth form with the fix (`results/seeds-exgen4-fixed-14-45.log`, 6,400 functions):
none differs. One function of seed 18 was set aside, and it was the generators' own: their increment through the
pointer was written `*p--`, which moves the pointer, and in a loop it left the array (clang's `-O2` build crashed;
its `-O0` build and the path read the same bytes past it). The scripts here have `(*p)--` and the address sanitizer
in clang's third build since; the runs above were made with the earlier text.

The first form found nothing. The second form's first seed had function 60 (`results/reduced.txt`,
`programs/f60-parts.c`): of its checksum's parts one differed, an `unsigned short` that a switch's first case
assigned, and of that expression's parts the ones with a remainder on the left of a 128-bit multiplication:

```c
long r1 = (x % d) + (long)(big * 3);          /* clang 902, the path 1800 */
long r5 = (x % d) + (long)((__int128)x * y);  /* clang 302, the path 600 */
```

## The fault

`tape_cc_gp_evict(cc, reg)` frees a register an operation needs for itself: whatever value holds it moves to
another free register (or to a slot when none is free). Three routines of `c_tape_values.c` called it for two or
three registers in a row and took none of them, so a later eviction could move its value into a register evicted a
moment before:

- **`tape_cc_binary_wide`, a 128-bit multiplication** (`rax`, then `rdx`). The remainder of `x % d` waits in
  `rdx` and `rax` is free, so the first eviction does nothing; the second moves the remainder to the first free
  register, `rax`, and the multiplication then loads its operand there. A second way in: an operand reached through
  a register the eviction spilled was reloaded into `rdx`, and its high half was then read through the product's
  (`programs/operand-in-rdx.c`: a crash).
- **`tape_cc_copy_record`, a copy of more than 64 bytes** (`rep movsb`: `rdi`, `rsi`, `rcx`), with six values
  waiting in registers: the one in `rcx` moves to `rsi`.
- **`tape_cc_zero`, a clear of more than 128 bytes** (`rep stosb`: `rdi`, `rcx`, `rax`), with four values waiting:
  the one in `rax` moves to `rcx`.

`programs/multiply.c` and `copy-and-clear.c` are the three by hand, with `results/reduced.txt`: clang's lines, the
path's before, the path's with the fix. The division's code already took `rax` before it evicted `rdx`; these three
did not.

## The fix

`scripts/evict-1.patch`: in each of the three, `tape_cc_gp_take` after each eviction, and the registers given back
to the allocator after the operation.

## What checks it

- **`test-tape`'s program** (`programs/e1.c`, with `main1.c` to run it alone): twelve shapes, each an initializer
  of its own so that what waits in registers is its own operands alone. `run(7)` is 6055109500614049361 by clang at
  `-O0`, at `-O2` and under its sanitizers, and by the path.
- **Planted faults** (`scripts/fault3.py scripts/faults9.py`, `results/faults9.log`): ten. The seven that leave a
  register untaken fail the program, three of them by a crash (an address read through an overwritten register).
  The three that leave a register out of what is given back afterwards pass: the register is the allocator's again
  at the next call or statement, and until then an expression that wants it spills instead, which changes no
  result.
- **The random functions** above, with the fix.
- **Objects**: the corpus's 2,810 (5,162 units in two modes), musl's 1,355, Lua's 33, `sqlite3.c`'s and its
  shell's, and the RAD Debugger's five units' 12,630 symbols (`results/rad-units.txt`, `rad-fndiff.txt`) are the
  same bytes before and with the fix: none of them has the shapes.
- musl's `libc.a` runs the comparison's workload to its checksum, Lua its five scripts and its own suite in the
  complete mode, SQLite its four scripts plain and with `-DSQLITE_DEBUG`; the 516 statement-expression shapes and
  the checker's programs agree with clang as before.
- `test-tape`: 74 programs and 59 refusals, under the address and undefined-behaviour sanitizers and the memory
  sanitizer too; the static analyzer has no finding on the tape units and the call graph no cycle.

## `sqlite3.c` on the 9700X

`scripts/chain-ev1.sh`, under the lock; `results/prod-f8754b8dd.log` and `prod-evict-1.log` (30 runs twice):

| | instructions | user cycles |
| --- | ---: | ---: |
| before (`f8754b8dd`), `--tape` | 157,629,414 and 157,629,417 | 63.36 M and 63.49 M |
| with the fix | 157,629,396 and 157,629,428 | 63.50 M and 63.49 M |

The same count to 20 instructions.

**Merged with `main` at `8e0adc054`** (buster#3822's debug information landed while the pull request was in CI;
`scripts/chain-ev2.sh`, `results/prod-8e0adc054.log` and `prod-evict-2.log`): `main` 157,629,286 instructions and
63.51 to 63.54 M user cycles; with the fix merged 157,629,448 and 157,629,422, and 63.49 to 63.56 M. The count is
taken again after every merge of `main` ([`long double`'s record](../long-double/README.md) has why).
