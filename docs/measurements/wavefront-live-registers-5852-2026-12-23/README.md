# Wavefront: no live register is overwritten (buster#5852)

Main `1ed25b4` (the merge base) against `e3b560c` of `claude/wavefront-5852-live-registers` (buster#6188).

- **Host:** Ryzen 7 9700X (`benchpress`), under `exclusive.sh`, four holds, pinned to CPU 2.
- **Binaries:** built in a cloud container with the pinned clang 23.1.4 and the znver5 host flags (`build.sh`), stripped;
  `hashes.txt` has their SHA-256. Each arm's eight placements are distinct (`wf_bench --check-placements`), but the change
  moves `wf_handle_directive` and `wf_warp_inactive_if` between the arms at every pad, so the check reports a mismatch
  there: read the ratios over the sweep, not one pad's.
- **Run:** `gate.sh`: `wf_bench --pair --reps 25 --copies 4`, arms main, head and main-again (the A/A control).

Means of the copies' after-itself medians; ratios are to main:

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 9.264 ms | 1.0081 | 0.9986 | 0.51% |
| `sqlite3.c` | p528 | 9.251 ms | 1.0008 | 1.0001 | 0.03% |
| `sqlite3.c` | p1056 | 9.274 ms | 1.0015 | 0.9993 | 0.38% |
| `sqlite3.c` | p1584 | 9.272 ms | 0.9991 | 1.0009 | 0.15% |
| `sqlite3.c` | p2112 | 9.277 ms | 0.9969 | 0.9975 | 0.98% |
| `sqlite3.c` | p2640 | 9.254 ms | 1.0024 | 1.0009 | 0.17% |
| `sqlite3.c` | p3168 | 9.271 ms | 1.0033 | 1.0020 | 0.22% |
| `sqlite3.c` | p3696 | 9.254 ms | 1.0024 | 1.0001 | 0.16% |
| `shell.c` | p0 | 3.354 ms | 1.0074 | 1.0047 | 0.08% |
| `shell.c` | p528 | 3.354 ms | 1.0067 | 1.0014 | 0.23% |
| `shell.c` | p1056 | 3.371 ms | 1.0012 | 0.9996 | 0.87% |
| `shell.c` | p1584 | 3.368 ms | 1.0033 | 1.0008 | 0.48% |
| `shell.c` | p2112 | 3.352 ms | 1.0030 | 1.0023 | 0.15% |
| `shell.c` | p2640 | 3.367 ms | 1.0029 | 1.0035 | 0.40% |
| `shell.c` | p3168 | 3.367 ms | 1.0041 | 1.0026 | 0.48% |
| `shell.c` | p3696 | 3.357 ms | 1.0048 | 1.0030 | 0.21% |

The 1% gate holds at every placement. The largest head ratio is `sqlite3.c` at p0, 1.0081, where one of head's four
copies reads 1.0160 and the others 1.0043 to 1.0072.

| Unit | Counter (`perf stat -r 10`, p0) | main | head |
| --- | --- | --- | --- |
| `sqlite3.c` | `instructions:u` | 104,495,361 | 104,680,529 (+0.18%) |
| `sqlite3.c` | `branch-misses:u` | 657,019 | 659,369 |
| `shell.c` | `instructions:u` | 36,164,558 | 36,250,101 (+0.24%) |
| `shell.c` | `branch-misses:u` | 215,229 | 215,018 |

The added instructions are the test for a deep operator in `wf_expr_binop_io_cold`. `wf_eval_expr` keeps its 4,206 bytes.

## Correctness

Wrong cases against clang 23.1.8 `-O0`:

| Sweep | Cases | main | head |
| --- | --- | --- | --- |
| `sweep-deep-gen.py` of `wavefront-5751-assign-operand-2026-12-22` | 49,140 | 19,980 | 0 |
| `sweep-wide-gen.py`, 32 parts | 177,050 | 93,834 | 450 (all buster#6060) |
| `random-gen.py`, seeds 301 to 330, 700 functions each | 21,000 | 12,627 | 2 (buster#6181) |

`mutants.py` plants faults in the fix; its first two patterns needed a second spelling to build. `deep_operand.c` catches
all nine; `fix`, the save of rsi and rdi around `__fixdfti`, needs the harness's own helper (buster c9e7317), as this
libgcc's writes neither. The scripts name the session's
scratch directory.
