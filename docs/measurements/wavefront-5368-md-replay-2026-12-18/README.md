# Wavefront #5368: header replay under -MD (2026-12-18)

PR branch `claude/wf-dep-replay-5368` against main `547ac4f1` (arm m9), on the Ryzen 7 9700X under
`exclusive.sh`. Arms are `buster-wf-cc` built with `-O3 -march=znver5`, linked after three code-placement pads
(p0, p1040, p2112); sha256 in `SHA256SUMS-*`.

| Arm | Commit | Change |
|---|---|---|
| m9 | 547ac4f1 | main |
| q3 | e0807b97 | replay kept on under -MD, per-segment dep files |
| q4 | 9ff57c38 | + depfile writer in 64-byte pieces |
| q5 | fdc30685 | + precise dead-operand check, recording under system includers (head) |

`scripts/runq*.sh` produced `logs/*_q*.txt` (`wf_bench --pair`, medians "after itself"; `--pair` keeps at most
eight arms, so the 9-arm runs `musl_q`, `musl_q_md`, `musl_q3_md` lack their last arm). `pstat*` are
`perf stat -r 20/30`, `taskset -c 2`. `mdprof_*`/`luaprof_*` are `perf record` symbol shares. `deps/r*-*.txt`
compare depfile file sets with the host's clang (`scripts/deps.sh`): r5 = 38eab8c2, r6 = cca735ac, r7 = q3,
r8 = q4, r9 = q5. `scripts/bis.sh` found the getifaddrs.c/if_freenameindex.c batch case fixed in q3.

## Results at q5 (ms, median, p0 / p1040 / p2112)

| Batch | main | main -MD | q4 -MD | q5 -MD | q5 |
|---|---|---|---|---|---|
| musl 1,337 units | 25.38 / 25.26 / 25.43 | 77.07 / 77.40 / 77.02 | 33.04 / 33.37 / 33.51 | 33.33 / 33.32 / 33.25 | 25.42 / 25.41 / 25.46 |
| Lua 33 units | 7.61 / 7.59 / 7.65 | 15.61 / 15.52 / 15.67 | 9.60 / 9.62 / 9.58 | 8.53 / 8.51 / 8.47 | 7.66 / 7.66 / 7.62 |
| hello | 0.302 / 0.301 / 0.299 | | | | 0.302 / 0.300 / 0.298 |
| sqlite3 | 8.518 / 8.529 / 8.518 | | | | 8.520 / 8.513 / 8.524 |

Counters (p0, user instructions / user cycles / kernel cycles, millions): Lua main 92.2/38.2/3.9, main -MD
200.4/81.2/5.3, q4 -MD 109.7/47.3/5.7, q5 -MD 97.6/41.6/5.6, q5 92.3/38.4/4.0; musl main 303.2/113.1/27.2,
main -MD 1435.6/374.9/51.6, q5 -MD 320.1/125.1/55.2, q5 303.4/113.0/27.2. musl's remaining -MD cost is mostly
the kernel writing 1,337 depfiles (open, write, rename; `logs/mdcost_strace_*`).

Depfiles at q5: musl 1,337 units match clang under -MD and -MMD alone; in the batch only clone.c differs (two
units named clone.c write one clone.d). sqlite3 matches. Lua (33, batch) and RAD (5, alone and in a batch in both
orders) match clang 23.1.8 in the cloud container. `gates/`: wf_gates 9/9 PASS at fdc30685.
