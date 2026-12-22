# Wavefront: functions inside other declarators and `__typeof__` of a function (buster#6041, #6042, #5960)

buster PR #6072 sends every nested declarator to one reader and gives `__typeof__(f)` the function's type. Members, locals,
typedefs and file-scope declarations go through the changed code in every compile, so it was swept for time.

## Time

Ryzen 7 9700X, clang 23.1.8. Head is buster `6b54cb10`; base is #6049's `12acd72c` merged with `main` at `2f5b6511`. Cold
`buster-wf-cc` processes, `wf_bench --pair --copies 4 --reps 9` at the guide's eight placements (`BUSTER_WF_HOT_PAD_BYTES`
and `wf_pad.o` alike), head over base after a run of the same file; `wf_bench --check-placements` found eight distinct ones
an arm. Table: `sweep.txt`. Mean 1.0003; every input's mean is within 0.13% of 1; the slowest of the 56 cells is 1.0092
(musl at the shipping placement), the fastest 0.9909 (Lua, pad 3696). The raw samples are in `pad_N.tar.xz`;
`scripts/tab.py PAD...`, run where they are unpacked, makes the table.

User instructions at the shipping placement (`insn.txt`): 0.03% to 0.15% fewer on all seven inputs.

## Correctness

`scripts/genf.py SEED N` is `wavefront-6008-function-quals-2026-12-22`'s generator of function types with one new switch:
`NEST=K` makes results pointers to arrays or functions, up to K inside one another. `gen.py` is unchanged. `scripts/run.sh GEN
"DRIVER" "SEEDS" N NAME` compares the driver's `_Generic` answers with clang's:

| files | base: checks, wrong, files refused | head: checks, wrong, files refused |
| --- | ---: | ---: |
| `genf.py`, seeds 1 to 20, 105 | 17,023, 40, 4 | 21,243, 0, 0 |
| `DEEP=3 genf.py`, seeds 31 to 60, 35 | 8,991, 46, 5 | 10,790, 0, 0 |
| `gen.py`, seeds 1 to 4, 500, and `DEEP=3`, 11 to 13 | 37,792, 0, 0 | 37,792, 0, 0 |
| `NEST=1 genf.py`, seeds 201 to 230, 35 | 359, 24, 29 | 10,787, 9, 0 |
| `NEST=2 genf.py`, seeds 101 to 130, 35 | 0, 0, 30 | 10,791, 37, 0 |

No check that is right on the base is wrong on the head. The head's 46 all have a type eight or more pointers deep, which
the type word and the extras can't record (buster#6077).

`scripts/ident.sh` compares objects: 2,008 of 2,011 are identical. `shell.c` and the fixtures `high_fn_arg.c` and
`paren_declarators.c` differ, in calls through nested pointers whose parameter types are now known.
