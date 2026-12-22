# Wavefront: character arrays from parenthesized string literals (buster#5892)

Main `7407a4002` against the fix merged with it, buster `f8fe298bd`.

- **Host:** Ryzen 7 9700X (`benchpress`), under `exclusive.sh`, one hold of 41 s, pinned to CPU 2.
- **Binaries:** built in a cloud container with the pinned clang 23.1.4 (`build.sh`: the `buster-wf-cc` flags of
  `docs/commands/wavefront.md`, `-DBUSTER_WF_HOT_PAD_BYTES=N` and `wf_pad.o` with the same N linked first). `hashes.txt`
  has their SHA-256. `wf_bench --check-placements` passed for both sets.
- **Run:** `gate.sh`: `wf_bench --pair --reps 25 --copies 4`, arms main, head and main-again (the A/A control).

Means of the copies' after-itself medians; ratios are to main:

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 9.185 ms | 0.9988 | 1.0024 | 0.56% |
| `sqlite3.c` | p16 | 9.147 ms | 1.0007 | 1.0005 | 0.38% |
| `sqlite3.c` | p32 | 9.165 ms | 0.9979 | 1.0010 | 0.28% |
| `sqlite3.c` | p48 | 9.141 ms | 1.0033 | 1.0010 | 0.27% |
| `sqlite3.c` | p1040 | 9.146 ms | 1.0053 | 1.0008 | 0.20% |
| `shell.c` | p0 | 3.338 ms | 1.0040 | 1.0048 | 0.23% |
| `shell.c` | p16 | 3.333 ms | 1.0007 | 1.0037 | 0.17% |
| `shell.c` | p32 | 3.336 ms | 0.9995 | 1.0047 | 0.22% |
| `shell.c` | p48 | 3.332 ms | 1.0038 | 0.9999 | 0.48% |
| `shell.c` | p1040 | 3.328 ms | 1.0042 | 1.0050 | 0.32% |

Mean over the placements: `sqlite3.c` 1.0012 (control 1.0011), `shell.c` 1.0024 (control 1.0036). The largest is
`sqlite3.c` at p1040, 1.0053, where one of head's four copies read 1.0143 and the other three 1.0000 to 1.0048.

| Unit | Counter (`perf stat -r 10`, p0) | main | head |
| --- | --- | --- | --- |
| `sqlite3.c` | `instructions:u` | 104,049,117 | 104,057,273 (+0.008%) |
| `sqlite3.c` | `branch-misses:u` | 660,545 | 660,630 |
| `shell.c` | `instructions:u` | 36,170,216 | 36,172,672 (+0.007%) |
| `shell.c` | `branch-misses:u` | 216,243 | 216,833 |

`size` reports 4,160 bytes more text, read-only data included. Both arms' objects are identical in every run.

## Correctness, in the container

- **`run.sh` over `cases.txt`:** 112 declarations, each compiled with its literals in parentheses and bare. On main
  108 pairs disagree (63 give another object with no message, 45 are refused); with the fix 7 do, all function bodies
  whose frame size follows the body's token count (`matrix-main.txt`, `matrix-head.txt`). Clang refuses
  the parenthesized form of one case, a designated flexible array member, which gcc and the fix take.
- **`objcmp.sh`:** the objects `wf_gates --keep-tmp` built with each side's drivers. Of 1,918, one differs: the RAD
  Debugger's `radlink`, in 3 bytes of its `__TIME__` (`objcmp.txt`).
