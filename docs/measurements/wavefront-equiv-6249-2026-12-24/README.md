# `wf_equiv`: our machine code against clang's, and how far its proofs can be trusted (buster#6249)

`wf_equiv` compares the code of `buster-wf-cc` and `buster-wf-opt` with clang's at `-O0`, function by function, for every
input. These are the counts of the gate `equiv` on 2026-12-24, at `27d4066` (buster#6289, on `main`'s `98cfd65`). No
throughput claim: no compile runs the checker, and the compilers' sources are unchanged.

| 15,355 functions a compiler | `buster-wf-cc` | `buster-wf-opt -O2` |
| --- | ---: | ---: |
| proved | 11,419 | 11,436 |
| proved to 3 turns | 1,449 | 1,462 |
| proved to fewer turns | 369 | 348 |
| wide (buster#6255) | 100 | 99 |
| order | 94 | 130 |
| undefined | 5 | 5 |
| differs, each with a reason or an issue | 65 | 46 |
| undecided | 1,854 | 1,829 |

Up to 3 turns, that is 82.9% and 82.3% of SQLite's functions, 93.5% and 92.8% of Lua's, 89.0% of musl's, 79% of RAD's, 92% and
95% of c-testsuite's and 81% of the value fixtures'. Of the undecided, 466 for each compiler have a `long double` or `_Float128`
argument or result.

| Machine | clang | Gate | Whole run with builds |
| --- | --- | ---: | ---: |
| 9700X | 23.1.4 (CI's) | 21.6 s | 36.2 s |
| 4-CPU cloud container, Intel at 2.1 GHz, beside another job | 23.1.8 (Ubuntu's) | 94.5 s | 131.8 s |

Both machines print the same verdicts (`logs/`), and so do 1 and 4 workers.

## Is a proof right?

**Random functions** (`fuzz/`). A generator writes C functions and copies of them, 7 in 8 of which have one change. clang at
`-O0` compiles the original, and clang at `-O0` or `-O1`, `buster-wf-cc` or `buster-wf-opt` the copy. `wf_equiv` judges each
pair, and then a program calls both functions of the proved pairs with 20,000 random inputs, compares results, memory and the
arguments of calls, and stops at the first difference.

| Generator | Runs | Pairs proved | Behaved differently | What it led to |
| --- | ---: | ---: | ---: | --- |
| 1: integers, memory, loops, calls | 200 | 14,180 | 3 | A dead division that traps counted as harmless |
| 2: also structs, bit-fields, `double`, switches, static locals | 240 | 9,746 | 1 | A byte copied straight from memory was taken for one that nobody had set |
| 2 | 320 | 13,406 | 0 | Reading the 33 proofs in the gate's set that leave out undefined bits: locals of a frame aligned to more than 16 bytes were misplaced, and no alignment was compared |
| 3: signatures, structs by value, variadic calls | 240 | 6,754 | 0 | |
| 4: also over-aligned locals, struct copies, unions, tables, `memmove`, atomics | 280 | 9,231 | 1 | Of two locals of one size, the smaller alignment was asked for |
| 4 | 200 | 6,529 | 0 | (The run's output has 2 where a table's difference was reported on its own line, which the script then learned.) |
| 5: also 128-bit integers, conversions, larger switches, computed `goto`, variadic functions | 280 | 8,789 | 0 | |
| 2 to 5, new seeds (`runs-1.txt.xz`) | 640 | 19,875 | 0 | |
| 2 to 5, new seeds, after more changes (`runs-2.txt.xz`) | 480 | 15,039 | 0 | |

All four gaps are fixed, each with a pair in the self-test that the old rule got wrong. In the 640 runs, of 4,800 unchanged
functions compiled by our two compilers, 28 are called different and none behaves so. Mostly our code reads 8 bytes
where clang narrowed the load to the 1 to 4 that count.

**Instructions.** The self-test runs every form of instruction that occurs in the gate's code, with its real bytes, on
the processor: 2,641 forms, on an Intel Xeon and on the 9700X.

**Mistakes planted in the rules** (`checks/mutrules.py`): all 33 are noticed by the self-test, one of them by not ending.

**Mistakes planted in our code for Lua** (`checks/mist.py`, `planted-lua.tsv.xz`): one in each of 2,057 functions that were proved.
1,447 differ, 44 differ in order, 326 are undecided, 7 hold for fewer turns, and 233 stay proved. All 233 were read. Most
load a value that the register already holds, or touch bits that nothing reads. Four (`dumpInt`, `loadInt`, `computesizes`,
`packint`) would show after more than 3 turns of a loop, and their verdict is `proved to 3 turns`. Reading them found one more
gap: with the `movl $0, %eax` before `fprintf` left out, `%al` was the low byte of a string's address, which the checker had
placed at a round number. The rule now goes by what was last written to `%eax`.

## Would it have caught bugs?

- **The compilers of 22 December** (`5378fad`), on the 1,792 units that the gate had before `atomic_paths`: 393 differences
  that aren't in `known.tsv` (332 of `buster-wf-cc`, 61 of `buster-wf-opt`), among them musl's `lsearch`, `lfind` and
  `if_nameindex` (buster#5560). `lfind` really missed an element that was there, while every gate passed.
- **Recent reports** (`checks/known-bugs.tsv`): it flags all 28 that were picked before the tool was written: 16 whose program
  runs wrong, and 12 snippets that can't run alone. Of 13 others, which the prototype had not flagged, it flags 9. The four
  left are buster#6028, #6181, #6183 and #6230, the last one a missing `volatile` read.

## Files

- `logs/`: the gate's output on both machines.
- `fuzz/fz1` to `fz5`: the generators, their test programs and `run.sh SEED COUNT HOW`; `mixed.sh` runs one of them. The paths
  in them are the session's. `runs-1.txt.xz` and `runs-2.txt.xz` have one line a run.
- `checks/`: the planted mistakes, the scripts for the known reports, and their results.

---
Agent session: [private session](https://claude.ai/code/session_01TiDLnscv2MBwV6kFktbX6i)
Model: Anthropic / claude-opus-5-6
