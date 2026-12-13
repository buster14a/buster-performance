# Wavefront #4961 takeover: baseline, address-of fix, harness, X4

Receipts for [buster14a/buster#4961](https://github.com/buster14a/buster/issues/4961) after this
session claimed its open work ([claim](https://github.com/buster14a/buster/issues/4961#issuecomment-7662359647),
[pull request #4982](https://github.com/buster14a/buster/pull/4982) into `wavefront-engine`).
Taken 2026-12-13 on the Ryzen 7 9700X (`benchpress`), CPU 2, each run under `exclusive.sh`
(`scripts/lock.sh`). CPU 2's SMT sibling is offline there (`thread_siblings_list` reads `2`).
Staged Clang 23.1.4.

- **Builds.** `scripts/build-cc.sh` compiles the production driver
  (`tools/wavefront/wf_cc.c`, `-O3 -march=znver5 -static`) to an object and links
  `wf_pad.c`'s padding object first, so a pad moves the code. `scripts/build.sh` builds the
  instrumented driver, `wf_gates` and `wf_bench`.
- **Timing.** `scripts/pair-sqlite.sh` copies each binary fresh to `/dev/shm` and runs
  `wf_bench --pair`: cold `-c` of `sqlite3.c` (9,507,037 bytes), launch through exit, no
  launcher in the timer, rounds interleaved. The raw files keep every sample in order.

## Baseline (`9700x/base/pair1.raw`)

M0 (`4c2484d6b`) and the head (`111f48d51`), each at pads of 0, 1,040 and 2,096 bytes, plus a
second fresh copy of the head at pad 0 (A/A). 31 rounds, 7 variants.

| | pad 0 | pad 1,040 | pad 2,096 | median |
| --- | ---: | ---: | ---: | ---: |
| M0 | 11.774 ms | 11.650 ms | 11.705 ms | 11.705 ms, 0.812 GB/s |
| head | 10.810 ms | 10.953 ms | 10.732 ms | 10.810 ms, 0.879 GB/s |
| head, second copy | 10.723 ms | | | |

- **Noise.** The placements move the head by up to 2%, and two builds of the same M0 source
  differ by 2% (below). Layout, not run order, sets the noise. A gain smaller than an arm's own
  placement spread is decided on stage cycles and instructions, not on elapsed time. This run
  reversed the order each round, and its two copies of one binary read 0.8% apart. Later runs rotate
  the start slot, which brought that to 0.1%.
- **Objects.** They are identical across the pads (three of M0, four of the head).
- **What a pad moves** (`9700x/nm/`). It moves the front end (`wf_lex_tile`,
  `wf_pp_expand_tile_phase2_cold`, `wf_intern_batch_t1s_4w`). The hot back end (`.text.wf_hot_be`)
  starts 4096-aligned by design and does not move.
- **Two builds of M0** (`9700x/base/pair-m0check.raw`, rotated order, 31 rounds). The handoff's
  `wf-m2/bin-cc-m0` reads 11.418 ms and this rebuild 11.641 ms, with identical objects; the head
  reads 10.781 ms. Head against M0 is therefore 0.93 to 0.94, depending on M0's build.
- **Gates.** `wf_gates` passed 9/9 at the head (41.27 s) and at every commit after it.

## The address-of fix

Commits `49f771766` and `c7c27ad89` (`scripts/objcmp.sh`):

- The seven probes of `../wavefront-opt-review-2026-12-12/wavefront-address-of/` exit as clang -O0
  does.
- `sqlite3.c`, `shell.c` and Lua's 34 units compile to the head's objects byte for byte.
- A first version that marked any name behind a run of `(` also changed Lua's `tablerehash`. Its
  `lmod` reads `(s) & ((nsize) - 1)`, and the scan treats a binary `&` after `)` as unary. The
  narrowing removed that.

## Per-stage counters at the head (`9700x/x4/stages-h4.txt`)

`buster-wf --perf-stages 5`, all passes at a 100% running share. The compile alone reads 51.94 M
user cycles and 110.5 M instructions.

| `LEX` | `INTERN` | `PP` | `STRUCT` | `FILE_SCOPE` | `FUNC_BODY` | `ENCODE` | `ELF_WRITE` | sum |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 9.70 | 4.60 | 6.77 | 0.31 | 2.46 | 27.13 | 1.78 | 0.22 | 52.96 M |

`9700x/x4/h4-sym-cycles.txt` gives cycles by symbol over 40 cold compiles. `wf_lex_tile_core` is
8.75%, the two body functions 7.75% and 6.28%, `wf_warp_inactive_if` 3.67% and
`wf_handle_directive` 3.21%.

## X4: block placement and inlining from a profile, and code size

`scripts/pgo.sh` builds the drivers with `-fprofile-instr-generate`. `scripts/train.sh` trains
them on Lua's 33 units, `shell.c`, RAD's `raddbg_main.c` and 200 musl units, never on
`sqlite3.c`. The drivers end with `_exit`, so the instrumented builds take `-D_exit=exit` to
write their profiles. The rebuild uses `-fprofile-instr-use`.

| `sqlite3.c` | head | profile build |
| --- | ---: | ---: |
| `FUNC_BODY` cycles | 27.125 M | 26.808 M |
| its L1I misses | 644 K | 505 K |
| its op-cache misses | 7.74 M | 7.56 M |
| its mispredicts | 475 K | 486 K |
| slots the front end left empty | 148.6 M | 147.5 M |
| cold, paired (31 rounds) | 10.625 ms | 10.676 ms (ratio 1.006; A/A 1.000) |

- **Gate.** The issue gated X4 at `FUNC_BODY` 22 M and refuted it below a gain of 1.3 M. The gain
  in `FUNC_BODY` cycles is 0.32 M. L1I misses fell by a fifth with no change in cycles, so they are
  not the cost. The verdict rests on those counters. The elapsed ratios are one layout each and
  decide nothing.
- **Code size** (`9700x/x4/pair-size.raw`). The whole engine at `-Os` reads 0.995 of the head and
  at `-O2` 0.995, both inside the noise; the binary shrinks from 1.69 to 1.62 MB.
- **What this covers.** Profile-driven block placement and inlining under GNU ld, and size.
  Function order is pinned by the engine's section attributes, and machine-function splitting was
  not tried.

## The M2 rows at the head (`9700x/m2-head/`, `scripts/m2table.sh`)

One placement, timed without a launcher; `wf_bench` single mode with `perf stat` counters.

| row | gate | head |
| --- | ---: | ---: |
| `sqlite3.c` cold | | 10.568 ms, 0.900 GB/s; 52.9 M user and 5.12 M kernel cycles |
| `syn_macros_heavy` | 42 ms | 31.2 ms, met |
| `raddbg-assets.c` | 1.04 ms | 0.662 ms, met |
| 500 empty units, a process each | 66.8 ms | 46.3 ms, met |
| c-testsuite, a process each | 50.6 ms | 44.2 ms, met |
| Lua, a process each | 37.4 ms | 34.1 ms, met |
| musl's 1,336 units, a process each | 520 ms | 411.5 ms, met |
| c-testsuite, one process | 4.36 ms | 3.365 ms, met |
| Lua, one process | 14.9 ms | 11.77 ms, met |
| musl, one process | 35 ms | 48.96 ms |
| `syn_headers_200`, one process | 3.2 ms | 6.00 ms |
| cold kernel cycles | 4.5 M | 5.12 M |

## Checks that decide the remaining experiments (`9700x/checks/`, `9700x/x6/`, `scripts/checks1.sh`)

- **The lexer's events are the front end's largest lever.** On preprocessed `sqlite3.i` (staged
  clang `-E -P`), `LEX` is 1.23 M; on the raw file it is 9.70 M. About 8.5 M of `LEX` is
  comments, directives and skipped groups, not tokens. `INTERN` is 4.30 M against 4.60 M, so names
  cost the same either way.
- **`syn_headers_200` can reach its gate.**
  - The header once plus all 200 unit bodies in one unit compiles in 0.613 ms.
  - 500 empty units in one process take 1.226 ms, 2.45 µs a unit.
  - So the batch's floor is about 1.1 ms against today's 6.0 ms: preamble reuse has about 4.9 ms
    to take.
- **musl's batch gate is out of X6's reach.** 35 ms needs 28.5% off 48.96 ms. The batch profile
  (`9700x/x6/h4-musl.txt`, which includes the shell loop's own samples) puts replay, recording,
  matching and re-lowering of headers near 40% of user cycles. About half of musl's units have a
  reusable preamble.
- **The cold kernel gate traded against user cycles.** Kernel cycles of `sqlite3.c` by commit,
  from the previous session's binaries:

  | commit | kernel cycles | faults | user cycles | elapsed |
  | --- | ---: | ---: | ---: | ---: |
  | M0 | 4.87 M | 1,207 | 56.07 M | 11.070 ms |
  | M2.1 | 4.36 M | 777 | 55.30 M | 10.818 ms |
  | M2.2 | 4.39 M | 780 | 53.76 M | 10.550 ms |
  | M2.3 | 4.78 M | 944 | 53.28 M | 10.546 ms |
  | M2.4 | 4.79 M | 1,002 | 53.47 M | 10.611 ms |
  | M2.5 | 5.00 M | 1,091 | 52.96 M | 10.528 ms |
  | M2.6b | 5.07 M | 1,100 | 52.75 M | 10.473 ms |
  | head | 4.99 M | 1,100 | 52.81 M | 10.482 ms |

  M2.3's 2 MB table slab and M2.5's huge-page buffers added about 0.6 M kernel cycles and 320
  faults. User cycles fell by more, and elapsed time fell by 0.07 ms over the same commits.

## Files

- `scripts/`: the builds, the lock wrapper, the paired timer, the object comparison, the profile
  probe and its training set, the symbol profile.
- `9700x/`: the raw paired samples, the stage counters, the symbol and line profiles
  (mispredicts by symbol in `x4/h4-bm-sym.txt`; the lexer by source line in
  `x4/h4-lex-lines.txt`), the M2 rows, the batch profiles, the checks, and the hot symbols'
  addresses by build and pad.
