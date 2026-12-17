# Hot-loop-neutral head vs current main (#5310 follow-up)

Base: main `e1a78d291` (includes #5333 and #5311's layout PR). Head: `5b0b48a7`, branch
`claude/wf-wide-disp-hotloop-5310`. The cold subscript path forms the address with movabs when `disp + stride` does not
fit in 32 bits, and the postfix loop's `.` check is removed. Head's `wf_eval_expr` is instruction-identical to the one
before #5333; `.text.wf_hot_fe` and `.text.wf_hot_enc` are byte-identical to main's. Binaries are built as in
`../README.md` (`SHA256SUMS`), and every run is under `exclusive.sh` (`r2.sh`).

`wf_bench --pair`, median after itself (ms):

| Workload | main p64 / p1040 / p2112 | head p64 / p1040 / p2112 |
|---|---|---|
| musl 1,336-unit batch | 25.061 / 25.219 / 25.311 | 25.035 / 25.193 / 25.206 |
| sqlite3.c | 8.577 / 8.636 / 8.557 | 8.570 / 8.587 / 8.563 |
| raddbg_main.c | 38.452 / 38.589 / 38.434 | 38.516 / 38.508 / 38.473 |
| Lua 33-unit batch | 7.803 / 7.896 / 7.877 | 7.840 / 7.895 / 7.846 |

musl `perf stat` (`musl_perf_*`), main → head, in millions:

| Placement | cycles | instructions | op-cache misses | front-end no-dispatch slots |
|---|---|---|---|---|
| p64 | 112.92 → 113.68 | 297.17 → 298.65 | 22.25 → 21.05 | 385.4 → 380.1 |
| p1040 | 113.89 → 114.31 | 297.28 → 298.25 | 22.11 → 21.73 | 388.6 → 385.4 |
| p2112 | 113.72 → 112.91 | 298.00 → 297.45 | 22.95 → 21.06 | 392.5 → 380.3 |

`--perf-stages` pass 1, main → head, in millions: sqlite3.c lowering cycles 22.662 → 22.552 and instructions
52.101 → 51.998, ENCODE 5.413 instructions on both; raddbg_main.c lowering cycles 75.531 → 75.446 and instructions
260.241 → 260.703, ENCODE 17.126 instructions on both.

`gates2.log`: `wf_gates` 9 of 9 on head; main's gates for its objects. 1,966 of 1,968 objects are byte-identical; the
other two are RAD radlink's wavefront and clang objects, which differ only in `__TIME__`.
