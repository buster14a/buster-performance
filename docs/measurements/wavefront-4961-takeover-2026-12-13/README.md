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

## X1a, X2, X3, X5 and the guard (added later the same day)

### X1a: a comment that closes in the next block stays in the lexer's loop (kept)

Commit `b8ec3d14a`.

- **What changed.** `wf_lex_tile_core` absorbed a comment only when it closed inside its own 64-byte
  block; any other went through the block-comment warp. A comment that closes in the next block is
  now masked in place, and the loop resumes after it.
- **Counters** (`counters/`, a local copy with event counters, on `sqlite3.c`):
  - 63,113 loop iterations, 28,849 of them with a special byte.
  - Comments: 7,666 absorbed in their block, 7,445 now absorbed across into the next, and 6,332
    still through the warp (1.9 MB, 301 bytes on average).
- **Stages** (`9700x/x4/stages-x1a.txt`). `LEX` reads 9.562 M cycles against 9.697 M, and 21.50 M
  instructions against 21.65 M. Between the two runs, stages that X1a does not touch moved by as
  much: `PP` +0.18 M and `FUNC_BODY` −0.13 M. So the cycle difference is unresolved. The evidence
  is 0.148 M fewer instructions and 7,445 fewer warp trips.
- **Timing** (`9700x/x4/pair-x1a.raw`, three placements each, 31 rounds, objects identical): the
  head reads 10.642, 10.663 and 10.608 ms, X1a 10.656, 10.624 and 10.537 ms. That is inside the
  placement spread, so the counters decide: kept.
- **What it says about the rest of `LEX`.** Moving 7,445 comments off the warp left cycles within
  the noise of untouched stages, so warp trips are not where the lexer's time goes. `LEX` takes
  7 K mispredicts on `sqlite3.i` and 135 K on the raw file, roughly two per iteration with a special
  byte. On the raw file an iteration costs about 73
  cycles against about 28 on preprocessed text. The 28,849 iterations with a special byte carry
  about 98 cycles each beyond a plain one, about 2.8 M in all. That special path, the skip loop
  (about 2.0 M) and directive handling with `#if` evaluation (about 2.5 M) are what is left of the
  8.5 M of events.

### X1's special-byte path, as re-claimed (refuted as written, by estimate; `counters/x1-special-iterations.txt`)

The plan was to carry a block-comment mask across blocks, so that blocks whose only specials are
comment boundaries skip the special branch. Its gate was `LEX` mispredicts down by 20 K with
instructions not up.

- **The population.** Of the 28,849 special iterations on `sqlite3.c`, 12,724 have only comment
  boundaries, absorbed in their block. Another 4,584 have a comment that runs on past the block, and
  1,748 warp. The rest are strings, characters, `#` and a few divisions.
- **Instructions decide it.** The absorption the change would remove is about 0.45 M instructions,
  about 7 an iteration over 63,113 iterations. Two compares and their mask moves, the opener and
  closer masks and the carried state cost about 20. Instructions would rise by about 0.8 M.
- **Mispredicts fall short too.**
  - A branch with no pattern, taken in a fraction p of N executions, mispredicts about 2·p·(1−p)·N
    times: 31.3 K now, and 24.0 K with every comment-only block moved off it.
  - Calibrated against the branch records, the model reads low. The test's share of the lexer's
    flagged records (0.17 of 0.54) times `LEX`'s 133.5 K is about 42 K, so the saving at the test
    scales to about 9 K.
  - With the absorption loop's tests (lines 2384 and 2395, about 17 K together, roughly half in the
    blocks moved), it is about 17 K against 20 K.
- **Verdict.** It fails both halves of its gate, so it was not built. Like X1b and X1c, any per-block
  work in the lexer's loop costs more than the events it saves.

### X1b: strings absorbed as one token in the vector emission (refuted, reverted)

- **What was tried.** A string that closes in its block, with no backslash or newline inside and no
  prefix before it, was masked like a comment and emitted as one `WF_TOK_STR` token in the same
  vector pass. The aim was to save the loop's restart after each string.
- **Result for this form** (`9700x/x4/stages2-x1a.txt` against `stages2-x1b.txt`). Objects were identical.
  `LEX` instructions rose from 21.50 to 22.53 M and branches from 3.10 to 3.18 M, while mispredicts
  went from 133.7 K to 132.8 K. Cycles moved within the noise of the untouched stages. Reverted.

