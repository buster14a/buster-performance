# Retiring Tier 1's straight-line consumer (buster#5002), 2026-12-14

Ryzen 7 9700X (`benchpress`), under `exclusive.sh`, pinned to CPU 2. One Release
binary (`./build.sh --config Release`, the job's Clang 23.1.4): buster `3857788a`
plus `toggle.patch`, which sends every function to the CFG consumer when
`BUSTER_TIER1_NO_CHAIN` is set (the arm `nochain`) instead of letting phi-free
straight-line chains keep the straight-line interval consumer (`main`). The
binary's SHA-256 is in `out/compiler.sha256`; `measure.sh` is the whole run.

## Compile time

`--tier1 -fno-asynchronous-unwind-tables`, SQLite's four flags, `--lanes 1`,
`-c sqlite3.c` (SHA-256 `0a409f16…`), 15 alternating pairs, user counters
(`out/compile.tsv`, medians):

| arm | user cycles | user instructions | task-clock |
| --- | ---: | ---: | ---: |
| main | 3,063.1 M | 7,224.06 M | 569.9 ms |
| nochain | 3,061.1 M | 7,226.08 M | 569.4 ms |
| nochain / main | 0.999 | 1.0003 | 0.999 |

## Generated code

`measure-tier1-programs --check-code-size --runs 11` once per arm
(`out/programs-*.txt`; speedtest1 `b5eaf4bb…`, Lua 5.4.8 `4f18ddae…`, the
`tier1-reciprocal-141-2026-11-01` scripts). Both passed the code-size gate and
every output check.

| | main | nochain | nochain / main |
| --- | ---: | ---: | ---: |
| speedtest1 user cycles (median) | 703.9 M | 704.3 M | 1.0006 |
| speedtest1 instructions | 2,251.0 M | 2,250.9 M | 1.0000 |
| Lua's five scripts, user cycles (sum of medians) | 968.1 M | 967.7 M | 0.9996 |
| Lua's five scripts, instructions | 4,430.9 M | 4,432.1 M | 1.0003 |
| sqlite3.c Tier 1 function bytes | 826,948 | 826,572 | -376 B |
| Lua's 34 sources' Tier 1 function bytes | 187,689 | 187,406 | -283 B |

The `.text` of the compile-time objects is 1,443,157 bytes in both
(`out/sizes.txt`); the objects differ in 18,064 bytes (`out/objects.sha256`).
The busiest processes inside each hold (`out/inside-*.txt`) used no CPU;
`exclusive.sh` listed no busy process (`out/compile.err` has only its wait).

Conclusion: routing the chain functions through the CFG consumer is neutral in
compile time and in generated code, and a little smaller, so #5002 deletes the
straight-line consumer.
