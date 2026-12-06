# The typed-stream validator's scalar route: its reach, and two pre-checks (#3450)

2026-12-06. [buster14a/buster#3450](https://github.com/buster14a/buster/issues/3450), Phase D of
[#2924](https://github.com/buster14a/buster/issues/2924): `tier0_validate` runs a vector path
(`tier0_validate_accepts`) and leaves every stream it doesn't take to the scalar validator
(`tier0_validate_scalar_entries`). The issue's census read the code and listed vectors, masks, tail calls and the
vector path's limits as that route's reach. This record counts it on real functions, and measures the change that
followed from the count.

## What reaches the scalar validator

`census/census.patch` (against main `9d6a81453`, not for merge) counts each `tier0_validate_entries` call by its
outcome, into a file `BUSTER_CENSUS` names, and the first place the vector path refused a stream the scalar validator
then took. `census/corpus.sh` compiles `sqlite3.c`, Lua 5.4.8's units and musl's units (the CI corpus) with
`-c --lanes 1`; `census/read.py` prints the counters. Develop build, in the session's container: the counts don't
depend on the machine.

`-c --tier1` (`census/tier1-main.txt`, `census/tier1-main-reasons.txt`), 13,222 validated functions:

| Outcome | Functions | Typed entries |
| --- | ---: | ---: |
| Taken by the vector path | 12,210 | 1,328,271 |
| Left for vectors (`Tier0Function.vectors`) | 10 | 3,972 |
| Left by the tables' pre-checks (`tier0_scan_tables`), valid | 990 | 13,573 |
| of those, by `tier0_scan_arguments` | 838 | 8,860 |
| of those, by `tier0_scan_locals_valid` | 152 | 4,713 |
| Left by the first pass's kinds and classes (an X86 entry, a tail call, a vector's class), valid | 12 | 88 |
| Left for masks alone, tail calls' rows, too many entries, or invalid | 0 | 0 |

So 1,012 functions took the scalar validator after a failed vector attempt, and 990 of them for a pre-check, not for
anything the block scan can't do:

- **838: an asm body's row** (#1839). Every refused argument was in `rax` (704 of class U64, 134 of class I32): musl's
  syscalls, whose template takes the number in `rax` and the fourth to sixth arguments in `r10`, `r8` and `r9`.
  `tier0_call_valid` allows an asm body's arguments any general register but `rsp` and `xmm0` to `xmm15`; the vector
  pre-check allowed every call the callee's argument registers alone.
- **152: a volatile local** (#3310). Every refused local had flags `0x11` (`ADDRESS_TAKEN | VOLATILE`); the vector
  pre-check predates the flag and refused it.

Of the functions the vector path took, 385 (66,783 entries) aren't `plain` and have their tables checked by the scalar
helpers (`tier0_frame_input_valid`, `tier0_calls_valid`, `tier0_validate_tables`): 167 with aggregate arguments and
result objects, 132 with an incoming variadic area, 213 with an aggregate result. That is #3450's other open item.

Tier 0's default path validates few functions in the driver (`census/tier0-main.txt`): 575, of which 84 were left by
the same pre-checks and 1 for vectors.

## The change

[buster14a/buster#4324](https://github.com/buster14a/buster/pull/4324) (`gate/head2.patch`, on main `340a8522a`):
`tier0_scan_arguments` picks the registers by the call's row, `tier0_scan_locals_valid` takes a volatile local whose
address is taken, and the vector path runs the asm bodies' own check (`tier0_asm_bodies_valid`), whose pass over the
entries now goes 64 kinds at a time. With it (`census/tier1-head.txt`, the same acceptance rules in an earlier form of
the patch) the vector path takes 13,200 of the 13,222 functions and leaves 22: the 10 with vectors and the 12 with a
kind or class it doesn't take. The 1,371 objects of the three corpora are the same bytes as main's.

## Time on the 9700X

`gate/gate.sh`, under the host's lock, pinned to CPU 2, Release builds by `gate/mk.sh` (clang 23.1.4, Linux
6.18.50-2-lts; the compilers' SHA-256 in `gate/compiler-*.sha256`): `tier0_validate` per typed entry
(`benchmark-backend-source --only validate` on each corpus's Tier 0 streams, `benchmark-backend --only validate` on the
generated programs; each figure a 21-pass median), main and head in turn, five rounds. `gate/g2` is main against the
merged form (`head2`); `gate/g1` is main against the first form (`head`), which read each call's body in one loop for
every function.

Medians of the five rounds, and their range (`g2`):

| Corpus | Functions | By the vector path alone, main → head | ns per entry, main | ns per entry, head | Instructions per entry, main → head |
| --- | ---: | ---: | ---: | ---: | ---: |
| musl | 2,756 | 2,235 → 2,682 | 3.08 (3.07–3.24) | 2.92 (2.90–3.02) | 53.31 → 49.73 |
| `sqlite3.c` | 2,668 | 2,662 → 2,663 | 2.15 (2.12–2.28) | 2.14 (2.13–2.16) | 32.32 → 32.43 |
| Lua | 1,096 | 1,095 → 1,096 | 2.44 (2.41–2.53) | 2.44 (2.42–2.47) | 47.33 → 47.53 |
| Generated programs | 2,008 | 2,008 → 2,008 | 2.62 (2.61–2.63) | 2.57 (2.56–2.57) | 38.24 → 38.28 |

musl's validation is 5% faster: 447 more of its functions are validated once, by the vector path. On the corpora
without asm bodies the time is the same within the runs' spread; the instruction count rises 0.1% to 0.4% (about 16
instructions a function on `sqlite3.c` and Lua: the volatile flag's mask, the test for asm bodies, and the choice of
the arguments' loop). Main's compiler ran in two modes in both gates (two of five rounds 4% to 6% slower on each source
corpus, in different rounds of each gate); head's didn't.

## Files

- `census/`: `census.patch`, `corpus.sh`, `read.py`, and the counters as text.
- `gate/`: `mk.sh`, `gate.sh`, `chain1.sh`, `chain2.sh`, the two patches, the base commit, the compilers' hashes, and
  each run's output (`g1`, `g2`: `CORPUS-NAME-ROUND.txt`).