### X1c: the emission's two extra stores unconditional (refuted, reverted)

- **Attribution.** Mispredicts by instruction in `wf_lex_tile_core` (`9700x/x4/x1a-lex-bm-annot.txt`,
  `scripts/annot.sh`; sampled with skid) pile on the emission's stores (lines 2570 to 2580) and the
  loop's top (2313 to 2323).
- **What was tried.** The nearest data-dependent branch was "more than 32 tokens in this block", so
  the stores of tokens 32 to 63 were made unconditional.
- **Result** (`stages3-x1a.txt` against `stages3-x1c.txt`). Objects were identical. Branches fell
  by 59 K and instructions rose by 0.27 M; mispredicts stayed at 133.5 K against 133.6 K, so that
  branch was predicted. Reverted.
- **What is left, from branch records** (`9700x/x4/x1a-lbr-misp.txt`, `scripts/lbrmisp.sh`). Zen 5's
  branch records carry a mispredict flag and the branch's own address, so they have no skid.
  - **The lexer's top source** is its special-byte test, `if (hi_mask != 0u)` at
    `c_wavefront_lex.c:2373`. It is taken in 28,849 of 63,113 iterations.
  - **Next in the lexer:** whether an absorbed comment closes in its block (2395), and the directive
    chain's `#` test (1842).
  - **In the body:** the statement dispatch at `c_wavefront_lower.c:10480` and `:10722`, and the
    expression loop's kind test (5411).
  - **No branch dominates.** The largest is about a ninth of the mispredicts in these three
    functions; even removing it outright would be worth about 0.3 M cycles.

### X2: names in the lexer (refuted as written)

From the symbol profile of cold compiles:

- **The short-name path is at its kernel.** The batch path for names of at most eight bytes,
  `wf_intern_batch_t1s_4w`, is about 1.44 M cycles in place, against its standalone 1.6 M.
- **The rest of `INTERN`** (4.6 M) lies elsewhere:
  - the 9-to-24-byte table (`wf_intern_batch_t1_2w`, about 0.85 M);
  - the miss paths (`wf_intern_resolve_t1_misses_cold` and `wf_intern_resolve_t1s_misses_cold`,
    about 0.95 M; `wf_t1_intern_24_entry_cold`, about 0.54 M);
  - the block scan (`wf_intern_block`, about 0.53 M).
- **Verdict.** Moving the short names into the lexer would act on the part already at its kernel. A
  re-scoped X2 would target the misses and the longer names.

### X3: macros (profiled, not built)

- **The cost.** `PP` is 6.77 M cycles over 27,209 stops, 249 a stop. By function:
  - `wf_pp_expand_tile_phase2_cold`, about 1.77 M (65 cycles a stop over all stops);
  - `wf_pp_phase2_slow_stop_cold`, about 0.88 M;
  - the general path `wf_pp_expand_stream_cold`, about 0.82 M (about 200 slow stops, some 4,000
    cycles each);
  - macro bodies through `wf_pp_lex_buffer_cold`, about 0.71 M;
  - `wf_pp_intern_baked` and `wf_pp_try_flatten_func_cold`, about 0.48 M each.
