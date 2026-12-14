# What `--tier1` takes of the checker (buster#4191, 2026-12-05)

Measured before building [buster#4191](https://github.com/buster14a/buster/issues/4191)
(step 3 of [#3817](https://github.com/buster14a/buster/issues/3817): the tape
generator's second sink writes the typed stream, and `--tier1` compiles from
tape). Two questions: what a `--tier1` compile spends in `check-program` that a
compile without it doesn't, and what leaves a unit besides its functions'
streams (the hand-over), for `sqlite3.c` and Lua.

- buster `fe606dc70c9dcefaac26b3fd87522a5acd6368c0`, `./build.sh --config Release`
  on the host ([results/build.log](results/build.log), [results/buster.commit](results/buster.commit)).
- Host: the Ryzen 7 9700X, every compile and run under its lock, one hold a
  configuration, warm-ups inside the holds ([results/host.txt](results/host.txt)
  has the kernel, governor, tools and the inputs' hashes; each `hold.log` has the
  lock's own line, the load and the busiest processes before and after).
- Inputs: the pinned corpus's `sqlite3.c` (3.53.2, the options of
  `compiler-comparison-2026-11-30`), Lua 5.4.8's 33 units
  (`-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX`), and that comparison's
  `speedtest1-unity.c`.
- [scripts/](scripts/) is the harness as it ran (`setup.sh`, then `run.sh`:
  `stages.sh`, `handover.sh`, `profile.sh`, `quality.sh`);
  [scripts/summarize.py](scripts/summarize.py) makes [summary.txt](summary.txt),
  which has every table below in full, from [results/](results/).

## 1. `check-program`: the lifetimes are the whole difference

`sqlite3.c`, a compile's stages in ms, median of 7 runs with `--time-stages`.
`-1` is one lane pinned to CPU 2, `-n` the driver's own 8 lanes. `tier0` is
`--no-tape`, `tier1` is `--tier1`, `tier1-nolife` adds `--tier1-no-lifetimes`.

| stage | tape | tier0-1 | tier1-nolife-1 | tier1-1 | tier0-n | tier1-nolife-n | tier1-n |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| preprocess | | 9.56 | 9.16 | 9.10 | 9.66 | 9.44 | 9.23 |
| parse | | 4.60 | 4.67 | 4.58 | 4.69 | 4.71 | 4.82 |
| check-input | | 43.97 | 44.13 | 44.16 | 44.41 | 44.06 | 44.51 |
| check-expressions | | 11.25 | 10.99 | 10.99 | 11.14 | 11.09 | 11.07 |
| check-declarations | | 2.16 | 2.15 | 2.12 | 2.16 | 2.17 | 2.09 |
| static-data | | 0.45 | 0.40 | 0.41 | 0.41 | 0.41 | 0.41 |
| **check-program** | | **22.94** | **22.75** | **36.82** | **22.77** | **22.92** | **37.00** |
| select | | 0.96 | 0.97 | 0.91 | 0.97 | 0.96 | 0.96 |
| lower | | 12.20 | 12.19 | 12.67 | 1.12 | 1.90 | 1.86 |
| the tiers' code, one lane (`tier0`) | 12.67 | 3.67 | 432.22 | 434.64 | | | |
| the lanes (lowering and code) | | | | | 4.74 | 69.29 | 70.00 |
| the rest | 0.23 | 3.08 | 5.38 | 5.52 | 2.88 | 4.86 | 5.96 |
| total | 12.90 | 114.84 | 545.01 | 561.90 | 104.96 | 171.80 | 187.92 |

- `check-program` is 36.8 to 37.0 ms with `--tier1` and 22.8 to 22.9 without
  (#3817's record: 36.4 and 22.5). With `--tier1 --tier1-no-lifetimes` it is
  22.75 and 22.92: **the 14 ms are the blocks' objects' lifetimes and nothing
  else**. Every run is in summary.txt; the seven of a configuration are within
  0.9 ms of each other, but one `tier1-n` run at 42.07.
- By symbol (30 one-lane compiles a configuration under `perf record -c 400009`,
  user cycles a compile in millions; 5.4 M cycles are a millisecond here):

  | symbols | tier0-1 | tier1-nolife-1 | tier1-1 |
  | --- | ---: | ---: | ---: |
  | all | 564.2 | 2951.8 | 3051.0 |
  | `check_program_lifetime_blocks`, `_entered` | 0 | 0 | 67.5 |
  | `check_lower_lifetime` | 0 | 0 | 1.7 |
  | `check_tier1_*` (inlining, sinking, the unit's passes) | 0.8 | 63.2 | 62.0 |
  | `check_program_emit_*` | 3.4 | 9.8 | 10.3 |
  | the rest of `check_program_*` | 33.8 | 28.8 | 31.5 |
  | `check_lower_*` but the lifetimes' | 55.3 | 49.0 | 50.4 |
  | `tier1_*` | 0 | 1241.1 | 1243.8 |
  | `ir_*`, `ssa_*`, `dominators_*`, `dataflow_*` | 0 | 960.6 | 974.4 |

  The two lifetime functions are 67.5 M cycles, 12.5 ms: the stage's difference.
  The rest of `check-program` is the same program a Tier 0 compile makes.
- Lua's 33 units, the sum of each unit's median (5 runs a unit, one lane):
  `check-program` 11.08 ms without `--tier1`, 11.43 with it and no lifetimes,
  20.35 with them (+8.9 ms); totals 118.5, 216.9 and 224.5 ms, the tape path's
  40.5.
- What the lifetimes buy: `speedtest1` by `--tier1`'s code, 11 rounds of each in
  rotation on CPU 2 after a warm-up round, both verified (the same hash):
  **143.31 ms** with them (142.77 to 151.60, one round high), **144.10 ms**
  without (143.72 to 144.47); 697.9 and 704.2 M user cycles. 0.55% of the
  run, 0.9% of its cycles. #3817's gate for step 3 is 146.6 ms.

## 2. The hand-over's contents

Each unit compiled by the tape path (a plain `-c`), by the full pipeline
(`--no-tape`) and with `--tier1`, and each object read by `readelf`
([results/handover/](results/handover/): sections, symbols, relocations, sizes
and the tape path's reasons for leaving, of which there were none: it wrote all
35 units). Counts, in the order tape / `--no-tape` / `--tier1`:

| | sqlite3.c | Lua's 33 units |
| --- | --- | --- |
| functions defined, global | 269 / 269 / 269 | 339 / 339 / 339 (184 of them hidden) |
| functions defined, local | 2405 / 2399 / 1119 | 749 / 749 / 299 |
| objects defined, global | 3 / 3 / 3 | 4 / 4 / 4 (3 hidden) |
| objects defined, local | 213 / 2114 / 2114 | 50 / 968 / 968 |
| symbols referenced, undefined | 50 / 49 / 49 | 968 / 964 / 964 (302 hidden) |
| `.data` + `.data.rel.ro` + `.rodata` + strings, bytes | 70,338 / 81,285 / 81,285 | 16,002 / 20,977 / 20,977 |
| `.bss` bytes | 1136 / 1137 / 1137 | 16 / 8 / 8 |
| data relocations (`R_X86_64_64`) | 1173 / 1173 / 1173 | 537 / 537 / 537 |
| `.rodata` relocations (jump tables) | 0 / 2807 / 2807 | 0 / 1242 / 1242 |
| text relocations | 4639 / 15,778 / 19,140 | 3753 / 5259 / 6974 |

- The same symbols with linkage leave all three: every global function and
  object, and the same 1173 (537) addresses in static data. The full
  pipeline names its string literals and jump tables with local symbols and
  puts jump tables in `.rodata`; the tape path's switches are in its code.
- `--tier1` drops 1280 of `sqlite3.c`'s local functions (inlined everywhere:
  `--tier1-report`'s `inlined=7077`, `dead=1280`) and 450 of Lua's: the unit's
  inlining and holding read every function's linkage, its `inline`,
  `always_inline` and `noinline`, and which functions' addresses static data
  takes.
- The attributes the units spell (summary.txt has each count, a unit's
  headers counted with it): in `sqlite3.c` `noinline` 110, `noreturn` 5,
  `always_inline` 1, `aligned` 2, `mode` 2, 45 asm labels in declarations
  (glibc's `__asm__("name")`), 37 `volatile`, and the declarations' `nothrow`,
  `nonnull`, `const`, `pure`, `malloc`, `format`, `warn_unused_result`,
  `deprecated`; Lua adds `visibility("internal")` 2189 and `noreturn` 277. None
  of `naked`, `target`, `target_clones`, `interrupt`, `returns_twice`,
  `section`, `alias`, `weak` or thread-local storage in either.

## Notes

- The run was 2026-12-05 23:13 to 2026-12-06 00:08 UTC. Other sessions'
  lock-wait lines were removed from the logs; nothing else was edited.
- [results/run.log](results/run.log) keeps the lock's note that a `git`
  process was busy as the Lua tape hold began (131% of a CPU for its first
  seconds): the tape path's 40.5 ms for Lua's units is from that hold, and
  nothing else above is.
- The one-minute load average was 1.4 to 5.9 as the holds began (other
  sessions' work between them), and the `speedtest1` hold began minutes after
  a heavy job (a five-minute average of 30): its one high `--tier1` round
  (151.60 ms) is in the range given. Beside the measured processes, the
  busiest in a hold's own lists were a kernel worker at 2.6% of a CPU (the
  `speedtest1` hold) and a CI runner's worker at 1.5% (`tier0-1`), the Lua
  tape hold's `git` apart.
- `perf.data` was not kept: the reports by symbol and by object are in
  [results/profile/](results/profile/).
