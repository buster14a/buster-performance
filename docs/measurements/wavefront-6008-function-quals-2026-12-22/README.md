# Wavefront: qualifiers of function types and `restrict` in `_Generic` (buster#6008)

A signature keeps a word for each parameter, its type with the qualifiers behind its pointers, and a type's extras have
`restrict` and every pointer level. Signatures are written for every function a unit calls or defines, and extras for every
declaration, so the change was swept for time.

## Time

Ryzen 7 9700X, clang 23.1.4, base buster `495924c6` (main), head `a3d146bd`, whose engine `12acd72c` leaves as it is. Cold
`buster-wf-cc` processes, `wf_bench --pair --copies 4 --reps 9` at the guide's eight placements, head over base after a run of
the same file; `wf_bench --check-placements` found eight distinct ones an arm. Table: `sweep.txt`. Mean 1.0032. The slowest of
the 56 cells is 1.0137 (Lua, pad 3696), the only one above 1.01; every input's mean is 1.0039 or less. The raw samples are in
`pad_N.tar.xz`; `scripts/tab.py PAD...` makes the table from them.

Pad 3696 again, with eight copies (`pad-3696-again.txt`): Lua 1.0151 with every copy between 1.01 and 1.02, SQLite 1.0069, for
copies' spreads of 0.4% and 0.5%. So the cell repeats and isn't noise. It is that layout's: Lua reads 0.9997 at the shipping
one and 1.0046 at most at the other six.

`insn.txt` (`scripts/insn.sh`, pad 0): head runs 0.21% to 0.37% more user instructions, in 1.4% fewer to 0.1% more user
cycles. Two variants in the same hold were no better and were dropped: `v1`, one shared copy of `wf_param_words`, and `v2`,
which also leaves out a mask in `wf_tyex_code`.

## Correctness

`scripts/gen.py SEED N` (from `wavefront-5959-type-extras-2026-12-22`, with `restrict` added) and `scripts/genf.py SEED N`
(function types) write C files that ask `_Generic` for a type and its near neighbours; `DEEP=3` adds up to three pointers.
`scripts/run.sh GEN "DRIVER" "SEEDS" N NAME` compares them with clang 23, and `scripts/reg.sh NAME BASE HEAD` lists the checks
that are right with BASE and wrong with HEAD:

| files | checks | wrong, base | wrong, head | right on base, wrong on head |
| --- | ---: | ---: | ---: | ---: |
| `gen.py`, seeds 1 to 4, 500 | 16,757 | 2,462 | 0 | 0 |
| `genf.py`, seeds 1 to 20, 105 | 18,691 | 13,565 | 37 | 0 |
| `DEEP=3 gen.py`, seeds 11 to 13, 500 | 21,035 | 5,436 | 0 | 0 |
| `DEEP=3 genf.py`, seeds 31 to 60, 35 | 9,147 | 7,080 | 46 | 0 |

What is wrong on the head is a function whose result points to an array or a function (buster#6041). Some seeds of `genf.py`
are refused by both (buster#6041's last case) and not counted.

`first-head/` is the PR's first head, `219e9b7a`, which took a level from `const` and `volatile` to make room for `restrict`:
132 of the first two rows' checks were right on the base and wrong there.
