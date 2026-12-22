# Wavefront: assignments as operands (buster#5751)

Main `2f5b651` (the merge base) against the branch `claude/clever-shannon-s783ph` at `a1a9fa6`. The commit after it changes
only the list of known Csmith failures: its compiler source is the measured one.

- **Host:** Ryzen 7 9700X (`benchpress`), under `exclusive.sh`, four holds, pinned to CPU 2.
- **Binaries:** built in a cloud container with the pinned clang 23.1.4 and the znver5 host flags (`build.sh`), then
  stripped. `hashes.txt` has their SHA-256. `wf_bench --check-placements` passed for each arm's set. The change moves
  `wf_handle_directive` and `wf_warp_inactive_if` by 48 bytes, so read the ratios over the sweep, not one pad's.
- **Run:** `gate.sh`: `wf_bench --pair --reps 25 --copies 4`, arms main, head and main-again (the A/A control).

Means of the copies' after-itself medians; ratios are to main:

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 9.233 ms | 1.0015 | 1.0002 | 0.10% |
| `sqlite3.c` | p528 | 9.215 ms | 1.0009 | 1.0010 | 0.49% |
| `sqlite3.c` | p1056 | 9.207 ms | 1.0001 | 1.0052 | 0.31% |
| `sqlite3.c` | p1584 | 9.211 ms | 0.9979 | 1.0006 | 0.47% |
| `sqlite3.c` | p2112 | 9.240 ms | 1.0028 | 1.0005 | 0.27% |
| `sqlite3.c` | p2640 | 9.200 ms | 1.0036 | 1.0021 | 0.26% |
| `sqlite3.c` | p3168 | 9.180 ms | 1.0009 | 1.0030 | 0.38% |
| `sqlite3.c` | p3696 | 9.189 ms | 1.0000 | 0.9996 | 0.30% |
| `sqlite3.c` | mean | | 1.0010 | 1.0015 | |
| `shell.c` | p0 | 3.354 ms | 1.0050 | 1.0035 | 0.17% |
| `shell.c` | p528 | 3.351 ms | 1.0046 | 1.0026 | 0.02% |
| `shell.c` | p1056 | 3.355 ms | 1.0060 | 1.0009 | 0.38% |
| `shell.c` | p1584 | 3.363 ms | 0.9995 | 1.0006 | 0.75% |
| `shell.c` | p2112 | 3.361 ms | 1.0008 | 1.0019 | 0.21% |
| `shell.c` | p2640 | 3.350 ms | 1.0024 | 1.0016 | 0.40% |
| `shell.c` | p3168 | 3.346 ms | 1.0022 | 1.0020 | 0.03% |
| `shell.c` | p3696 | 3.372 ms | 0.9969 | 0.9980 | 1.57% |
| `shell.c` | mean | | 1.0022 | 1.0014 | |

The 1% gate holds at every placement; the largest head ratio is `shell.c` at p1056, 1.0060.

| Unit | Counter (`perf stat -r 10`, p0) | main | head |
| --- | --- | --- | --- |
| `sqlite3.c` | `instructions:u` | 103,903,104 | 103,877,195 (-0.025%) |
| `sqlite3.c` | `branch-misses:u` | 658,999 | 659,570 |
| `shell.c` | `instructions:u` | 35,990,525 | 35,981,312 (-0.026%) |
| `shell.c` | `branch-misses:u` | 215,335 | 215,928 |

The compiler's `wf_eval_expr` grows from 4,197 to 4,206 bytes. `.text` of the compiled `sqlite3.c` goes from 1,124,937 to
1,124,874 bytes; Lua's `llex.c` from 9,409 to 9,526 (39 register moves, in `(ls->current = zgetc(ls->z)) != c`), `lvm.c`
from 51,231 to 51,132.

## Correctness

Wrong cases against clang 23.1.8 `-O0`; no case is right on main and wrong on the branch.

| Sweep | Cases | main | head |
| --- | --- | --- | --- |
| `sweep-gen.py`: 9 target types, 5 places, 84 operations, 21 contexts, up to 3 operands waiting | 79,380 | 15,113 | 0 |
| `sweep-extremes-gen.py`: `double`, `float`, `_Bool` with extreme right sides (NaN, 2^63 and up, `__int128`) | 25,200 | 6,284 | 300 (all buster#6060) |
| `sweep-deep-gen.py`: 4 to 8 operands waiting | 49,140 | 31,173 | 19,980 (buster#5852) |

The first two main columns were taken at `f28430d`, before the rebase; nothing between it and `2f5b651` touches these paths.
The extreme sweep takes NaNs of either sign as equal: clang contracts `d -= vd * 2`, which flips it.

- `mutants.py` plants 12 faults, one at a time. The fixture `assign_operand.c` catches 10. The other two (`tobool`, `q2fr11`)
  change nothing here: nothing waits in `r11` at the first, and libgcc's helper doesn't write it at the second.
- Csmith, seeds 2001 to 2300, `-O0`: main 3 wrong of 256, head 2, both also wrong on main.
- The scripts name the session's scratch directory.
