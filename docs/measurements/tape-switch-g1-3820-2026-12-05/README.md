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
- The inputs are compiler-comparison-2026-11-30's: the frozen corpus's `sqlite3.c`, Lua 5.4.8's 34 units, musl's
  1,355 units with its own flags, and an empty `.c` file compiled 500 times a round.
- `scripts/summarize.sh` gives `summary.tsv`, the medians of rounds 1 and up.

## The compile

| Corpus (rounds) | Direct path | Tape path | Change | User cycles | Kernel cycles |
| --- | ---: | ---: | ---: | ---: | ---: |
| `sqlite3.c` (11) | 17.51 ms | 14.31 ms | **-18.3%** | 83.9 M to 68.9 M | 11.5 M to 8.4 M |
| Lua's 34 units (11) | 54.42 ms | 37.32 ms | **-31.4%** | 211.6 M to 143.7 M | 87.8 M to 60.7 M |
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
