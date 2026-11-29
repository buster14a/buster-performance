# The tape path's second round: its readings on the 9700X (buster#3747)

What [buster#3747](https://github.com/buster14a/buster/pull/3747) took out of the tape path's compile of the frozen
`sqlite3.c` after [buster#3745](https://github.com/buster14a/buster/pull/3745) had merged, change by change, and
what the front end's counters say bounds it now. `docs/tape-path.md` in buster has the design and what these readings
mean; [the first record](../fused/README.md) has the protocol, which is unchanged: `benchpress`, every run under the
lock by itself (`scripts/lock.sh`), pinned to CPU 2, the harness `tape_main.c` of `../fused/scripts` built by
`scripts/mk.sh NAME` from a copy of the path's sources (`scripts/push.sh` sends the working tree's), the lock's
waiting lines removed from the logs.

A build's name is a state of the path's sources:

| build | sources |
| --- | --- |
| m0 | main `7b0a94fe0` (#3745 merged) |
| n1 | `794005894`: the comments' mask by a subtraction |
| n2 | `c923ff2c6`: a skipped block without a mark |
| n3 | `12dec8d2a`: plans made by the engine (and `dbb217d5a`, the kept expansions' three corrections) |
| n4 | `a27831775`: the engine reads an invocation's frame in place |
| n5 | `c8538956d`: a paste that makes a name asks the identifier table |
| n3-o2, n3-os, n3-it100, n3-it50, n3-it500, n3-noinl | n3's sources built `-O2`, `-Os`, with `-mllvm -inline-threshold=` 100, 50 and 500, with `-fno-inline-functions` (`scripts/variants.sh`) |
| n4-rr, n4-rb, n4-rm, n4-all | n4 with the generator's emitters out of line: `tape_x_rr`, `tape_x_rb`, `tape_x_rm`, all three (`scripts/emitv.sh`) |

## The product, both ways

`results/prod-3.log` (`scripts/tree.sh`, `scripts/prod.sh`): one Release build for `znver5` at `c8538956d`, 30 runs
each, twice in turn. The first turn of the direct path ran right after the build (the load was 3.5): 17.60 ms of CPU
and 20.4 ms elapsed +- 12%.

| | `-c` | `-c --tape` |
| --- | ---: | ---: |
| elapsed | 17.13 ms (the second turn) | 13.09 and 13.04 ms |
| user cycles | 86.03 M (87.53 M in the first turn) | 66.30 and 66.21 M |
| kernel cycles | 7.84 M (9.48 M) | 4.91 and 4.76 M |
| instructions | 242.32 M | 166.47 M |
| mispredicted branches | 890 K | 788 K |
| page faults | 88 (105) | 918 to 919 |
| the object | 2,056,632 bytes | 1,449,648 bytes |

At #3745's `b1df6991` the tape path's row was 14.14 to 14.28 ms, 72.77 to 73.00 M, 4.99 to 5.14 M, 197.19 M and
797 K ([the first record](../fused/README.md)).

## The harness, build by build

`scripts/stat.sh` over a build and the one before it, twice in turn: 30 whole processes, then 31 compiles in one
process with counters.

| build | whole process | user cycles | instructions | mispredicted | 31 in a process, a compile | its cycles | log |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| m0 | 13.90 to 14.45 ms | 71.93 to 72.02 M | 197.01 M | 791 K | 13.60 to 13.68 ms | 71.26 to 71.61 M | `prof-m0.log`, `stat-n1.log` |
| n1 | 13.83 to 14.26 ms | 71.10 to 72.35 M | 195.02 M | 790 K | 13.44 to 13.53 ms | 70.36 to 70.77 M | `stat-n1.log`, `stat-n2.log` |
| n2 | 13.78 to 13.86 ms (and 14.51) | 70.82 to 71.03 M | 193.72 M | 797 K | 13.41 to 13.43 ms | 70.16 to 70.21 M | `stat-n2.log`, `stat-n3.log` |
| n3 | 12.85 to 12.97 ms | 66.13 to 66.25 M | 168.08 M | 787 K | 12.56 to 12.61 ms | 65.42 to 65.55 M | `stat-n3.log`, `stat-n4.log`, `stat-variants-n3.log` |
| n4 | 12.86 to 12.95 ms | 66.13 to 66.19 M | 168.06 M | 786 K | 12.56 to 12.66 ms | 65.43 to 65.96 M | `stat-n4.log`, `stat-n5.log` |
| n5 | 12.84 to 12.86 ms | 65.65 to 65.73 M | 166.38 M | 786 to 788 K | 12.47 to 12.49 ms | 64.93 to 65.06 M | `stat-n5.log` |

`results/prof-m0.log` and `results/prof-n3.log` are the profiles by function (`scripts/prof.sh`): at n3 the front
47.47%, the generator 49.83%, libc and the harness 2.49%. `results/misses-m0.log` has main's mispredicted branches
by function and line; `results/annotate-m0.log`, `annotate-n3.log` and `annotate-n4.log` the hottest instructions of
the functions named in them (`scripts/annotate.sh`). `annotate-m0.log` is where the engine's frame copy showed:
11.5% of `front_engine`'s cycles at the two vector loads of `const FrontFrame done = *frame;`.

## What bounds it

- **The front end's counters** (`results/fe-n3.log`, `scripts/fe.sh`: `perf stat`, user mode, 31 compiles in a
  process, a compile's share):

| | a compile |
| --- | ---: |
| cycles | 66.25 M |
| instructions, ops retired | 167.96 M, 157.70 M |
| ops dispatched from the op cache, from the decoder | 213.16 M, 21.95 M |
| cycles with the op queue empty | 18.68 M |
| dispatch slots without an op from the front end, waiting on the back end | 216.37 M, 74.78 M |
| instruction-cache tag misses, fills from the second-level cache, from beyond | 6.03 M, 1.60 M, 22.7 K |
| op-cache misses, accesses | 7.47 M, 52.69 M |
| mispredicted branches: all, indirect, taken, returns | 778 K, 204 K, 487 K, 449 |
| indirect branches retired | 744 K |
| the predictor's redirects by mispredictions, by resyncs | 981 K, 6.5 K |
| instruction TLB: first level's misses that hit the second, that miss it | 8,645, 121 |

- **Where the instruction cache's fills and the op cache's misses are** (`results/where-icfill-n3.log`,
  `results/where-opc-n3.log`, `scripts/where.sh`): the fills `tape_cc_expr` 20.14%, `tape_cc_function` 12.98%,
  `tape_cc_call` 5.00%, `front_lex_text` 3.83%; the op cache's misses 17.23%, 11.14%, 5.21%, 5.01%.
- **The hot code's footprint** (`results/footprint-n3.log`, `scripts/footprint.sh`: `cycles:u` samples over 100
  compiles by the 64-byte line of their address): the generator's samples 50% on 74 lines, 80% on 259, 90% on 430,
  95% on 599, 99% on 959 of 1,271 touched; the front's on 47, 161, 274, 394 and 606 of 814.
- **Other ways of building it** (`results/variants-n3.log`, `results/stat-variants-n3.log`): user cycles of a whole
  process, for n3's 66.19 to 66.25 M:

| | user cycles | instructions | mispredicted |
| --- | ---: | ---: | ---: |
| `-O2` | 66.77 to 66.92 M | 169.35 M | 784 to 785 K |
| `-Os` | 68.86 to 68.88 M | 175.55 M | 786 to 788 K |
| inline threshold 100 | 66.40 to 66.43 M | 168.69 M | 780 to 782 K |
| inline threshold 50 | 67.11 to 67.15 M | 171.36 M | 779 K |
| inline threshold 500 | 66.38 to 66.42 M | 165.63 M | 787 to 788 K |
| `-fno-inline-functions` | 78.73 to 79.26 M | 209.41 M | 763 K |

- **A profile-guided build** of n5 (`scripts/pgo.sh`, `results/pgo-n5.log`, `results/stat-n5-pgo.log`,
  `results/fe-n5-pgo.log`): 151.58 M instructions for 166.38 M, and 66.13 to 66.20 M user cycles for 65.56 to
  65.68 M, with 841 to 842 K mispredicted branches for 787 K. Its front end is worse off, not better: 2.55 M
  instruction-cache fills from the second-level cache for n3's 1.60 M, 9.96 M op-cache misses for 7.47 M, 35.5 M
  ops from the decoder for 21.9 M, 105 K first-level instruction-TLB misses for 8.6 K, the op queue empty in
  20.4 M cycles for 18.7 M. Split by the same profile (`-fsplit-machine-functions -ffunction-sections`, and that with
  functions aligned to 64 bytes: `scripts/pgosplit.sh`, `results/pgosplit-n5.log`, `results/stat-n5-split.log`,
  `results/fe-n5-split.log`) it reads the same: 65.79 to 65.96 M user cycles in a turn where n5 read 65.68 to
  65.77 M and the unsplit profile-guided build 65.83 to 65.91 M, with 2.62 M instruction-cache fills.
- **The emitters out of line** (`results/emitv-n4.log`, `results/stat-n4.log`), for n4's 66.13 to 66.19 M:
  `tape_x_rr` 67.27 to 67.32 M, `tape_x_rb` 66.44 M, `tape_x_rm` 66.09 to 66.10 M, all three 66.22 to 66.28 M.

## The front's counts and its tests

- `results/census-c8538956d.log`: the front's counters at the head (`front/front_main.c` built with
  `-DBUSTER_FRONT_CENSUS`; counts, from a machine that is not the 9700X): 313 plans made and 19 refused, 3,783 uses
  and 108 refused, 5,315 names met by the engine (18,780 at main), 4,382 calls of the line lexer (7,666 at n3, 3,337
  of them pastes).
- `results/skipmix-c8538956d.log`: the 24,183 skipped blocks that take every mask, by what they hold (a throwaway
  tally, the same machine): 6,908 carry a comment's state in, 6,779 hold only a comment's edge, 3,898 only a `#`,
  2,121 only quotes and 656 quotes and a `%`.
- `front/fgates.sh` is every gate a change of the front was held to: the same tokens as clang on `sqlite3.c`,
  `shell.c`, c-testsuite's 220 units and `tests/preprocessor/cases`; the first record's fuzzers; `front/plans/*.c`,
  eleven units of macros that invoke macros and paste, each written against one check of a plan's use; the plans'
  fuzzer `front/planfuzz.py`; `test-tape` built for CI's `vector` target; the static analyzer.
- `front/mutants.py` puts a fault into each of those checks in turn and runs the fuzzer; `front/ttmutants.py` runs
  `test-tape` (`scripts/tt_main.c`, the cases of `scripts/cases.py`) with each. The first fuzzer found 5 of 13; with
  names a paste can make defined as macros, variadic macros and a function-like macro's name before a parameter it
  found 7, and the units of `front/plans` 5 more. The thirteenth was in a check that could not fail, which went.
  `test-tape`'s program "plans for nested macros" fails with each of the twelve.
- `front/t/stale1.c` and `front/t/stale2.c` are the two units that gave other tokens than clang's at main
  (`dbb217d5a` corrects them); `front/lines.py` runs the oracle on each use line of a file apart.
- `scripts/skipcount.patch` and `scripts/engticks.patch` are throwaway patches to `c_tape_front.c` (the skipped
  blocks by what they hold; the engine's ticks by the macro at the top of each expansion). Their readings were taken
  on a machine that is not the 9700X and are counts and shares only: of the engine's time at main, 26% under
  `__MATHCALL_VEC`, 25% under `__MATHCALL`, 7% under `__MATHCALLX`: two thirds under `<math.h>`'s macros.
- `../generator/c_tape_scalar_front.c` is the generator's own test front, which left buster's tree with
  `0ea553b53`; `../generator/gen_main.c` includes it from beside itself.
