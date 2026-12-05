# #3820's switch: G1, the tape path against the direct path (2026-12-05)

[buster#3820](https://github.com/buster14a/buster/issues/3820) (#3817's step 1) makes a plain `-c` the tape path's
and deletes the direct path. [#3817](https://github.com/buster14a/buster/issues/3817)'s G1 asks, at the switch, that
the tape path compile faster than the path it leaves on `sqlite3.c`, Lua's units, musl's 1,355 and an empty unit, and
that its code be no slower on `speedtest1`, Lua's five scripts and the musl workload.

## How

- One binary, buster `c84011a1` (`results/buster.commit`, the branch before the switch), Release, built on the 9700X:
  `--tape -c` is the tape path (then the full pipeline where it leaves a unit), `-c` the direct path (then the full
  pipeline). The default `-c` after the switch is the first.
- `scripts/` is the harness: `setup.sh` (the tree, its build, the command lists), `census.sh` (each list once with
  each path's log of reasons, untimed), `compile-job.sh` (rounds of each list by each path through
  compiler-comparison-2026-11-30's `runlist`, on CPU 2, the paths' order alternating a round, round 0 a warm-up,
  `perf stat` around `taskset`'s child), `link.sh` and `musl-link.sh` (each path's `speedtest1`, Lua and musl
  workload, linked by clang; their outputs checked), `runtime-job.sh` (each program's rounds the same way), `run.sh`
  (the order). Every step holds `exclusive.sh` for one step.
- The inputs are compiler-comparison-2026-11-30's: the frozen corpus's `sqlite3.c`, Lua 5.4.8's 33 units, musl's
  1,355 units with its own flags, and an empty `.c` file compiled 500 times a round.
- `scripts/summarize.sh` gives `summary.tsv`, the medians of rounds 1 and up.

## The compile

| Corpus (rounds) | Direct path | Tape path | Change | User cycles | Kernel cycles |
| --- | ---: | ---: | ---: | ---: | ---: |
| `sqlite3.c` (11) | 17.51 ms | 14.31 ms | **-18.3%** | 83.9 M to 68.9 M | 11.5 M to 8.4 M |
| Lua's 33 units (11) | 54.42 ms | 37.32 ms | **-31.4%** | 211.6 M to 143.7 M | 87.8 M to 60.7 M |
| musl's 1,355 units (5) | 1,064.8 ms | 918.6 ms | **-13.7%** | 3,480 M to 2,852 M | 2,377 M to 2,200 M |
| 500 empty units (11) | 74.97 ms | 80.87 ms | **+7.9%** | 100.2 M to 106.1 M | 304.5 M to 330.8 M |

The census (`results/census/`): the direct path left Lua's `lvm.c` ("constant conversion the full pipeline
questions") and 344 of musl's units; the tape path left none of Lua's and 291 of musl's (236 of them for a
`-Wparentheses` family warning the full pipeline prints).

**The empty unit is slower by the tape path.** Per compile, 0.162 ms against 0.150: 10 K more user cycles and 42 K more
kernel cycles, on 11 K fewer user instructions and fewer page faults (85 against 106, `results/empty-probe/`). The
9700X's transparent huge pages are `always`; the tape path maps its front's heap afresh and its first write takes a
2 MB page, which the kernel clears whole, where the direct path gave a unit under 1 MiB base pages (its arenas
`MADV_NOHUGEPAGE`, 128 KB populated): `results/empty-probe/`'s straces of one compile each show both.

## The code

| Program (rounds) | Direct path's build | Tape path's build | Change | User instructions |
| --- | ---: | ---: | ---: | ---: |
| `speedtest1` (11) | 273.06 ms | 246.57 ms | **-9.7%** | -26.1% |
| Lua `arithmetic` (11) | 57.45 ms | 60.19 ms | **+4.8%** | -19.2% |
| Lua `calls` (11) | 34.44 ms | 40.95 ms | **+18.9%** | -15.2% |
| Lua `closures` (11) | 98.58 ms | 98.42 ms | -0.2% | -16.3% |
| Lua `strings` (11) | 72.64 ms | 66.33 ms | **-8.7%** | -18.1% |
| Lua `tables` (11) | 78.90 ms | 78.45 ms | -0.6% | -17.5% |
| musl workload (11) | 427.04 ms | 449.61 ms | **+5.3%** | -20.2% |

Every program's output is the same by both builds (`results/quality/check.log`). Profiles of one run each
(`results/profile/*.top`, `perf record -e cycles:u`, CPU 2):

- **Lua's `calls` and `arithmetic`: `lvm.c` moved from Tier 0's code to the tape path's.** The direct path left
  `lvm.c` to the full pipeline, so the direct path's build ran Tier 0's `luaV_execute`, which keeps its locals in
  callee-saved registers (homes). The tape path compiles it itself, without homes: in `calls` its `luaV_execute` takes
  883 samples against 641 (+38%), while `luaD_precall` and `prepCallInfo` (`ldo.c`, which both paths compile) take
  127 against 159 and 120 against 140.
- **musl: small leaf functions.** Most of the +4.6% of samples is in mallocng's helpers (`get_stride`, `a_ctz_32`,
  `size_to_class`, `get_meta`, `__libc_malloc_impl`, `__libc_free`) and `wrapper_cmp`, all compiled by both paths.
  The direct path compiled a leaf like `get_stride` without a frame and kept its parameter in its register; the tape
  path makes a frame, stores the parameter and reloads it for each use. (Its `GOTPCRELX` loads are relaxed to
  immediates by the static link, so they cost nothing here.) qsort's `sift` and `cycle` and printf run faster by the
  tape path.

Both gaps are #3817's step 5 (homes): a function's census before its code, its scalars in callee-saved registers.

## The decision

Asked on 2026-12-05 whether the code's regressions hold the switch, the owner chose to switch once the empty unit
compiles faster, by #3820's stated gate (compile speed on the four corpora, and G2), and to leave the code to step 5's
homes, with these measurements on record.

## The empty unit, after the decision

Each probe below times 500 empty compiles and Lua's 33 units a round with the direct path's build in the same rounds
(`runlist` on CPU 2 under `taskset`, `perf stat` inside it), the variants' order rotating each round, round 0 a
warm-up; the medians are of rounds 1 and up (`scripts/heap-summarize.sh`). Each probe's directory under `results/`
has its rounds, its builds' logs and `summary.tsv`; `scripts/` has each probe's script and patch. Absolute times move
between probes with the host (the direct path's 500 compiles took 71.28 to 74.25 ms); compare within a probe.

| Probe (rounds) | What it tried | Direct path | Tape path, before | Tape path, after |
| --- | --- | ---: | ---: | ---: |
| `heap-probe` (9) | c84011a1 with a knob: a main file under 64 KB takes a heap of base pages (`tape1`), and 2,048 first identifier slots (`tape2`) | 74.01 ms | 80.27 ms | 82.82, 78.37 ms |
| `small-probe` (10) | c84011a1 with `small-probe.patch`'s bits: 1 a small unit's base pages and 2,048 slots, 2 the huge-page mode read only where a span needs it, 4 `tape_intern` without its padded copy, 8 a small unit's tables starting small | 74.25 ms | 79.78 ms | 75.95 ms (bits 15) |
| `switch-probe` (10) | the branch's merge (`bd2a275e`) with `small-unit.patch` (a9acc98e's change: the above as a small unit's, one populate call, the ELF writer's tables in one span, the states laid out so that an empty unit writes fewer of their pages, one `fstat` fewer), against `small-probe`'s bits 15 | 71.28 ms | 73.27 ms | 72.20 ms |
| `near-probe` (10) | a9acc98e with `near.patch`: the tables every unit writes in the reservation's first 768 MB, the reservation aligned to a gigabyte, so that an empty unit's pages need fewer page tables; and without the populate (`nearnp`) | 72.13 ms | 72.51 ms | 72.65 ms; 76.80 ms |
| `small3-probe` (16) | a9acc98e with `small3.patch` (efe9005a's change: a small unit's window 512 tokens and segment 128, its macros 288 past the main file's share, the paste sink made at its first use, the populate ending at the page the texts end in) | 72.71 ms | 72.96 ms | **71.68 ms** |

- **Where a9acc98e left the empty unit** (`switch-probe`'s `faults.*.txt`, `perf trace -F all` of one compile each,
  and `kprof.*`, the kernel's samples of 500 compiles): the direct path took 26 faults in the executable and 80 in
  anonymous memory; the tape path 30 and 54, and populated some 57 pages besides. Its user cycles were 5.5 M fewer a
  round than the direct path's, its kernel cycles 11 M more.
- **The populate's unwritten pages**: a build that maps each heap block's resident pages after a compile (in the
  container, the layout being the build's whatever its configuration) found that a9acc98e's small unit populated 61
  pages of the front's heap and wrote 50: the middles of the tables a small unit's window and segment size (the tape,
  the raw sink, the lexer's word lists), the macros' last two pages, the paste sink's 5 KB and a page past the texts.
  efe9005a populates 52 and writes 47; every object is the same bytes. The build's probe (the setup's ticks and the
  heap's listing) is `scripts/heap-listing.patch`, written against 38575132.
- **`small3-probe`**: the tape path took 71.68 ms against the direct path's 72.71 (-1.4%; faster in 13 of the 16
  rounds, paired by round) and a9acc98e's 72.96: user cycles 93.3 M against 98.4 M, kernel cycles 293.6 M against
  293.5 M (a9acc98e 300.0 M). Lua's units took 39.75 ms, as a9acc98e's 39.70 (the direct path 56.47).
- **What didn't pay**: the near region moved the empty unit by nothing (72.65 ms against 72.51) and Lua's units by
  -0.38 ms of rounds that spread 1.1 ms; it is not in the branch. Without the populate, a small unit's pages faulted
  one at a time cost 4.2 ms more than with it (`nearnp` against `near`).
- **The executable's code** (`results/start-trace/`, `compiler start-trace` of an empty unit's `-c` by a9acc98e's
  build): 227 of the 265 functions it ran are in `.text` outside the start's order, in 17 windows of 64 KB, among
  them the include search's setup and the predefined macros' options the tape path's driver reads, and the tape
  path's own unit; `cmake/BusterStartOrder.txt` was traced before the switch. On this host the binaries were on
  tmpfs, whose large folios map more than a window a fault, and the tape path took 4 more faults in the executable
  than the direct path. Not changed here.

## G1 at the switch's last commit

`scripts/final-g1.sh` repeats the first G1 run's compile (the same inputs, lists, rounds and timing) with two Release
builds, each from its own tree on the 9700X: the default `-c` of `efe9005a` (`results/final/final.commit`, the
branch's last commit: the tape path, then the full pipeline) against `-c` of `c84011a1` (`direct.commit`: the direct
path, then the full pipeline). A census first ran each list once by each path with its log of reasons, untimed.

| Corpus (rounds) | Direct path | Tape path | Change | Rounds faster | User cycles | Kernel cycles |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3.c` (11) | 17.49 ms | 14.28 ms | **-18.4%** | 11 of 11 | 84.0 M to 69.5 M | 11.7 M to 8.4 M |
| Lua's 33 units (11) | 54.77 ms | 37.43 ms | **-31.7%** | 11 of 11 | 212.2 M to 144.2 M | 88.4 M to 61.1 M |
| musl's 1,355 units (5) | 1,063.7 ms | 919.0 ms | **-13.6%** | 5 of 5 | 3,478 M to 2,837 M | 2,375 M to 2,213 M |
| 500 empty units (11) | 76.25 ms | 73.82 ms | **-3.2%** | 10 of 11 | 99.9 M to 92.5 M | 310.4 M to 304.5 M |

The census (`results/final/census/`) is the first run's: every compile exited 0 by both builds; the direct path left
Lua's `lvm.c` and 344 of musl's units, the tape path none of Lua's and 291 of musl's. The tape path is faster on all
four inputs, which with step 1's G2 (the stated compile count's move, -0.26%) is the gate the owner set for the switch.
