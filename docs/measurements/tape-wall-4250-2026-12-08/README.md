# -Wall on the tape path (#4250), 2026-12-08

[buster#4250](https://github.com/buster14a/buster/issues/4250), #4243's step 2, in
[buster#4577](https://github.com/buster14a/buster/pull/4577): a command whose warning options are `-Wall` goes to the
tape path's -Wall variant (`c_tape_w.c`), which leaves wherever the full pipeline would print. Its gates:

- **G1:** with `-Wall`, the tape path is faster than the full pipeline on `sqlite3.c`, Lua's units, musl's units and
  an empty unit, on the 9700X under its lock; the code it writes is not slower.
- **G2:** the plain `-c` compile's instruction count doesn't move.

Trees: base `e5cd1edc` (main), head `7e70c86d` (the PR), each cloned and built with `./build.sh --config Release` on
the 9700X (`scripts/setup.sh`, `results/build-*.log`). Every compile is pinned to CPU 2 (`taskset -c 2`), each step
one run under `exclusive.sh` with `EXCLUSIVE_OWNER=4250-claude`. Outputs went to the host's btrfs, A's and B's under
names of their own (`scripts/lists.sh`).

## G1: holds on all four

`abrun.c` (#3817's, copied) runs list A, then list B, a warm-up round and then the counted rounds, and prints each
round's time and the medians (`scripts/measure.sh`, `results/g1-*.txt`). A is `-Wall -c` by default (the -Wall
variant, the full pipeline after it where it leaves), B the same compiles with `--no-tape`, both by the head's
compiler. Medians of 11 rounds (musl 5):

| unit | tape path, `-Wall` | full pipeline, `-Wall` | |
|---|---|---|---|
| the empty unit | 192 us | 466 us | -58.9% |
| `sqlite3.c` | 21.0 ms | 144.9 ms | -85.5% |
| Lua 5.4.8's 33 units | 43.7 ms | 123.5 ms | -64.6% |
| musl's 1,355 units | 1,138 ms | 1,907 ms | -40.3% |

A is faster in every round. `sqlite3.c`'s A rounds climbed from 16.8 ms (rounds 1-2) to 21.0-21.5 ms (rounds 4-11),
while the host's `/home` was 99% full; the run below, of the same compile, read 15.9 ms in every round.

What the variant leaves (`BUSTER_TEST_TAPE_BAILS`, `results/bails-*.txt`, of abrun's warm-up round and one counted
round, so each unit is listed twice): nothing of the empty unit and `sqlite3.c`; Lua's `ldump.c`
(`-Wsizeof-array-decay`, on by default, which the plain path leaves for too); 279 of musl's units:

| units | reason |
|---|---|
| 246 | an operator's precedence clang questions (`-Wshift-op-parentheses`: `endian.h`'s `__bswap32(__x)+0ULL<<32`; #4403's reporting variant takes it without `-W` options, not yet with them) |
| 9 | a name that isn't a constant inside a type's constant |
| 9 | && inside \|\| without parentheses (`-Wlogical-op-parentheses`, -Wall's) |
| 3 | inline assembly the path doesn't know |
| 3 | a parameter of a type the path doesn't pass |
| 2 | an assignment of a name to itself (`-Wself-assign`: `regcomp.c` and `strsignal.c`, through a macro, which clang doesn't count: the variant is wider here) |
| 2 | a string literal added to or compared, or an address compared with null |
| 2 | a function declared without a prototype and with parameters |
| 1 | an if whose body's if has the else it could mean |
| 1 | a condition that is an assignment, or an == in parentheses |
| 1 | a block's object its scope only sets (`-Wunused-but-set-variable`, -Wall's) |

**The code.** Where the variant writes a unit, its object is the plain unit's byte for byte (`test-tape` checks every
case, and `sqlite3.c`'s and Lua's objects were compared), so its code is the plain `-c`'s.

## What -Wall costs the path

`scripts/wallcost.sh`, `results/cost-*.txt`: A the head's plain `-c` (the plain tape unit), B its `-Wall -c` (the
variant), the same harness, medians of 11 rounds:

| unit | plain `-c` | `-Wall -c` | |
|---|---|---|---|
| `sqlite3.c` | 14.43 ms | 15.94 ms | +10.5% |
| Lua 5.4.8's 33 units | 45.10 ms | 45.97 ms | +1.9% (`ldump.c` leaves in both) |

## G2: unchanged

`measure-compile --runs 3` of the plain `-c` of `sqlite3.c` by the base's and the head's compilers, in turn, five rounds
each (`results/g2-*.txt`). User instructions of the default runs, median of 15: base 174,196,254 (174,196,200 to
174,196,287), head 174,196,263 (174,196,223 to 174,196,293); the rounds' median cycles 72.4-73.2 M at the base and
71.9-72.7 M at the head. The plain `c_tape.c` object's code is the same instruction for instruction at both (the
variant's hooks are `((void)0)` outside `c_tape_w.c`).
