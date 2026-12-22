# Host flags that match the start check (buster#5827, M2 of #5672), 2026-12-22

[buster#5867](https://github.com/buster14a/buster/pull/5867) builds the shipped executables with `host_isa.h`'s features and
`-mtune=znver5` in place of `-march=znver5`. Ryzen 7 9700X, pinned clang 23.1.4, cold processes, one lock hold a cell.

- **Base:** main `ebea2cba`, `-march=znver5`. **Head:** `421861cb`, the pull request merged with that main, its own flags.
- **`same`:** the base's binary again as a third arm, the same-copy control. Four fresh copies an arm.
- Ratios are to base, below 1 faster: means of the copies' medians.

**Result: every cell is within 1%, and `pause` in place of `mwaitx` costs `buster-ld` nothing that this resolves.**

## `buster-wf-cc`, placements 0, 48 and 1040 (`wf_bench --pair --copies 4 --reps 13`)

| Corpus | 0 | 48 | 1040 | mean | `same` at each | widest copies' spread at each |
| --- | ---: | ---: | ---: | ---: | --- | --- |
| `sqlite3.c` | 0.9975 | 1.0001 | 0.9992 | 0.9989 | 1.0001, 1.0019, 1.0006 | 1.0%, 0.3%, 0.3% |
| `shell.c` | 0.9992 | 0.9996 | 1.0004 | 0.9997 | 1.0034, 0.9990, 1.0006 | 1.2%, 0.4%, 0.2% |
| Lua | 1.0038 | 1.0026 | 0.9995 | 1.0020 | 1.0027, 1.0006, 1.0008 | 0.2%, 0.6%, 0.4% |
| `raddbg_main.c` | 0.9988 | 1.0001 | 1.0036 | 1.0008 | 0.9998, 1.0007, 1.0005 | 0.4%, 0.3%, 1.3% |
| `radbin_main.c` | 0.9995 | 1.0037 | 0.9980 | 1.0004 | 1.0003, 1.0012, 0.9982 | 0.4%, 0.6%, 1.2% |
| `lnk.c` | 0.9994 | 1.0029 | 0.9990 | 1.0004 | 1.0017, 0.9995, 0.9986 | 0.4%, 0.7%, 0.4% |
| musl | 0.9957 | 1.0026 | 1.0052 | 1.0012 | 0.9973, 1.0004, 1.0025 | 0.3%, 0.7%, 0.7% |

Mean of the 21 cells 1.0005. One slower cell is outside the copies' spread: Lua at placement 0, +0.38% against 0.21%, where
the control itself reads +0.27%.

## `buster-wf-opt --wf-opt -O2`

| Corpus | 0 | 48 | 1040 | mean | `same` at each | widest copies' spread at each |
| --- | ---: | ---: | ---: | ---: | --- | --- |
| `sqlite3.c` | 1.0006 | 1.0036 | 1.0024 | 1.0022 | 0.9979, 1.0021, 1.0026 | 0.5%, 1.7%, 1.9% |
| Lua, 31 units | 1.0033 | 1.0014 | 1.0015 | 1.0021 | 0.9990, 1.0001, 1.0022 | 0.8%, 0.5%, 1.1% |
| musl, 1,268 units | 0.9952 | 0.9979 | 1.0032 | 0.9988 | 0.9975, 0.9969, 1.0029 | 1.2%, 1.3%, 1.0% |

## `buster-ld` (`scripts/ldbench.py`, 61 rounds; one placement)

Wall time of whole links, `head` with `same` in brackets. Outputs are byte-identical.

| Link | 1 lane | 4 lanes | 8 lanes | default |
| --- | ---: | ---: | ---: | ---: |
| trivial static program | 1.006 (0.997) | 0.999 (1.010) | 0.994 (0.993) | 1.005 (0.993) |
| SQLite's shell, static, `-g` | 1.005 (0.999) | 1.005 (1.002) | 1.003 (1.002) | 1.004 (0.996) |
| 201 generated objects, `-g` | 0.991 (0.998) | 0.995 (0.996) | 0.997 (0.998) | 0.995 (1.000) |
| `raddbg_main.o`, `-O0 -g` | 0.998 (1.001) | 0.994 (0.996) | 0.977 (0.998) | 0.988 (0.999) |

CPU time is 0.978 to 1.009 of base. The copies' spread is in `log2/ld_*.txt`; `buster-ld` wasn't swept over placements, and
one placement can move a linker by more than the differences here.

## Objects

`log2/objid-*.txt`, `log2/optid.txt`: `buster-wf-cc` and `buster-wf` write 1,374 identical objects over the seven corpora each;
`buster-wf-opt --wf-opt -O2` 1,304, and refuses the same 70 units with the same message.

## What the flags change, and what merged later

`scripts/function-diff.py` compares functions' instruction sequences with constants masked. On the timed revision the flags
change 6 of `buster-wf-cc`'s 1,068 functions and 7 of `buster-wf-opt`'s 1,109. On `0bdf50d2`, the pull request merged with a
later main, 5 of 1,100 and 6 of 1,140; the hot ones, `wf_intern_batch_t1l` and `wf_parse_ints_batch`, are in both. That later
revision itself was not timed.

## Hosted Intel CPUs

`intel-hosted-runs.txt`, by `scripts/intel-5827.yml`: on Xeon Platinum 8573C and 8370C runners the new flags pass
`wf_gates`' build and ctest gates and 12 of 12 static `buster-ld --lanes=4` links. A `-march=znver5` `buster-ld` on the same
runners passes 12 of 12 on one lane and 0 of 12 on four. The file's "old buster-wf-opt: exit 127" is a missing file, not a
crash: the build gate had refused `buster-ld` before it linked that driver.

## Files

`queue-first-run.txt` is a first run against main `c03ccb0`, stopped when main's engine changed; no number here is from it.
