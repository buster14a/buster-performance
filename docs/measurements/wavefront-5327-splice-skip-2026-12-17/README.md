# Wavefront #5327 (#5293): skipped-group directives only at a logical line start

Evidence for [buster14a/buster#5327](https://github.com/buster14a/buster/issues/5327) (source issue
[#5293](https://github.com/buster14a/buster/issues/5293)), branch `claude/wf-splice-skip-5327`. Base: `main` at
`972214c8`. All runs on benchpress (Ryzen 7 9700X), each under `exclusive.sh`, on 2026-12-17.

| Commit | What |
| --- | --- |
| `f3a60ddc` | fix and fixtures (cold check called from inside the event loop) |
| `a1a847ad` | lazy start, one byte on the accept path |
| `b3f5ca75` | cold check between blocks (final code); `b4f7a392` adds only the guide text |

## Gates (`gates.sh`)

`wf_gates`, gate by gate, with `--ctest`, `--lua` and `--rad` set to the corpora on benchpress and `--keep-tmp`.
`gates-new.log` is the final commit `b3f5ca75`, `gates-base.log` is `972214c8`. All 9 gates pass for both. The
logs also hold `exclusive.sh`'s lines naming the lock's other holders.

`objects-vs-base.txt`: every `.o` the two runs left in their `--tmp` directories, compared with `cmp`. 2,074 of
2,077 are byte-identical. The others: `wf_cc.o` (the compiler's own driver, which changed), and RAD's
`rad_radlink_c0.o` (clang's) and `rad_radlink_wf.o` (wavefront's), which differ only in their `__TIME__` string.

## Fixture cases (`fixture-cases.sh`, `fixture-cases.txt`)

Each case of `tests/wavefront/values/splice_skip.c` alone (LF and CRLF copies, 250 files), built by clang, by
`buster-wf-cc` at `972214c8` (base) and at the final commit (new), with the value its function returns. Run in the
cloud session's container (Xeon with AVX-512, local clang 23.1.8), not timed. `MISMATCH` marks new != clang (none);
`base-wrong` marks base != clang (156 of 250). `SWALLOW` means the rest of the file was skipped.

## Cost (`perf.sh`, `var.sh`)

`buster-wf --perf-stages 7` on `sqlite3.c` (`-w -I sqlite`), pinned to CPU 2, base and new interleaved, 3 rounds;
`sqlite3.o` is identical. Means of LEX, in millions:

| Log | Version | LEX instructions | LEX branches | LEX cycles |
| --- | --- | --- | --- | --- |
| `perf.log`, `perf3.log` | base | 19.251 | 2.985 | 9.75 |
| `perf.log` (pass 3 only) | `f3a60ddc` | retired ops +0.21 (17.744 to 17.950) | | |
| `perf3.log` | `a1a847ad` | 19.421 | 3.005 | 9.91 |
| `perf4.log` | uncommitted: scan start kept in the state struct | 19.426 | 3.013 | 9.87 |
| `perf5.log` | `b3f5ca75` (final) | 19.285 | 3.002 | 9.81 |
| `perf5.log` | base, same rounds | 19.251 | 2.985 | 9.76 |

Instruction counts repeat exactly between rounds; cycles vary by about 0.05 M. All stages together: base 99.400 M
instructions and 43.19 M cycles, final 99.434 M and 43.19 M. A build with the new `c_wavefront_lex.c` and the old
`c_wavefront_pp.c` (`var.sh`, output not kept) retired the same LEX instructions as the full change, so the cost
is all in the skipped-group scan. An instrumented build counted, on `sqlite3.c`, 2,632 skipped groups, 42,560
64-byte blocks, 16,534 events and 5,546 line-start candidates. The first version's 0.17 M came from its cold call
inside the event loop, which made the compiler keep the loop's state on the stack for each event; the final code
leaves the loop for that call.

## Merge gate: main vs head (`pair/`)

As David asked for #5346: main at the exact merge base `972214c8` vs head `d074660d` (the same code as `b3f5ca75`, with
reworded commit messages). `pair/build.sh` builds each arm's static `buster-wf-cc` at `wf_pad` 0, 1040 and 2112
(`nm-*.txt` has the hot symbols' addresses, `sha256.txt` the binaries). `pair/bench.sh` runs `wf_bench --pair`, one
lock grant per input, all six arms interleaved (`--repeat 2`; the gate uses the after-itself median).
`pair/stages.sh` runs `--perf-stages 7`, and `pair/muslstat.sh` runs `perf stat` on the musl batch. All on CPU 2.

After-itself medians in ms, per placement, then mean head / mean base:

| Input | base p0 / p1040 / p2112 | head p0 / p1040 / p2112 | head / base |
| --- | --- | --- | --- |
| `sqlite3.c` (15 rounds) | 8.540 / 8.553 / 8.531 | 8.505 / 8.515 / 8.524 | 0.9969 |
| `raddbg_main.c` (15) | 34.319 / 34.327 / 34.570 | 34.273 / 34.294 / 34.474 | 0.9983 |
| Lua, 33-unit batch (15) | 7.874 / 7.873 / 7.847 | 7.805 / 7.868 / 7.856 | 0.9972 |
| musl, 1,336-unit batch (9) | 25.114 / 25.176 / 25.057 | 25.208 / 25.243 / 25.180 | 1.0038 |

musl's +0.38% is smaller than base's own placement spread (0.47%). By the guide's rule it is decided on counters:
user instructions 301.554 M to 301.739 M (+0.06%), user cycles 112.91 M to 112.68 M (median of rounds 2 to 5;
round 1 is cold), and all 1,336 objects identical (`pair/logs_musl-stat.txt`).

`--perf-stages` (`pair/logs_perf-stages.txt`, 3 interleaved rounds), in millions; LEX holds the skipped-group scan:

| Unit | LEX instructions | LEX branches | LEX cycles (3 rounds) | all stages: instructions, cycles (mean) |
| --- | --- | --- | --- | --- |
| `sqlite3.c` base | 19.251 | 2.985 | 9.860, 9.805, 9.856 | 99.400, 43.28 |
| `sqlite3.c` head | 19.285 | 3.002 | 9.826, 9.802, 9.803 | 99.434, 43.18 |
| `raddbg_main.c` base | 66.325 | 9.226 | 25.703, 25.704, 25.887 | 491.674, 151.79 |
| `raddbg_main.c` head | 66.569 | 9.281 | 25.707, 26.278, 25.716 | 491.918, 151.86 |

Both objects are identical between base and head.

## Merge gate after the rebase onto main `e1a78d29` (`pair2/`)

#5346 was rebased onto main `e1a78d29` (head `8995a4c1`), and everything above was rerun against that exact merge
base (`pair2/rebased-all.sh`):

- **Gates:** all 9 pass for head and base (`pair2/rebased-gates-*.log`; san now also compiles `splice_skip.c`).
  Objects: 2,074 of 2,077 are identical (`pair2/rebased-objects2.txt`); the same three differ as above.
- **raddbg_main.c:** since #5316, a missing `#include` fails the compile, so the first raddbg pair run with the
  flags above failed (`ft2build.h`; `pair2/logs_raddbg_main-missing-include.txt`). The earlier raddbg rows
  compiled without the FreeType headers. `pair2/bench2.sh` reran it with `wf_gates`' own raddbg flags, from the RAD
  build directory.

After-itself medians in ms at pads 0 / 1040 / 2112, then mean head / mean base:

| Input | base | head | head / base |
| --- | --- | --- | --- |
| `sqlite3.c` (15 rounds) | 8.522 / 8.570 / 8.595 | 8.545 / 8.564 / 8.564 | 0.9995 |
| `raddbg_main.c` (15) | 38.541 / 38.737 / 38.565 | 38.661 / 38.489 / 38.616 | 0.9993 |
| Lua, 33-unit batch (15) | 7.812 / 7.865 / 7.849 | 7.856 / 7.841 / 7.859 | 1.0013 |
| musl, 1,336-unit batch (9) | 25.255 / 25.312 / 25.287 | 25.283 / 25.466 / 25.274 | 1.0022 |

Every difference is within base's own placement spread (0.85%, 0.51%, 0.68%, 0.23%; musl's head p1040 is the
outlier, and its other two placements read 1.0002 and 0.9995 of base's mean). musl counters
(`pair2/logs_musl-stat.txt`): user instructions 301.596 M to 301.781 M (+0.06%), user cycles (median of the four
warm rounds) 113.76 M to 113.83 M (+0.06%), 1,336 objects identical.

`--perf-stages 7` by stage (`pair2/logs_perf-stages-all.txt`, means of 3 rounds, millions, one unpadded `buster-wf`
per arm):

| Unit | LEX ins | LEX cyc | FUNC_BODY ins | FUNC_BODY cyc | all ins | all cyc |
| --- | --- | --- | --- | --- | --- | --- |
| `sqlite3.c` base | 19.251 | 9.823 | 46.556 | 20.781 | 99.536 | 43.404 |
| `sqlite3.c` head | 19.285 | 9.837 | 46.556 | 21.594 | 99.569 | 44.260 |
| `raddbg_main.c` base | 66.989 | 26.051 | 172.902 | 58.706 | 493.137 | 153.397 |
| `raddbg_main.c` head | 67.235 | 26.233 | 172.902 | 60.654 | 493.383 | 155.155 |

All other stages match in instructions and agree within 0.2 M cycles. The all-stage cycle difference is almost
entirely FUNC_BODY, which the change doesn't touch and whose instructions are identical: code placement in this
single unpadded binary. The three-placement wall-clock pair above doesn't show it. The change's own cost is LEX's:
+0.034 M instructions and +0.01 M cycles on sqlite, +0.246 M and +0.18 M on raddbg (0.12% of its cycles).

## Merge gate against main `a006e5cd` (`pair3/`)

Main changed the wavefront engine again: its layout pass (#5353) and #5310's hot loop. The branch was squashed onto
`a006e5cd` as `130c267f` (same lexer and guard code), and the gate was rerun against that exact merge base
(`pair3/rebased-all3.sh`). All 9 gates pass for head and base; 2,074 of 2,077 objects are identical (the same three
differ as above).

| Input | base p0 / p1040 / p2112 | head p0 / p1040 / p2112 | head / base |
| --- | --- | --- | --- |
| `sqlite3.c` | 8.544 / 8.522 / 8.538 | 8.532 / 8.538 / 8.523 | 0.9996 |
| `raddbg_main.c` | 38.528 / 38.463 / 38.514 | 38.481 / 38.557 / 38.492 | 1.0002 |
| Lua, 33 units | 7.846 / 7.821 / 7.841 | 7.838 / 7.853 / 7.803 | 0.9994 |
| musl, 1,336 units | 25.351 / 25.159 / 25.207 | 25.238 / 25.265 / 25.249 | 1.0005 |

`--perf-stages` means of 3 rounds (`pair3/logs_perf-stages-all.txt`), in millions: sqlite LEX 19.251 / 9.794 (instructions /
cycles) to 19.286 / 9.795, FUNC_BODY 20.743 to 20.667 cycles, all stages 43.353 to 43.214 cycles; raddbg LEX 66.989 /
26.010 to 67.235 / 25.915, FUNC_BODY 58.281 to 58.189, all stages 152.858 to 152.177. Both objects are identical. The
FUNC_BODY placement difference seen in `pair2` doesn't recur. musl `perf stat`: instructions +0.06%, warm cycles
(median of the four lowest of five) 113.43 M to 113.16 M, 1,336 objects identical. Main then took #5315 (lowering
zero-fill) and #5358 (deleting `wf_kernels.c`); #5346's head `8596798f` on main `7281294e` changes no lexer or guard
code from `130c267f`, only the fixture lists, the san list and the guide.
