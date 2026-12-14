# Draft-PR sweep: buster#3665 and buster#3666 on the 9700X (2026-11-29)

Builds (Release, benchpress's toolchain), each run under `exclusive.sh`:

- main `7b0a94fe02c7f0683cf85b7393d3c68c4e2bb316`
- buster#3665 `a037f4b44ae05bee05faede2568f4c3ae6d1ffe9` (main merged into `codex/direct-elf-section-bounds`)
- buster#3666 `0e5e2507020a8f5ac82c94868a365afe233d8794` (main merged into `codex/direct-object-throughput`)

Scripts: `build-all.sh`, `measure.sh`, `shifts.sh` (as run). Raw output under `out/`.

## Tests (`out/tests/status`)

#3665: test-executable, test-link, test-bind/import/dynamic/static `--cross-check`, test-check-units: all exit 0.
#3666 and main: test-direct, 289 passed.

## #3666: direct `-c` objects and time

sqlite3.c (`2808-claude/corpus/sqlite3.c`, host headers; `.comment` says `buster direct`) and Lua 5.4.8's 34 files:
all 35 objects byte-identical between main and #3666 (`out/obj/cmp.txt`).

`out/time/{sql,lua}-*.csv`: five alternating rounds, perf stat on CPU 2. One placement read Lua +0.5% cycles.
`out/shift/`: `./build.sh shifts ... c_direct.c 0 704 1408 2112 2816 3520`, three alternating rounds, median cycles:

| shift | sqlite3.c main → #3666 | Lua 34 files main → #3666 |
|---:|---|---|
| 0 | 84.02 → 84.33 M (+0.37%) | 249.23 → 249.37 M (+0.06%) |
| 704 | 84.64 → 84.55 M (−0.10%) | 250.04 → 250.00 M (−0.02%) |
| 1408 | 84.36 → 83.91 M (−0.53%) | 252.02 → 251.50 M (−0.20%) |
| 2112 | 84.67 → 84.36 M (−0.36%) | 251.70 → 252.25 M (+0.22%) |
| 2816 | 84.06 → 84.25 M (+0.23%) | 250.84 → 251.38 M (+0.22%) |
| 3520 | 84.50 → 84.20 M (−0.35%) | 249.68 → 250.31 M (+0.25%) |

Instructions: −0.105% (sqlite3.c), −0.022% (Lua) at every placement.

## #3665: direct link and executable writes

`out/time/{exe,link}-*.txt`: `benchmark-executable --only links` and `benchmark-link --only direct`, three alternating
rounds. Medians: equal or 0.5–3% faster on the 2,000- to 180,000-worker cases and the 102,400-worker links of every kind;
the small cases sit at the benchmark's 0.1 us resolution. The one-worker static links' `layout` phase rose about 0.6 us
(10.1 → 10.7 us), the grouping pass; their write totals vary 115–126 us between rounds in `chunks`, which #3665 doesn't
change.
