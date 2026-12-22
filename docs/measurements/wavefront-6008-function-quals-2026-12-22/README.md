# Wavefront: qualifiers of function types and `restrict` in `_Generic` (buster#6008)

A signature keeps a word for each parameter, its type with the qualifiers behind its pointers, and a type's extras have
`restrict`. Signatures are written for every function a unit calls or defines, so the change was swept for time.

## Time

Ryzen 7 9700X, clang 23.1.4, base buster `33c9b2ee` (main), head `219e9b7a`. Cold `buster-wf-cc` processes, `wf_bench --pair
--copies 4 --reps 9` at the guide's eight placements, head over base after a run of the same file; `wf_bench
--check-placements` found eight distinct ones an arm. Table: `sweep.txt`. Mean 1.0012; the slowest of the 56 cells is 1.0078
(`lnk`, pad 2640). The raw samples are in `pad_N.tar.xz`; `scripts/tab.py PAD...` makes the table from them.

`insn.txt` (`scripts/insn.sh`, pad 0): head runs 0.08% to 0.17% more user instructions, which write and mask the words.

## Correctness

`scripts/gen.py SEED N` (from `wavefront-5959-type-extras-2026-12-22`, with `restrict` added) and `scripts/genf.py SEED N`
(function types) write C files that ask `_Generic` for a type and its near neighbours. `scripts/run.sh GEN "DRIVER" "SEEDS" N NAME`
compares them with clang 23:

| files | checks | wrong, base | wrong, head |
| --- | ---: | ---: | ---: |
| `run.sh gen.py buster-wf-cc "1 2 3 4" 500` | 16,757 | 2,462 | 249 |
| `run.sh genf.py buster-wf-cc "1 ... 20" 105` | 18,691 | 13,565 | 65 |

- `gen.py`: the 249 have a four-pointer type, or reach their type through one (`*&x`, `(&x)[0]`). 131 of them are right on the
  base, which had one more level of `volatile` and of `const`.
- `genf.py`: 28 have four or five pointers; 37 are functions whose result points to an array or a function (buster#6041).
  One of the 28 is right on the base: `*pp`, for a pointer to a function pointer whose result has three pointers.
- Seeds 6 and 14 of `genf.py` are refused by both (buster#6041's last case) and not counted.
