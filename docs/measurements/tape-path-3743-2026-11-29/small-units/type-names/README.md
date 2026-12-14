# The rest of musl's small units under `--tape`: type names that define, scalars' compound literals, and the driver's order (buster#3743, 2026-11-30)

After [`long double`](../long-double/README.md) the tape path wrote 1,191 of musl's 1,355 units and all of musl
read 0.98 s for tcc's 0.92 s. This directory has the runs for the next piece: three constructs that 51 more units
stopped at, and the driver no longer sending a unit the tape path leaves through the direct path's attempt.

Everything timed is from the Ryzen 7 9700X under its lock, a process a unit on CPU 2 (the scripts of
`../long-double/scripts` and `../scripts`, with `scripts/chain-tn1.sh` and `chain-tn2.sh` here). The product is
buster#3807's head, `40feac918`, with the change's diff applied (`scripts/tree4.sh`), built Release for znver5.

## What the path takes now

| musl's 1,355 units | buster#3807's head | with the change |
| --- | ---: | ---: |
| written by the tape path | 1,191 | **1,242** |
| left to the direct path | 4 | 0 (it is not tried behind this path) |
| left to the full pipeline | 160 | 113 |

`results/musl-newly-written.txt` has the 51: 39 of `src/math` (`acos` to `tan` and their `float` forms, `exp`,
`log`, `pow`, `j0`, `j1`, `jn`, `sincos`, `sqrt`), and `crypt_blowfish.c`, `iconv.c`, `ioctl.c`, `wcstombs.c`,
`getservbyname_r.c`, `posix_spawn.c`, `getc_unlocked.c`, `putc_unlocked.c`, `vfscanf.c`, `vfwprintf.c`,
`__syscall_cp.c` and `pthread_mutex_timedlock.c`. `results/bails-tape-musl.txt` has each of the 113 still left
with its reason: `_Complex` results, parameters and objects 67, inline assembly the table has no row for 19 (the
x87 and SSE instructions of `src/math/x86_64`), `#pragma STDC FENV_ACCESS` 15, variable-length arrays 9 (the
reason reads "a name that isn't a constant inside a type's constant"), wide string literals 3.

## Timings

`results/small10.log`: two rounds of the whole lists, then three rounds of three runs of the units the path
writes.