- **By plan kind** (M0's census): 13,463 stops are single-token or empty plans, 5,407
  `func_d1b`, 3,774 two-argument plans, 1,994 object-like plans, 193 `slow_prosser` and 9 dynamic.
- **Verdict.** More work on the general path can take at most about 0.8 M of the 4.3 M that the
  2.5 M gate needs. The targets are phase 2's cost a stop and the slow-stop path.

### X5: spans in the encoder (refuted as written)

- **The encoder already works in spans.** It encodes the buffered micro-ops in 290 flushes of about
  1,100 each on `sqlite3.c`, with 0.7% of slots padded.
- **Its cost is per micro-op.** `ENCODE` is 1.78 M cycles, 16.8 instructions a micro-op at IPC 3.0.
  Reaching 2.5 cycles a slot needs fewer than 7.5 instructions a micro-op, a rewrite of the per-lane
  field assembly.
- **Bound.** At most about 1 M cycles, under 2% of the compile.

### The guard on generated code (`9700x/guard/guard-x1a.txt`, `scripts/guard.sh`)

X1a against `20e433ba`, objects of `sqlite3.c`, `shell.c` and Lua's 33 units:

- **Size.** `.text` totals 2,424,896 against 2,428,296 bytes, with 11 of 35 objects identical.
- **Run time**, medians of 11 runs. Every output is identical, and all are within the issue's 3%:

  | program | X1a | `20e433ba` | change |
  | --- | ---: | ---: | ---: |
  | SQLite on the gates' `bench.sql` | 77.65 ms | 76.92 ms | +0.9% |
  | Lua `arithmetic` | 61.19 ms | 60.45 ms | +1.2% |
  | Lua `calls` | 36.96 ms | 36.98 ms | 0.0% |
  | Lua `closures` | 105.75 ms | 107.64 ms | −1.8% |
  | Lua `strings` | 69.12 ms | 67.29 ms | +2.7% |
  | Lua `tables` | 81.50 ms | 81.18 ms | +0.4% |

- **Gates.** `wf_gates` passes 9/9 at `b8ec3d14a`.

## Mispredicts by source line (`9700x/x4/x1a-bm-lines.txt`, `scripts/proflines2.sh`)

`branch-misses:u` over 40 compiles of `sqlite3.c` with the debug driver, in the two body functions
and the lexer core:

- **Unattributed.** The largest buckets have no source line: `wf_lower_expr_complex` 2.1%,
  `wf_lower_function_body_fast` 1.3% and `wf_lex_tile_core` 1.1% of all mispredicts.
- **Two dispatch chains** in `wf_lower_function_body_fast` hold about 4% together:
  - lines 10467 to 10494: the statement's first token as an identifier, and a label's `:`;
  - lines 10692 to 10730: `if` and `while` and their neighbours.
- **The member cache's hit test** (`c_wavefront_lower.c:654-656`) and the expression loop's kind
  dispatch (lines 5408 to 5414) follow, each under 1%.

The body's mispredicts are spread over kind dispatch. No branch is a single target.

## Final numbers (`9700x/final/pair-m0-final.raw`)

M0 against the final head (`b8ec3d14a`), three placements each, plus the handoff's M0 binary, in one
interleaved run of 31 rounds:

| | pad 0 | pad 1,040 | pad 2,096 |
| --- | ---: | ---: | ---: |
| M0, rebuilt | 11.652 ms | 11.689 ms | 11.634 ms |
| final head | 10.773 ms | 10.905 ms | 10.758 ms |
| ratio, per round | 0.924 | 0.933 | 0.925 |

The handoff's M0 binary reads 11.354 ms in the same run. The final head is therefore 0.92 to 0.95
of M0.

- **Absolute times depend on the run's neighbours.** Timed alone (next table) the same binary reads
  10.43 to 10.54 ms, 0.90 to 0.91 GB/s. Next to near-identical builds it read 10.61 to 10.66 ms, and
  next to M0 builds 10.76 to 10.91 ms.
- **The ratios are stable:** against M0 they are 0.91 to 0.93 in either setting.

## The M2 rows at the final head (`9700x/m2-final/`)

`scripts/m2table.sh`, one hold per build. The final head (`b8ec3d14a`) at three placements, and M0
rebuilt, pad 0, as the like-for-like reference. Milliseconds:

| row | gate | M0 | final, pad 0 | pad 1,040 | pad 2,096 |
| --- | ---: | ---: | ---: | ---: | ---: |
| `sqlite3.c` cold | | 11.482 | 10.536 | 10.430 | 10.431 |
| `syn_macros_heavy` | 42 | 55.41 | 31.03 | 30.39 | 31.11 |
| `raddbg-assets.c` | 1.04 | 1.811 | 0.678 | 0.663 | 0.666 |
| 500 empty units, a process each | 66.8 | 78.57 | 46.39 | 46.32 | 47.01 |
| c-testsuite, a process each | 50.6 | 56.29 | 44.43 | 44.21 | 44.78 |
| Lua, a process each | 37.4 | 34.86 | 34.14 | 34.11 | 34.21 |
| musl's 1,336 units, a process each | 520 | 546.6 | 413.9 | 415.2 | 418.5 |
| c-testsuite, one process | 4.36 | 4.742 | 3.362 | 3.354 | 3.353 |
| Lua, one process | 14.9 | 13.43 | 11.75 | 11.77 | 11.76 |
| musl, one process | 35 | 66.27 | 48.83 | 48.85 | 48.93 |
| `syn_headers_200`, one process | 3.2 | 17.43 | 6.018 | 5.954 | 5.976 |

Every row met its gate except musl's batch and `syn_headers_200`. Lua's per-process row was already
under its gate at M0. With the preamble pool (next section), `syn_headers_200` reads 2.22 ms and
meets its gate; musl's batch reads 48.7 to 48.9 ms.

## M2.6c: the batch preamble pool, built (`9700x/m26c/`)

Re-claimed after the closing comment and built on buster `7ca99f619`, `7fcbb1c13`, `bea48b8e7` and
`81e37c844`.

- **The kernel gate first** (`9700x/m26c/gate-1-syn_headers_200.txt`). A prototype snapshot of what
  `syn_api.h`'s preamble leaves, restored by overwrite: 82 ranges, 239,706 bytes. Reset plus restore
  took 3.19 µs on the 9700X against the gate's 10.5 µs, and all 200 objects matched.
- **What was built.** A batch keys each unit's leading block on its `#include` list, ignoring
  comments and spacing, plus the unit's directory when an include is quoted and the configuration.
  It compiles the block alone on the key's second sight, stores the state as records, and restores
  them for every later unit with that key.
  - **Reach on musl.** 1,144 of 1,336 units have a block, with 444 keys and 574 reuses on second
    sight (`scripts/canon.py`). Keying on the exact bytes reached 474; adding leading `#define`s
    reached 600 with 138 more keys.
  - **The design and its refusals** are in `docs/commands/wavefront.md`.
- **Faults the checks found before the numbers:**
  1. Records and signatures are numbered from 1, so the capture missed the last of each. A restored
     `ceil.c`, in a shuffled musl batch, called `fp_force_evall(long double)` through the signature
     an earlier unit had left in that slot.
     - How it was found: `scripts/pairdiff.sh` saw 8 objects differ from the pool-off batch.
       `scripts/ddmin.py` reduced the prefix to three units: `__rem_pio2.c` and `__cosdf.c` (the
       key's first sight and capture), then `x86_64/fma.c`.
  2. The flat expansion path evaluates `__BASE_FILE__` without the hook the other path has, so a
     block using it was captured. Its fixture caught it.
  3. The capture copied every identifier-indexed array, reset, and diffed twice. That cost 14.7% of
     a cold musl batch's user cycles, and made the batch 16% slower with the pool than without
     (`time-first/`, `counters/musl-profiles-off-first-final.txt`). It now diffs once, against the
     reset state computed from the predefine snapshot.
- **Fixtures** (`fixtures-check.txt`). `tests/wavefront/preamble/check.sh` runs in `wf_gates`' `self`
  gate. It asserts restored, captured and refused counts (8, 3, 5), compares pooled and plain batches
  in three orders, and compares each unit alone with the production driver's pooled batch (0 of 27
  differ).
  - **The first `__LINE__` fixture was captured, not refused.** The header replay defines such a
    macro lazily, so the flag is only set when a unit's body first uses it, which both paths then do
    alike. All its units used the macro on one line, so they could not catch a carried-over line
    either.
  - **The refusal now fires twice:** for a header the replay recorder gives up on, which the capture
    therefore parses fresh, and for a header that expands its own `__LINE__` macro at file scope. The
    line units use different lines.
- **Correctness** (`batch-vs-single.txt`, `check-final/`):
  - Pooled batches in given, reverse and shuffled order write each unit's single-compile object:
    1,336 of 1,336 musl units and 200 of 200 syn units, with `2e0e9f80` and `12c79b4b` from #4992
    applied.
  - Without them, `erff.c`, `sinl.c` and `tanl.c` differ from their single compiles in every order,
    with or without the pool. `2e0e9f80` (label offsets left from an earlier tile or unit) makes them
    agree. Its message says only a branch to a label that is never placed meets that leftover, so
    these three well-formed units branch to such a label, which is a parsing gap of its own.
  - `wf_gates` passes 9/9. That includes the ASan+UBSan batches of musl and Lua, which now run the
    pool.
  - Single-unit objects are unchanged (36 of 36), and `sqlite3.c` runs 2.1 K more instructions
    (+0.002%).
- **Timing** (`time-final/`). Whole batches in fresh processes, at three placements: the pre-pool
  build, the pool build with `--no-preamble-pool`, and the pool build with the pool on. Medians of 31
  rounds, in milliseconds:

  | row | gate | pre-pool | pool off | pool on |
  | --- | ---: | --- | --- | --- |
  | `syn_headers_200`, one process | 3.2 | 6.024 / 5.970 / 5.927 | 6.021 / 5.968 / 5.917 | 2.226 / 2.223 / 2.218 |
  | musl, one process | 35 | 49.39 / 49.62 / 49.66 | 48.98 / 49.35 / 49.18 | 48.70 / 48.91 / 48.84 |
  | c-testsuite, one process (`time-final-ctest-lua/`) | 4.36 | 3.389 / 3.392 / 3.408 | 3.396 / 3.392 / 3.381 | 3.170 / 3.181 / 3.186 |
  | Lua, one process (no blocks: the control) | 14.9 | 11.735 / 11.776 / 11.769 | 11.710 / 11.736 / 11.708 | 11.724 / 11.732 / 11.684 |

  - **`syn_headers_200` meets its gate**: 0.37 of the pre-pool time, from one capture and 198
    restores (the first unit only adds the system include directories).
  - **c-testsuite gains 6.5%**, from 2 captures and 53 restores; 158 of its 220 units have no
    block. Lua has no blocks and does not move.
  - **musl gains 0.6 to 0.9%**, the same binary on against off; it is 1.4% against the pre-pool
    build. A warm in-process loop gains 28% (26.0 to 18.7 ms in `--bench-restore`). The cold run executes 13% fewer user instructions (589.9 M against
    680.7 M) for only 3% fewer user cycles, and 4.8 M more kernel cycles
    (`counters/musl-perfstat-final.txt`).
  - Restores stream about 86 KB each from L3 or memory, so `memmove` doubles in the profile. Of the
    most used entry's 86 KB, the predefined macros the reset already puts back (most of `macros`'
    22 KB), a full copy of `arr_ht` (8 KB) and the bloom and conditional-header fields (6 KB) need
    not be copied. That is the next step for musl.

