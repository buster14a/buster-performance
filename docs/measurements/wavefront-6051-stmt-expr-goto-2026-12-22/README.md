# Wavefront: a goto out of a statement expression (buster#6051)

Main `d1aafdc8d` (the merge base) against buster#6069's `ab3d44780`.

- **Host:** Ryzen 7 9700X (`benchpress`), under `exclusive.sh`, one hold a unit, pinned to CPU 2.
- **Binaries:** built in a cloud container with the pinned clang 23.1.4 and the znver5 host flags (`build.sh`), then
  stripped. `hashes.txt` has their SHA-256. `wf_bench --check-placements` passed for both sets.
- **Run:** `gate.sh`: `wf_bench --pair --reps 25 --copies 4`, arms main, head and main-again (the A/A control).

Means of the copies' after-itself medians; ratios are to main:

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 9.314 ms | 0.9926 | 0.9916 | 4.24% |
| `sqlite3.c` | p16 | 9.196 ms | 1.0025 | 1.0002 | 0.61% |
| `sqlite3.c` | p32 | 9.179 ms | 1.0031 | 1.0015 | 0.35% |
| `sqlite3.c` | p48 | 9.195 ms | 1.0006 | 1.0003 | 0.19% |
| `sqlite3.c` | p1040 | 9.190 ms | 1.0040 | 1.0010 | 0.21% |
| `sqlite3.c` | mean | | 1.0006 | 0.9989 | |
| `shell.c` | p0 | 3.361 ms | 1.0053 | 1.0027 | 0.65% |
| `shell.c` | p16 | 3.355 ms | 1.0027 | 1.0027 | 0.58% |
| `shell.c` | p32 | 3.350 ms | 1.0036 | 1.0056 | 0.29% |
| `shell.c` | p48 | 3.357 ms | 1.0093 | 1.0012 | 0.20% |
| `shell.c` | p1040 | 3.345 ms | 1.0078 | 1.0024 | 0.30% |
| `shell.c` | mean | | 1.0057 | 1.0029 | |

The 1% gate holds at every placement; the largest head ratio is `shell.c` at p48, 1.0093. The means are 0.17% (`sqlite3.c`)
and 0.28% (`shell.c`) above the control's.

| Unit | Counter (`perf stat -r 10`, p0) | main | head |
| --- | --- | --- | --- |
| `sqlite3.c` | `instructions:u` | 103,902,073 | 103,935,556 (+0.032%) |
| `sqlite3.c` | `branch-misses:u` | 658,761 | 659,978 |
| `shell.c` | `instructions:u` | 35,990,168 | 35,997,814 (+0.021%) |
| `shell.c` | `branch-misses:u` | 215,575 | 215,935 |

Main's and head's objects are identical in every run.

## Earlier heads

`earlier-heads/` has the runs of three earlier versions of the change. Each was measured once.

| Version | Main | Largest head ratio | What changed next |
| --- | --- | --- | --- |
| `dd6f43f18` | `2f5b6515f` | 1.0105 (`sqlite3.c` p32) | labels found by walking statements |
| `573c127fc` | `d1aafdc8d` | 1.0102 (`shell.c` p1040) | the new fields moved out of `WfEngine`'s hot ones |
| not committed | `d1aafdc8d` | 1.0099 (`sqlite3.c` p32) | no per-function writes, and no pop code in the return path |

`function-sizes.py MAIN HEAD` lists the functions whose size differs: it showed `wf_lower_function` 21 bytes and
`wf_lower_function_body_fast` 45 bytes larger before the last step, and 0 and 24 after it.

## Correctness

- `fuzz-gotos.py FIRST LAST ARMS SHOW` compares 30 random functions a seed with clang, and has `wf_objcheck` follow the
  stack pointer on every path of their objects: forward, backward, inner and computed gotos, and returns, in nested
  statement expressions. On seeds 300 to 399 neither of head's compilers has one wrong; `wf_objcheck` rejects all 20 of main's objects from seeds 0 to 19.
- Seed 339 of buster#6035's `fuzz-returns.py` differs from clang 23.1.4 alone: in
  `return (P){i + 1, ({ P v = g; if (i) return v; 4; })};` clang builds the literal and `v` in the same return slot, so `.a`
  is `v`'s. gcc, main and head agree.
- The paths in both are the session's scratch directory.