| | tcc | buster, direct | `--tape` |
| --- | ---: | ---: | ---: |
| the 1,242 musl units the path writes | 0.874 to 0.881 s | 0.962 to 0.973 s (1,010 its own, 232 the full pipeline's) | **0.610 to 0.611 s** |
| user cycles | 3.138 to 3.139 G | 2.811 to 2.818 G | 1.708 to 1.709 G |
| kernel cycles | 1.431 to 1.439 G | 1.967 to 2.001 G | 1.258 to 1.263 G |
| all of musl's 1,355 | 0.922 to 0.954 s | 1.169 to 1.173 s | **0.819 to 0.827 s** |
| user cycles | 3.307 to 3.309 G | 3.423 to 3.440 G | 2.369 to 2.378 G |
| kernel cycles | 1.521 to 1.580 G | 2.404 to 2.407 G | 1.664 to 1.693 G |
| Lua's 33 units | 61.6 to 63.7 ms | 57.1 ms | 40.8 to 41.1 ms |

Before (`../long-double/results/small10.log`): all of musl by `--tape` 0.980 to 0.999 s. **All of musl is ahead of
tcc now, by a tenth.**

**The units the path leaves, three ways** (`results/refused.log`: the 113, three runs each, twice):

| | elapsed | user cycles | kernel cycles |
| --- | ---: | ---: | ---: |
| the full pipeline alone (`--no-direct`) | 0.162 to 0.164 s | 0.486 to 0.488 G | 0.314 to 0.325 G |
| the direct path's attempt first (the default) | 0.199 to 0.202 s | 0.615 to 0.617 G | 0.389 to 0.397 G |
| `--tape`: this path's attempt, then the full pipeline | 0.202 to 0.203 s | 0.633 to 0.634 G | 0.393 G |

A unit the tape path leaves costs its own attempt now, 0.35 ms; before, with the direct path's behind it, the 164
read 0.393 to 0.399 s for the full pipeline's 0.280 s (`../long-double/results/refused.log`).

`sqlite3.c` by the product (`results/prod-type-names-1.log`, 30 runs twice): 157,629,504 instructions for the
head's 157,609,193, and 63.46 to 63.48 M user cycles for 62.96 to 62.97 M at the one placement a build is. The
sweep of eight placements of the tape harness (`results/sweep`, 16 readings a build): the head 63.444 M cycles
(62.997 to 63.816), 157.661 M instructions; the change 63.254 M (62.933 to 63.520), 157.691 M. The same cycles;
30 K instructions more.

**Merged with the tape path's `-g`** (buster#3810, which landed first and took the pull request out of the merge
queue): `results/prod-f21383c3c.log` and `prod-type-names-2.log`, `scripts/chain-tn3.sh`. `main` at `f21383c3c`
157,608,794 instructions and 63.19 to 63.27 M user cycles; the branch merged with it 157,631,254 and 63.42 to
63.53 M at its one placement. The same 22 K as before the merge: the generator alone reads 217,074,239 for `main`
and 217,096,742 merged. (The count is taken again after every merge since
[`long double`'s](../long-double/README.md), where two changes that each cost nothing cost 332 K together.)

## Where the 30 K instructions are

The generator alone on `sqlite3.c`'s tokens under callgrind: 217,074,216 at the head.

- First 217,184,473 (+110 K): 71 K in `tape_cc_declarator`, where every parameter list asked whether the levels
  inside it were bare and the helper was called for each pointer to a function, and 39 K in `tape_cc_type_name`,
  which looked at the first token of every type name.
- Then 217,154,407 (+80 K), with the pointer's star tested before the helper's call and the type name's look put
  behind the one-specifier reader: 62 K of it still in the declarator, most of it moves around the test.
- Last **217,096,678 (+22 K)**: the parentheses' level is given back when they close, so a parameter list's own
  test is what it was, and the declarator's count is the head's again.

## Checks

- **Programs against clang** (`programs/`): `r1.c` (bit casts through unions, `sizeof` of a struct with a tag
  used afterwards, an enum in a cast, structs in compound literals), `r2.c` (scalars' compound literals: values,
  addresses, one assigned to, a `long double`'s, an enum's, a statement expression's), `r3.c` (a function's name
  in parentheses, beside a parenthesized array and pointers to functions): clang's results at `-O0`, at `-O2` and
  under its undefined-behaviour sanitizer; they are `test-tape`'s three new programs. `e1.c` and `e2.c` are a
  second element and a brace too many in a scalar's literal, which clang warns of and the path leaves.
- **musl.** A `libc.a` of the path's objects (1,201 of its 1,315) runs the comparison's workload to its checksum,
  977155734192, and prints the 907 lines of `../long-double/programs/mld.c`. `programs/mdf.c` linked against it
  and against a musl built by clang `-O1` prints the same 5,709 lines (`results/mdf.out`): 72 functions of the
  `double` and `float` library over 30 and 28 arguments, `sincos`, `jn`, `frexp`, `modf`, `lrint`, `llround`,
  `sscanf`, `swprintf`, `wcstombs`, `iconv` from UTF-8 to UTF-16 and `crypt`'s Blowfish, with `getc_unlocked` and
  `putc_unlocked` over a temporary file.
- **The repository's own units** (the object oracle, 5,162 units in two modes): every object the path wrote at
  the head is the same bytes (2,792), none is left, and 9 more units compile
  (`results/corpus-newly-compiled.txt`). `results/xcheck/`: the checker's programs the path compiles give
  clang's results, 154 objects by the harness and 77 units by the product, with the two lines
  `../long-double/README.md` explains.
- **The RAD Debugger's five units** compile by the path and their objects are byte for byte the head's.
- **Lua's 33 units** as before, with clang's output on the five scripts; SQLite's shell, both units by `--tape`,
  on the repository's four SQL scripts.
- `test-tape`: 72 programs and 59 refusals, and the driver's three command lines; it passes under the address,
  undefined-behaviour and memory sanitizers; the static analyzer has no finding and the unit's call graph no cycle
  (516 functions).

What the new constructs do not check: `programs/w1.c` and `w2.c` assign an integer to a pointer without a cast,
which clang rejects, and the path compiles them at the head as it does now. A scalar's compound literal converts
its element the same way, so `(int*){ 1 }` compiles too (two of the nine corpus units newly compiled are tests of
that diagnostic). It is the path's stated gap, not a new one.

## Planted faults

`../long-double/scripts/fault.py scripts/faults7.py` (`results/faults7.log`): fifteen faults in the three
constructs' code. Fourteen fail a case; the fifteenth makes every type name skip the one-specifier reader, which is
a shortcut and changes nothing. Two that an earlier form of the parentheses' rule had were equivalent too (its
test of the inner levels' stars and suffixes could not be reached by a valid program) until the rule became the
level's giving back, where each of its four conditions fails a case when taken out.

`scripts/dfault.py` (`results/dfault.log`): four faults in the driver's order, each with the product rebuilt and
its `test-tape` run. The direct path tried again behind this one, the dependency rule's reason not given, and the
direct path never tried under `--tape` each fail the driver's check; the log's gate taken out does not build (the
variable it reads is then unused).