## M2 qualified with the final binary (`9700x/m2-qual/`)

`scripts/m2table.sh` on buster `3d04d8c2e`, with the pool on by default, at three placements, one
hold each. Milliseconds unless marked:

| row | gate | pad 0 | pad 1,040 | pad 2,096 | |
| --- | ---: | ---: | ---: | ---: | --- |
| `sqlite3.c` cold | | 10.472 | 10.512 | 10.470 | 0.90–0.91 GB/s |
| `syn_macros_heavy` | 42 | 30.31 | 31.42 | 31.16 | met |
| `raddbg-assets.c` | 1.04 | 0.666 | 0.676 | 0.668 | met |
| 500 empty units, a process each | 66.8 | 44.62 | 44.52 | 44.88 | met |
| c-testsuite, a process each | 50.6 | 43.46 | 43.42 | 43.70 | met |
| Lua, a process each | 37.4 | 33.91 | 34.06 | 34.07 | met |
| musl's 1,336 units, a process each | 520 | 404.5 | 405.0 | 407.5 | met |
| c-testsuite, one process | 4.36 | 3.188 | 3.184 | 3.167 | met |
| Lua, one process | 14.9 | 11.71 | 11.75 | 11.71 | met |
| musl, one process | 35 | 48.47 | 48.81 | 48.56 | **not met** |
| `syn_headers_200`, one process | 3.2 | 2.232 | 2.235 | 2.210 | met (6.0 before M2.6c) |
| `sqlite3.c` cold kernel cycles | 4.5 M | 4.82 M | 4.92 M | 4.95 M | **not met** |

