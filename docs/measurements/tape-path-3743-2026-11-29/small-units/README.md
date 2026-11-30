# The tape path on small units: Lua and musl against tcc and the direct path (#3743)

2026-11-30, the 9700X (`benchpress`), every run under its lock, one core (`taskset -c 2`), a process a unit.
The owner's question, after another session's comparison of tcc, clang, gcc and buster on `sqlite3.c`, Lua 5.4.8
and musl (`~/buster-fast-bench/compare-claude-hlhm2c`, buster `0d70e015c`): "tape only beats direct on sqlite and
loses on lua/musl? so tcc is faster than us?"

The comparison's own readings (its `results/compile/`, wall time of the corpus's list, rounds 1 to 3):

| | tcc 0.9.28rc | buster, direct | buster `--tape` | clang -O0 |
| --- | ---: | ---: | ---: | ---: |
| `sqlite3.c`, 1 unit | 41.7 to 42.0 ms | 17.5 to 18.1 ms | 13.0 to 13.6 ms | 572 to 574 ms |
| Lua 5.4.8, 33 units | 61.5 to 61.8 ms | 71.8 to 72.6 ms | 92.9 to 99.1 ms | 580 to 581 ms |
| musl, 1,355 units | 0.918 to 0.925 s (84 fail) | 1.45 to 1.52 s | 1.95 to 1.97 s | 12.8 s |

Yes on both counts then. This directory has why, what was changed, and what it reads now. `scripts/` has each
run's script (the lists, `runlist` and the inputs are the comparison's); `results/` the logs.

## Why

- **The path left most of those units, and each one left is compiled again** (`census.log`, `bails-*.txt`:
  `BUSTER_TEST_TAPE_BAILS` and `BUSTER_TEST_DIRECT_BAILS` over the lists). Of Lua's 33 it left 21: 20 for
  `visibility("internal")` (`LUAI_FUNC`) and 1 for `(__extension__ (lua_CFunction)(p))` read as a type name. Of
  musl's 1,355 it left 946, by first reason: inline assembly 535 (the `static inline` system calls and atomics of
  `syscall_arch.h` and `atomic_arch.h`), an argument's type 283 (`long double` and complex: `src/math` 220,
  `src/complex` 63), `typeof` 76 (`weak_alias`), `#pragma STDC` 15, a compound literal 13, a `long double` constant
  9, a name in a constant 6, others 9. The direct path then leaves 1 of Lua's (`lvm.c`, for a warning it can't
  decide) and 327 of musl's (222 for a `-Wparentheses` question), which go to the full pipeline.
