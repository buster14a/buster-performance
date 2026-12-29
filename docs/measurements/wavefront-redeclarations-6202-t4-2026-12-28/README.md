# Redeclarations at file scope (buster#6202, T4, buster#6665), 2026-12-28

The wavefront compiler had no rule for a file-scope name that is declared again. buster#6665 adds one, and most of its work is to compare a
function's definition with its prototype: 1,372 times in `sqlite3.c`. This record has what that cost and how the cost was found. The final
sweep comes after the review and gets a directory of its own here.

All times are from `benchpress`, a Ryzen 7 9700X, under its lock.

## Sweeps of `buster-cc` from before the review ended

| Head over base | Report | `sqlite3.c` mean | Slowest placement of all |
| --- | --- | ---: | --- |
| `1f4400d16` over `5f6794715` | `sweep-cc-first/report.md` | 1.0051 | 1.0112, Lua at p528, twice |
| `8e897b542` over `1c4e6c05d` | `sweep-cc-second/report.md` | 1.0062 | 1.0109, `sqlite3.c` at p2112, twice |

Both are over the gate of 1.01. Between them the instructions on `lobject.c`, counted one by one, had gone from +0.18% to +0.10%, and the
times didn't follow.

## Sweeps of `buster-cc` after a review

| Head over base | Report | `sqlite3.c` mean | Slowest placement of all |
| --- | --- | ---: | --- |
| `061352c98` over `e0c6b1fbe` | `sweep-cc-third/report.md` | 1.0038 | 1.0100, musl at p3696: within the gate |
| `bff1619c5` over `02fd8c2d1` | `sweep-cc-fourth/report.md` | 1.0057 | 1.0106, `sqlite3.c` at p1584, twice: over it |

The third was within the gate, but another session found a regression in that head, so it never landed.

## The instructions of the fourth sweep's head, by source line

`sqlite3.c` took 0.529% more instructions than on main, 584,000 of 110.4 million (`scripts/count.sh`, `perf stat`, the same in every run),
with the same page faults and branch misses within 0.6%. Nearly all of them are in the file's declarations: `scripts/cut_bodies.py` cuts
the 2,608 function bodies out of the preprocessed file, and `scripts/step.c` counts how often each address runs then. That took 40
minutes in a container. `scripts/lines.py` gives the counts to source lines, with a build that has `-g1` and the same code, and
`scripts/cmp.py` compares two builds by the text of their lines.

| Where | `bff1619c5` over main | |
| --- | ---: | --- |
| All of the file without bodies | +658,509 | of 15.9 million |
| `wf_declare_fn_by_tokens` | +196,051 | 1,372 calls |
| `wf_lower_tile` | +145,393 | 56 for each definition, in many places: 15 of them for one flag |
| `wf_parse_fn_params_cold` | +85,888 | marks that a list of plain parameters doesn't need |
| Prototypes that are read since the definition is spelled differently | about 150,000 | 46 of them |

`c2b5b19e5` takes 0.370% more than main on `sqlite3.c`, 0.201% on `shell.c` (0.280% before) and 0.207% on Lua (0.255%).

## Where the time went

Cycle samples (`scripts/sample2.sh`, `perf record -e cycles -c 200003` over 4 file copies of each program) by function, in thousands of
cycles for one compile of `sqlite3.c`, which takes 52,700:

| Head | New functions together | `wf_declare_fn_by_tokens` | All, over main |
| --- | ---: | ---: | ---: |
| `fde0ee916` (`samples/sqlite3-fde0ee916.txt`, one placement) | 236 | 139 | 1.0057 |
| `f7412e7f0`, both lists in one vector, four placements | 181 | 118 | 1.0039 (1.0030 to 1.0053) |

- **The comparison waits more than it works.** 190 instructions a call became 135, and 101 cycles became 86. Two misses on the stored
  prototype and the latency of the chain are the rest.
- **314 of the 1,372 prototypes had been read already**, for a call. Those went through a general comparison by types, at about 270 cycles each with everything around it.
  They compare the parameters' words now and keep the binding.
- **Lua's 33 units** at `8716b16bd` (`samples/lua33-8716b16bd.txt`): 1.0047 over four placements, 1.0081 at the slowest. main's own four
  differ by 0.8%, and the head's by 0.06%.

A single placement misled twice here: the unchanged functions move by up to 90 thousand cycles each, more than most new ones cost.
Instructions sampled at a fixed period (`instructions:u`) are right in total and wrong by function, since every run takes the same samples.

## Checks

`scripts/` has the generators that found what the suites didn't. Each compares with clang and gcc and counts what it compared.

| Script | What it makes | Found |
| --- | --- | --- |
| `late_matrix.py` | a function that names a tag, and another kind of the same tag before or behind it, for every way in which a function is read | 380 valid units of 1,000 refused by a head that every suite and a review had passed |
| `lists_rand.py` | programs whose parameter lists declare tags and enumerators, run and compared by what they print | 603 of 1,028 wrong on main |
| `VM=1 lists_rand.py` | the same with sizes that the function's entry computes, and names on both sides of a call | 539 of 1,021 wrong on main, 259 on `061352c98`, none of 8,239 on `a42060c84` |
| `batch_lists.py` | such units together in one process and alone | nothing |
| `seqs.py`, `krs.py`, `pairs.py` | sequences of declarations, old-style definitions, all pairs of declarations | the counts are in the pull request |
| `scopes_rand.py` | functions and objects that blocks declare with linkage, for the third pull request | wrong conversions of a call, on main |
