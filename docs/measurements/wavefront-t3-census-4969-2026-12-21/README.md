# T3.1: early-exit scans in the corpora, and how long they run (buster#4969)

Milestone T3.1 of [buster#4969](https://github.com/buster14a/buster/issues/4969) (loop transform T3, part of
buster#5520): the recognizer in report-only mode over `sqlite3.c`, Lua, musl, RAD and the compiler's sources, and a
histogram of trip counts on speedtest1 and Lua's scripts. Gate: counts by predicate form and the share of scans past
64 bytes. Refuted if the scans end inside the first block.

**Result: the refutation holds.** Of 1,110,857 scan executions in a speedtest1 run, 51 (0.005%) examined more than
64 bytes; 1,001,964 (90.2%) examined 8 bytes or fewer. Lua's scripts never run the one scan Lua has. By the
milestone's own row, the transform is a benchmark feature, and whether to go on to T3.2 is the owner's decision.

Everything here is counts, not timings: no 9700X lock time was needed. They were taken in a cloud container
(clang 23.1.8) on 2026-12-21.

## Inputs

- buster at `8b8b9e0c4da6ea92fde6195752d7c08826c88b6d` (branch `claude/wonderful-curie-yreghh`): the recognizer
  `src/buster/compiler/c_wavefront_opt_t3.c`, `tools/wavefront/wf_opt_b1_test.c --t3-report`, the trip-count tools
  `tools/wavefront/wf_t3_trips.c` and `tools/wavefront/wf_t3_trips_rt.c`.
- The corpora from `tools/ci/fetch-wavefront.sh` at that commit: SQLite 3.53.2 amalgamation, musl 1.2.5 with its
  generated headers, Lua 5.4.8 (release archive, SHA-256 `4f18ddae…29ae`), the RAD Debugger at `5b0d5f6`.
- `speedtest1.c` from SQLite's `version-3.53.2` tag
  (`https://raw.githubusercontent.com/sqlite/sqlite/version-3.53.2/test/speedtest1.c`, SHA-256
  `b5eaf4bbcbb320fd8eb3f3e6c4cd5f51a64dd0cd70efe969634d1785e3419675`).
- Lua's scripts: buster's `tests/wavefront/lua/*.lua` (arithmetic, calls, closures, strings, tables).

## What counts as a scan

An innermost natural loop, entered by one edge and closed by one back edge, whose header carries affine induction
variables only (one is the scan's: an index stepping one element or a pointer stepping the element size; others,
such as a second counter, are recomputable from the exit index; header phis nothing reads are ignored, since B1
builds SSA without pruning), that loads one element stream (or a table indexed by the element: T4's form), has no
store, call, `volatile`, atomic or division that can trap, branches only on the element against invariants and on
the IV against a bound, has an exit that depends on the element, and leaves nothing but IVs live after it. The
recognizer works on B1's IR as built, before any optimization: no inlining, so a loop calling a small function is
refused as `call`.

Verdicts of the refused innermost loops, in the order the recognizer checks them: `call` (its only effect is a
call), `effect` (store, atomic, asm, `va_*`, alloca, `volatile`, trapping division), `switch`, `latch` (more than
one entry or back edge), `phi` (other state is carried) or `step` (the one live phi does not step by a constant),
`stream` (a load that is not the element: another array, an offset, a backward step), `elem` (the IV steps by other
than one element), `cond` (a branch on something else), `counted` (no exit depends on the element), `live_out`.

## Census

`census.sh` (rows in `census/*.tsv`, one per natural loop; totals in `census/*.out`):

| corpus | loops | innermost | scan | call | effect | phi | step | stream | switch | cond | elem | latch | counted | live_out |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3.c` | 1,498 | 1,285 | 76 | 478 | 432 | 107 | 93 | 63 | 8 | 13 | 11 | 3 | 0 | 1 |
| Lua 5.4.8 (32 units) | 295 | 276 | 1 | 112 | 113 | 12 | 12 | 6 | 15 | 2 | 3 | 0 | 0 | 0 |
| musl 1.2.5 (1,267 units) | 1,082 | 965 | 50 | 341 | 385 | 79 | 38 | 31 | 13 | 11 | 16 | 0 | 1 | 0 |
| RAD `raddbg_main.c` | 5,460 | 3,471 | 37 | 1,314 | 1,618 | 255 | 161 | 16 | 50 | 12 | 6 | 0 | 2 | 0 |
| buster `main.c` | 1,620 | 1,259 | 21 | 321 | 672 | 160 | 50 | 21 | 0 | 10 | 3 | 0 | 1 | 0 |

Scans by predicate form, bounded or sentinel, and element size:

| corpus | eq bounded | eq sentinel | eq_set bounded | eq_set sentinel | range bounded | range sentinel | table bounded | table sentinel | 1 B | 2 B | 4 B | 8 B |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3.c` | 18 | 5 | 0 | 12 | 3 | 11 | 8 | 19 | 58 | 5 | 6 | 7 |
| Lua 5.4.8 (32 units) | 0 | 0 | 0 | 0 | 0 | 1 | 0 | 0 | 1 | 0 | 0 | 0 |
| musl 1.2.5 (1,267 units) | 7 | 12 | 5 | 6 | 0 | 20 | 0 | 0 | 21 | 0 | 23 | 6 |
| RAD `raddbg_main.c` | 19 | 5 | 7 | 0 | 4 | 1 | 1 | 0 | 17 | 2 | 9 | 9 |
| buster `main.c` | 18 | 1 | 2 | 0 | 0 | 0 | 0 | 0 | 19 | 0 | 1 | 1 |

The issue's bound from clang's "not countable" remarks was 321 loops in `sqlite3.c` and 207 in the compiler's main
unit; the recognizer finds 76 and 21 scans. Lua has one (`iter_aux` in `lutf8lib.c`, skipping UTF-8 continuation
bytes): its lexer reads through `zgetc`, a call. Coverage: B1 builds IR for all 2,544 of `sqlite3.c`'s functions, all
1,063 of Lua's, 2,733 of musl's 2,817 (84 refused; `locale/iconv.c` fails in the front end), 3,359 of RAD's 3,416 and
1,226 of `main.c`'s 1,439 (the rest use vector types or builtins B1 refuses).

Notes on the inputs: RAD is compiled with this host's headers as `wf_gates --rad-system-headers` does, and both RAD
and `main.c` with `-D_Complex=`, which hides clang's `avx512fp16intrin.h` `_Float16 _Complex` intrinsics that B1
refuses (`__STDC_NO_COMPLEX__`) although nothing calls them. `main.c` needs the ISA macros `host_isa.h` checks and
runs with `--no-verify`: the verifier refuses `lane_test_cost_lane` (`lane_test.c`), whose unsigned `__int128`
division B1 lowers to a helper call while still flagging the function a leaf. The census does not read that flag.

## Trip counts

`trips.sh` preprocesses each unit, takes the census of the `.i`, rewrites its scans with `wf_t3_trips instrument`
(an entry hook before the loop and a counter in its condition; the map is `trips/*-map.tsv`), builds at `-O2` and
runs. A function whose loop keywords do not match its census loops is skipped: `sqlite3AtoF` and
`jsonTranslateTextToBlob`, which have loops made by `goto`, so 74 of `sqlite3.c`'s 77 scans in the `.i` build are
measured (`trips/speedtest1-instrument.log`). The instrumented speedtest1 prints the same verification hash as an
uninstrumented `-O2` build (`1248168 a7fa3957840af6d608d53fcdd57a125b35385b9d1e813739`), and Lua's scripts print the
same output.

A test is one evaluation of the loop condition; bytes examined per execution are tests times the element size (the
hit element included; a bounded scan that runs out tests the bound once more). speedtest1 (`--verify --shrink-memory
--reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1`, `wf_opt_bench`'s arguments), from
`trips/speedtest1-report.txt`:

| | executions | tests | 1–8 B | 9–16 B | 17–32 B | 33–64 B | 65–128 B | 129–256 B | 257–1024 B | 1025–4096 B | past 64 B |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| eq | 37,077 | 86,468 | 31,710 | 4,358 | 493 | 465 | 28 | 19 | 3 | 1 | 0.14% |
| eq_set | 2,026 | 9,479 | 1,791 | 133 | 34 | 68 | 0 | 0 | 0 | 0 | 0% |
| range | 400,865 | 560,832 | 361,299 | 30,606 | 8,944 | 16 | 0 | 0 | 0 | 0 | 0% |
| table | 670,889 | 2,649,481 | 607,164 | 3,710 | 60,015 | 0 | 0 | 0 | 0 | 0 | 0% |
| bounded | 425,120 | 620,960 | 386,433 | 29,574 | 8,581 | 481 | 28 | 19 | 3 | 1 | 0.012% |
| sentinel | 685,737 | 2,685,300 | 615,531 | 9,233 | 60,905 | 68 | 0 | 0 | 0 | 0 | 0% |
| all | 1,110,857 | 3,306,260 | 1,001,964 | 38,807 | 69,486 | 549 | 28 | 19 | 3 | 1 | 0.005% |

The heaviest scans are `sqlite3BtreeTableMoveto`'s varint skip, `sqlite3GetToken`'s identifier, digit and blank
runs, and `memsys5MallocUnsafe`'s free-list search; the 51 executions past 64 bytes are all equality scans. The
whole run makes 3.3 M element tests; at the issue's one cycle a byte for the plain loop, that is a few million
cycles in a run whose instrumented total was 0.30 s here, so even a free scan would change speedtest1 by well under
1% (an estimate from counts, not a measurement). Lua: the one scan never ran (`trips/lua-counts.tsv` is empty).

A second run of `trips.sh` (`trips/speedtest1-report-run2.txt`) counted 1,110,793 executions and 3,306,571 tests
(speedtest1 does not repeat itself exactly: about 0.01% of executions move), with the same 51 past 64 bytes.

With 90% of executions inside 8 bytes, these scans sit where the issue's own ceiling is thinnest (1.8x at byte 7,
the first block's fixed cost) and where T3.4 requires no more than 3% loss.

## Reproduce

```sh
cd buster && git checkout 8b8b9e0c4da6ea92fde6195752d7c08826c88b6d
bash tools/ci/fetch-wavefront.sh /tmp/wf-inputs
clang -std=c17 -O2 -march=native -fno-strict-aliasing -Wall -Wextra -Werror -Wno-unused-function -Isrc -Itools/wavefront tools/wavefront/wf_opt_b1_test.c -o build/wf_opt_b1_test -lm
clang -std=c17 -O2 -Wall -Wextra -Werror tools/wavefront/wf_t3_trips.c -o build/wf_t3_trips
clang -std=c17 -O2 -Wall -Wextra -Werror -c tools/wavefront/wf_t3_trips_rt.c -o build/wf_t3_trips_rt.o
REPO=$PWD INPUTS=/tmp/wf-inputs OUT=/tmp/t3-census MUSL_LIST=$RECORD/census/musl.list LUA_LIST=$RECORD/census/lua.list bash $RECORD/census.sh
REPO=$PWD INPUTS=/tmp/wf-inputs SPEEDTEST=/path/to/speedtest1.c OUT=/tmp/t3-trips bash $RECORD/trips.sh
```

RAD needs `pkg-config libfreetype-dev libx11-dev libxext-dev libxfixes-dev libxrandr-dev libgl-dev libegl-dev`;
`fetch-wavefront.sh` needs `zstd`. The census lists hold paths relative to musl's `src/` and Lua's `src/`, where
`census.sh` runs the batches.
