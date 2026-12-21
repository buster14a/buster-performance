# Wavefront #5589: pointers to pointers to arrays, main vs head (2026-12-21)

[buster14a/buster#5589](https://github.com/buster14a/buster/issues/5589). Base (A) is buster `e5323c4` (main); head (B)
is `4288a8e` (the fix's commit on `claude/sleepy-goodall-013sci`, whose parent is `e5323c4`).

`measure.sh` is the `1pct` gate script of `opencode-deepseek-1pct-20261221-5659-d323941` with this session's lock
owner: on benchpress (Ryzen 7 9700X), under `exclusive.sh` per run, clang 23.1.4 builds `wf_cc.c` at
`-O3 -march=znver5` for each side, links it behind 0, 512 and 1024 bytes of padding (`wf_pad.c`), and `wf_bench --pair`
times a fresh-process compile of `sqlite3.c` and `shell.c` (`-w -c`) pinned to CPU 2, 49 rounds of 2 runs per arm, in the
orders `aa` (A against itself), `ab` (head as B) and `ba` (main as B). Ratios are B's median over A's.

| unit | pad | aa (control) | ab: head / main | ba: main / head |
| --- | ---: | ---: | ---: | ---: |
| sqlite3.c | 0 | 1.0003 / 0.9994 | 0.9981 / 0.9976 | 1.0020 / 1.0035 |
| sqlite3.c | 512 | 0.9997 / 1.0001 | 0.9993 / 0.9992 | 1.0002 / 1.0010 |
| sqlite3.c | 1024 | 1.0007 / 1.0013 | 0.9968 / 0.9948 | 1.0017 / 1.0039 |
| shell.c | 0 | 1.0002 / 1.0000 | 0.9994 / 0.9975 | 1.0010 / 1.0012 |
| shell.c | 512 | 0.9996 / 1.0004 | 0.9992 / 0.9987 | 1.0008 / 1.0011 |
| shell.c | 1024 | 0.9983 / 1.0006 | 0.9933 / 0.9941 | 1.0052 / 1.0056 |

Each cell is "after itself / after the other arm". Medians: sqlite3.c 9.22–9.27 ms, shell.c 3.32–3.35 ms (after
itself). Head reads 0.1–0.7% faster in both orders; the change is in cold declarator paths and one same-cost compare in
`wf_ty_arr_id`, so this is placement, not the code. Both sides write byte-identical `sqlite3.c` and `shell.c` objects
(`SHA256SUMS`). The `*.log` files hold each run's `wf_bench` report with the busy-process lists before and after.