Stage counters on `sqlite3.c` (`stages-final.txt`, five iterations, non-multiplexed), in M cycles:

| stage | now | gate | met |
| --- | ---: | ---: | --- |
| `LEX` | 9.61 | 4.0 | no |
| `INTERN` | 4.66 | 2.0 | no |
| `PP` | 6.85 | 2.5 | no |
| `FILE_SCOPE` | 2.45 | 2.0 | no |
| front mispredicts | 304 K | 60 K | no |

`FUNC_BODY` reads 26.97 M; its row is M3's and was withdrawn with M1.

**Why the unmet gates stay unmet, and how they connect:**

- **musl's batch** spends about 39 ms in user code cold against 18.7 ms in a warm in-process batch
  (`--bench-restore`).
  - The difference is first-time header work: fresh parsing, macro definitions, recording for replay
    and new identifiers. The profiles are in `counters/`.
  - Its kernel time (about 9 ms) is spread over about 12.8 K opens and closes, page zeroing and tmpfs
    truncation. Populating the replay pool ahead cut page faults from 8,164 to 1,551 and moved
    nothing, so it was not kept.
  - The batch therefore waits on the same front-end speed the four stage gates ask for.
- **The stage gates** are the front end's 2× to 2.7×.
  - X1b, X1c, X1's carried masks and X2 were refuted, and X3 was profiled without a lever large
    enough.
  - `FILE_SCOPE` is the nearest, at 1.23× its gate.
  - The front end is about half front-end-bound by its own counters: `LEX` loses 32.8 M dispatch
    slots, about 4.1 M of its 9.6 M cycles.