- **A process before it compiles anything is not the cause** (`fixed.log`, 300 runs each):

  | an empty unit | elapsed | user cycles | kernel cycles | page faults |
  | --- | ---: | ---: | ---: | ---: |
  | `buster --version` (the static executable's start and end) | 0.119 ms | 62 K | 230 K | 42 |
  | tcc | 0.379 ms | 896 K | 643 K | 169 |
  | buster, direct | 0.225 ms | 208 K | 490 K | 104 |
  | buster `--tape` | 0.316 ms | 428 K | 697 K | 209 |
  | clang -O0, one function | 7.23 ms | 26.1 M | 10.3 M | 3,099 |

- **Huge pages are not the cause either** (`small2.log`: the lists with `PR_SET_THP_DISABLE` for the processes):
  Lua by the direct path 60.8 ms as it is and 60.3 ms without them, by the tape path 78.3 and 80.4; musl 1.26 and
  1.30 s, 1.65 and 1.77 s. (The machine had one free 2 MB block as the run began.)
- **On the units the path did take it was already ahead of tcc and behind the direct path** (`small3.log`, the 409
  musl units whose objects the comparison's `--tape` wrote, five rounds): tcc 219.9 ms (729 M user cycles, 400 M
  kernel), direct 169.3 ms (364 M, 422 M), `--tape` 179.3 ms (441 M, 410 M; 1,185 M instructions for direct's 757 M).
  Its user cycles by function: `memmem` 11.3% (the trigraph check of every file entered under `-std=c99`),
  `front_lex_line` 10.9%, `front_segment` 10.3%, `tape_intern_slot` 4.7%, `front_macro_add` 4.4%, `front_number`
  4.3%: the 414 predefined macros, defined for every unit, are most of the rest. The kernel's, inclusive: page
  faults 43% (the direct path 33%, tcc 31%), `execve` 13.8%, the exit helper's `clone3` 11%, `openat` 8.6%.
- **An empty unit's faults** (`empty.log`, `faults.log`): 213, of which 126 are two instructions' in one megabyte:
  the identifiers' first table, 64 pages, each read by a name's lookup (the zero page) and then written by its
  insert. The keywords' and the predefined macros' some 700 names, at hashed places, reach every page.

## What was changed (buster#3787's commits)

| commit | what | effect |
| --- | --- | --- |
| `1ba1a2fb1` | `visibility("internal")` is hidden (as clang writes it and the direct path does); `__extension__` after a parenthesis starts an expression | Lua: 12 of 33 units taken, then 32 |
| `564a1801a` | the trigraph check reads 64 bytes at a step | the 409 musl units: 441 M user cycles to 392 M; all of musl 1.777 s to 1.730 s |
| `984cf1838` | labels' addresses (`&&name`) and computed gotos (`goto *expression`), for `lvm.c` | Lua: 33 of 33 |
| `cb647c908` | the identifiers' first table populated by one `MADV_POPULATE_WRITE` | an empty unit 214 faults to 85; Lua 43.0 to 41.5 ms; the 409 musl units 172.4 to 161.3 ms |

## What it reads now

Lua's 33 units (`small5.log`, three rounds of seven runs, `984cf1838`; then `small6.log`, two rounds, `cb647c908`):

| | wall | user cycles | kernel cycles | page faults |
| --- | ---: | ---: | ---: | ---: |
| tcc | 61.7 to 62.9 ms | 266.6 to 267.1 M | 66.6 to 67.6 M | 13,077 |
| buster, direct (the comparison's build and this branch's) | 57.4 to 59.9 ms | 210.7 to 211.5 M | 87.7 to 97.7 M | 11,730 |
| `--tape` at `564a1801a` (32 units, `lvm.c` by the full pipeline; `small4.log`) | 56.6 and 61.0 ms | 214.1 and 214.5 M | 83.5 and 107.0 M | 12,400 |
| `--tape` at `984cf1838` (33 units) | 41.1 to 41.8 ms | 160.1 M | 56.2 to 57.6 M | 10,000 |
| `--tape` at `cb647c908` | **41.3 and 41.8 ms** | 158.2 and 158.4 M | 55.2 and 56.7 M | 5,800 |

The interpreter linked from the path's 33 objects gives the same output as clang's build on the comparison's five
scripts (`scripts/luacheck.sh`; the hashes are the comparison's `results/quality/check.log`'s).

The 409 musl units the first path took (`small6.log`): tcc 218.5 and 222.3 ms; `--tape` at `984cf1838` 171.3 and
173.6 ms (389.0 and 390.4 M user cycles, 414.9 and 421.0 M kernel, 101 K faults); at `cb647c908` **160.8 and
161.9 ms** (362.7 and 364.4 M, 388.8 and 389.3 M, 48 K faults). The direct path on them, `small3.log` and
`small4.log`: 164.0 to 176.1 ms.

All of musl's 1,355: at `564a1801a` (`small4.log`, two runs each) tcc 0.957 s, direct 1.303 s, `--tape` 1.730 s
and the comparison's build's `--tape` 1.777 s in the same hold; at `cb647c908` (`small7.log`, two rounds of two
runs) tcc 0.920 and 0.925 s, direct 1.215 and 1.227 s, `--tape` **1.561 and 1.566 s**. The path still takes 409
of them, so 946 are still compiled twice or three times.

An empty unit (`small6.log`, 300 runs, the second round): `--tape` 0.324 ms, 427 K user cycles, 725 K kernel, 214
faults at `984cf1838`; 0.293 ms, 363 K, 666 K, 85 at `cb647c908`.

## Inline assembly, typeof and aliases: 958 of musl's units (buster#3792)

`810c91ee3` and `f94abbdd4` in buster#3792, measured as `1809e2611` and `9ef15ff72` before the branch was restarted
from main (not on GitHub while buster#3787 was in the merge queue: the 9700X built
them as a patch on `cd8983117`, `scripts/patchtree.sh`, `results/tree-musl-constructs.log`; `scripts/musl-constructs.patch`
is the branch's whole difference from `cd8983117`, its tests and documents too): an asm statement whose
template is one of musl's x86-64 headers' fifteen is a row of a table (`c_tape_asm.c`), `typeof`, `alias("name")`
and `visibility("protected")`. `results/bails-tape-musl-after.txt` is the census after them: the path leaves 397
units (284 a `long double` or complex argument, 59 a compound literal, 15 `#pragma STDC`, 9 a `long double`
constant, 30 others) and writes 958.

- **The objects.** `scripts/muslcheck.sh` (the comparison's `musl-link.sh` on the session's machine): a `libc.a` of
  1,315 objects, 946 written by the path (the allocator among them), 83 by the direct path and 286 by the full
  pipeline, links the comparison's workload, which prints its checksum, 977155734192. Lua's 33 objects still give
  the five scripts' hashes.
- **The 958 units** (`small9.log`, three rounds of three runs, one free 2 MB block on the machine):

  | | wall | user cycles | kernel cycles | page faults |
  | --- | ---: | ---: | ---: | ---: |
  | tcc | 0.664 to 0.665 s | 2.383 G | 1.095 to 1.101 G | 236 K |
  | buster, direct (923 its own, 35 the full pipeline's) | 0.621 to 0.623 s | 1.363 to 1.366 G | 1.750 to 1.770 G | 246 K |
  | `--tape` | **0.484 to 0.489 s** | 1.357 to 1.359 G | 1.008 to 1.021 G | 216 K |

- **All 1,355** in the same hold: tcc 0.923 and 0.928 s; direct 2.75 and 2.39 s (3.81 to 3.91 G user cycles, 8.74
  to 10.57 G kernel); `--tape` 2.59 and 2.35 s (4.34 to 4.40 G, 7.94 to 9.22 G; 958 units its own, 88 the direct
  path's, 309 the full pipeline's). `small8.log`, the hold before: 2.04 and 1.96 s, 2.06 and 2.00 s. An hour
  earlier (`small7.log`) the direct path read 1.22 s and 2.8 G kernel cycles on the same list: the machine's memory
  was in smaller pieces by now (`/proc/buddyinfo`'s line is in `small9.log`), and the paths behind the tape path
  ask for huge pages. tcc reads the same in every hold. The path's user cycles on all of musl went from 5.15 G
  (409 units its own) to 4.18 to 4.40 G.
- **typeof, narrowed after the pull request's first head.** These readings were made with a `typeof` that took a
  type name or an expression. CI's call-graph check refused it (`tape_cc_declarator` to `tape_cc_spec_token` to
  `tape_cc_type_name` and back: the style has no recursion), and `b2bff6935` takes a declared name alone, which is
  every `typeof` musl's units have: the census is the same 397 and 958, the `libc.a`'s checksum the same, and of
  the object oracle's units 11 more than main's compile (9 that clang compiles, with clang's global symbols, and 2
  it rejects), where the wider one compiled the 32 below.
- **Against clang on the repository's own sources.** Of the object oracle's 5,162 units 32 more compile and no
  other object changes. The 23 of those that clang compiles have clang's global symbols (name, kind, binding,
  visibility, defined or not); the other 9 are sources clang has an error for that the path doesn't check (a
  pointer's type, a register variable's address). That comparison found three things the first commit had wrong,
  fixed in the second: an alias attribute before the declaration's type was dropped; an alias names the object's
  symbol, not the C identifier; a `goto *` in a function that takes no label's address is clang's error.

## What is left

- musl: `long double` and complex values (284 units stop there first; `math.h`'s own inline comparisons take
  `long double`, so every unit that includes it needs them), compound literals (59), `#pragma STDC` (15). Until the
  path takes a unit it pays for it twice, and the paths behind it are the ones the machine's memory state slows.
  **`long double` was taken next: [long-double/](long-double/README.md)** has it (1,191 of the 1,355 units by the
  path, all of musl in 0.98 s for tcc's 0.92), with the compound literals the RAD Debugger's work brought in
  between and what the 164 units still left stop at. **Then the bit casts' type names, scalars' compound
  literals and the driver's order: [type-names/](type-names/README.md)**, 1,242 units by the path and all of musl
  in 0.82 s, ahead of tcc. **Lua's own test suite on the interpreter the path builds:
  [lua-suite/](lua-suite/README.md)**: it passes in both of its modes after a fix to wrong code its complete mode
  found (a statement expression's `if` or `do` under a value held in a register; 305 of 516 generated shapes
  differed from clang's on `main`). **Random functions against clang: [random-functions/](random-functions/README.md)**:
  four generators, 13,600 functions that agree with clang after a second fix (fixed registers evicted in a row: a
  128-bit multiplication, a record's copy, a clear). **SQLite's own tests on the path's object:
  [sqlite-tests/](sqlite-tests/README.md)**: the shell's CLI tests, the Tcl suite's subset and its full permutation
  (1,451 scripts, a million tests) pass on it as on clang's, after one missing builtin (`__builtin_isnan`); the
  first run had passed as Tier 0's binary, since a command that links ignores `--tape`.
- The predefined macros: about 130 K of an empty unit's 363 K user cycles are their 414 definitions, some 300
  cycles each where the direct path's take 50 (`empty.log`: `fast_pp_handle_directive` 9.7% of its 214 K).
  `defclock.log` (`scripts/clockpatch.py`, `defclock.sh`: finer section clocks on `sqlite3.c`, 26 ticks a reading,
  1.32 cycles a tick) has the steps of a `#define` there: 5,786 of them, 4,264 read by the simple reader at 102
  ticks, 1,522 through the line's lexer at 528 and 152 more to build, 17 to add.
- The kernel's share of a small unit: 1.0 M cycles of the 409 units' 1.9 M each, where `buster --version` alone is
  0.23 M.