## Literals and conditionals: four miscompiles (`9700x/fixes/`)

Found while tracing why musl's `erff.c`, `sinl.c` and `tanl.c` compiled to different objects alone
and in a batch. buster commits `478915f16` and `266cef2d1`, merged with `wavefront-engine` (which
gained [#4995](https://github.com/buster14a/buster/pull/4995)'s fix of the same literal bug in
parallel) as `8fd019cd0`.

- **The bugs**, at `3d04d8c2e` and at `wavefront-engine`'s `111f48d5`:
  - A signed exponent without a `.` (`1e-3f`, `0x1p-120L`, `12e-3f`) lexes as `1e` `-` `3f`, which
    intern joins. Intern parses numbers by length bucket, so the join missed digits a shorter bucket
    had parsed, a later parse of the absorbed digits made them a stray pp-number, and the join's
    holes were compacted only when a `1.5`-style literal was in the tile too. In `erff.c` a
    conditional lost its false arm, and its never-placed label read an earlier unit's offset.
  - A lexing round could end inside a literal: the rewind of up to four trailing number pieces
    counted the operator after `1.5e-3f`, and stopped at the word in `1.e-3`.
  - A conditional's arms took no usual arithmetic conversions: `c ? int : long` zero-extended,
    `c ? float : double` returned float bits. Long double arms crashed, and GNU `a ?: b` jumped to
    a label it never placed. #4995 moved long double arms to the address path; the scalar
    conversions and `a ?: b` are this branch's.
- **Fixtures** (`tests/wavefront/values/`, in `wf_gates`' self gate): literals, a unit with no macro
  and no fraction literal, 40 conditionals, and literals at every column at tile targets 16 to 80.
  `3d04d8c2e` fails 4 of 4 units and 56 of 65 tile targets; `wavefront-engine` with #4995 fails
  `literals.c`, `cond.c` and 57 of 65 targets; the merge passes.
- **Gates:** 9/9 at `266cef2d1` (`fix-gates.txt`) and at `8fd019cd0` (`m2-gates.txt`).
- **Objects against `3d04d8c2e`** (`fixcmp.txt`, one process a unit): `sqlite3.c` and `shell.c`
  differ, 7 of 34 Lua units, 0 of 220 c-testsuite units, 53 of 1,336 musl units. A traced build
  (`scripts/trace-paths.patch`, `scripts/trace-units.sh`) logs each new path; every changed unit hit
  one (`fix-trace.txt`): integer arms widened to 64 bits in `sqlite3.c` (17 sites), Lua, musl's
  stdio and regex; long double arms in 19 musl units; the literal paths in musl's math units.
- **Objects against `wavefront-engine` with #4995** (`fixcmp-we-m2.txt`): `sqlite3.c`, `shell.c`,
  7 Lua units and 21 musl units differ, the integer-arm units above.
- **musl run** (`scripts/muslrun2.sh`; `musl-head-fix/`, `musl-we-merge/`): 16 math functions, each
  in its own process on seven inputs, against clang -O0's musl objects. `3d04d8c2e` crashed in all 9
  long double functions and got 4 float ones wrong. The fix matched in `fmaxl`, `fminl`, `fdiml`,
  `modfl` and all 7 float ones, and still crashed in long double arithmetic (`truncl`, `atan2l`,
  `atanl`, `asinhl`, `atanhl`), which #4995 fixed. At the merge 13 of 16 match; `atan2l`, `atanl`
  and `asinhl` differ in 5, 5 and 1 of 7 lines, the same as with #4995 alone (`L` literals keep
  only double precision).
- **Batch equals alone:** musl 0 of 1,336 in given, reverse and shuffled order, at the fix without
  [#4992](https://github.com/buster14a/buster/pull/4992)'s `2e0e9f80` and at the merge
  (`m2-bvs.txt`); `syn_headers_200` 0 of 200.
- **Cost** (`fix-time/`, `wf_bench --pair`):
  - against `3d04d8c2e`: `sqlite3.c` per-round ratio 1.0018 (quartiles 0.9954 to 1.0104),
    `instructions:u` +53K (+0.05%); musl's batch per-round medians 1.0050, 1.0017 and 1.0011 at
    three placements, `instructions:u` +0.03%;
  - against `wavefront-engine`: `sqlite3.c` 0.9977 (0.9947 to 1.0075). musl's batch reads 0.9758,
    but that includes the smaller preamble records, which only this branch has.

## Cold kernel cycles (`9700x/cold-kernel/`)

buster `37bbb96bf`, against the merge `8fd019cd0`. The gate is 4.5 M kernel cycles for a cold
`sqlite3.c`.

- **Where the kernel cycles went** (`kprof-m2/`, `scripts/kprof.sh`): page faults 31%, the source's
  `MAP_POPULATE` 13%, the object's write 10%, populates 9%, header opens and reads 17%. An empty unit
  costs 0.32 M, so most of it is per-unit work.
- **Faults by table** (`tables*.txt`, `faults*.txt`). A build logged every slab table's address
  (`scripts/slab-table-log.patch`), and its page faults were mapped to the tables, with the populate
  on and off:
  - `l2_idents` is used whole and read before it is written, so each of its 64 pages faulted twice;
  - the tile's second buffers took 79 faults;
  - `fn_sigs` touched 5 of its 36 populated pages, and seven identifier tables touched one page past
    their populate.
- **Changes**, each measured as a variant (`variants.txt`, `scripts/krows.sh`):
  - those tables are populated, at sizes matching what is touched;
  - the source is mapped plainly and touched once a 64 KB window, so a fault maps its fault-around
    window under one page-table lock, where `MAP_POPULATE` takes the lock once a page;
  - include directories build their bloom after 4 misses in a single compile too.
- **Results:**
  - kernel cycles 4.94 M to 4.49 M (`perf stat`), and 4.98–5.04 M to 4.56–4.72 M on the M2 table's
    `wf_bench` row;
  - page faults 585 to 467;
  - cold `sqlite3.c` per-round ratio 0.980, 0.985 and 0.986 at three placements;
  - objects identical (`fixcmp-m2-k12.txt`), `wf_gates` 9/9 (`k12-gates.txt`), batches and
    per-process lists unchanged.
- **Tried and dropped:**
  - touching every 4 KB or 16 KB (user cycles rose);
  - a `pp_spill` populate (its faults belonged to the tile buffers after it);
  - a directory read for Clang's include dir (its first probe already succeeds here);
  - 2 MB file mappings (btrfs maps no file PMDs: `FilePmdMapped` stayed 0).
- **Not reached:** converting single write faults to populates saves user time but little kernel
  time.
  - `raddbg-assets.c` pays about 0.1 M for populates it barely uses (0.64 ms against its 1.04 ms row).
  - The header arena's 2 MB huge page holds 784 KB of headers, but 4 KB pages for them would cost
    more.

## Files

- `counters/`: the event counters' diffs and their counts on `sqlite3.c` and on the header batch,
  and the census of `syn_api.h`'s preamble.
- `scripts/`: the builds, the lock wrapper, the paired timer, the object comparison, the profile
  probe and its training set, the symbol profile, and the literal and conditional checks
  (`fixcmp.sh`, `trace-units.sh` with `trace-paths.patch`, `muslrun2.sh`).
- `9700x/`: the raw paired samples, the stage counters, the symbol and line profiles
  (mispredicts by symbol in `x4/h4-bm-sym.txt`; the lexer by source line in
  `x4/h4-lex-lines.txt`), the M2 rows, the batch profiles, the checks, and the hot symbols'
  addresses by build and pad.
