# The tape path, built and fused: its readings on the 9700X (buster#3743)

The path of [buster#3745](https://github.com/buster14a/buster/pull/3745) compiling the frozen `sqlite3.c`
(9,507,037 bytes, the 9700X job's options), as [the parent record](../README.md) measured today's direct path.
`docs/tape-path.md` in buster has the design and what these readings mean.

- **Host:** `benchpress`, every run under the lock by itself (`../scripts/lock.sh`), pinned to CPU 2. The lock's
  waiting lines, which name other sessions, are removed from the logs.
- **The harness** (`scripts/tape_main.c`) is the parent record's `direct_main.c` with the entry swapped for
  `c_tape_try_compile`: the same request, the same counters at each stage's mark. The front's work happens inside the
  generator's pulls, so everything is in the `codegen` stage. `scripts/mk.sh NAME` builds it from a copy of the
  path's sources in `src-NAME` with the job's clang 23.1.4, `-O3 -march=znver5 -static`.
- **The product** (`scripts/build-tree.sh`, `scripts/prod.sh`) is `./build.sh --config Release` for `znver5` at a
  revision of the PR's branch, run as `-c` (the direct path) and `-c --tape` from the same binary.
- A build's name is a state of the path's sources:

| build | sources |
| --- | --- |
| a | the first merge: the front's `62d577ad`, the generator's `2ed7dffa` |
| b | the PR's `ee21566b` with the front's `3eede84a`: the identifier table's slots and the code on huge pages |
| c | the PR's `32a59149`: the front's third round, the analyzer's findings |
| d | the PR's `7edca40e`: the generator's second round (the assert's statement, the emitter's one jump) |
| d4, d16 | d with windows of 4,096 and 16,384 tokens for 1,024 |
| s2, s4, s8 | d with the identifier table at 2, 4 and 8 times its slots |
| d16s, f1 | d with 16,384-token windows and twice the slots: the PR's `b1df6991` |
| s4w4 | d with four times the slots and 4,096-token windows |
| f2 | f1 with the generator's member table at half its load |
| c-pgo | c built with a profile of its own compile of this file (`scripts/pgo.sh`) |

## The product, both ways

`results/prod-2.log`, the PR's `b1df6991`; 30 runs each, twice in turn. `results/prod-1.log` is the same at
`b8bd142b`.

| | `-c` | `-c --tape` |
| --- | ---: | ---: |
| elapsed | 16.92 ms (and 18.5 ms +- 8.6% in the first turn) | 14.14 and 14.28 ms |
| user cycles | 84.92 M | 72.77 to 73.00 M |
| kernel cycles | 7.24 M (8.18 M in the first turn) | 4.99 to 5.14 M |
| instructions | 242.24 M | 197.19 M |
| mispredicted branches | 892 K | 797 K |
| page faults | 89 (198 +- 53% in the first turn) | 915 to 917 |
| the object | 2,056,632 bytes | 1,449,648 bytes |

At `b8bd142b` the tape path's row was 15.21 ms, 78.13 M, 4.84 M, 207.43 M and 873 K.

## The harness, build by build

`scripts/prof.sh` (30 whole processes, 31 compiles in a process with counters, a profile by function, the profile's
split by symbol prefix) and `scripts/stat.sh` (the first two for several builds in turn, twice).

| build | whole process | user cycles | instructions | mispredicted | 31 in a process, a compile | its cycles | log |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| a | | | | | 15.44 ms | 80.64 M | `prof-a.log` |
| b | 15.09 ms | 78.19 M | 205.12 M | 869 K | 14.70 ms | 77.26 M | `prof-b2.log` |
| c | 14.85 ms | 77.06 M | 203.78 M | 861 K | 14.60 ms | 76.62 M | `prof-c.log` |
| c-pgo | 14.72 ms | 76.95 M | 182.92 M | 912 K | 14.59 ms | 76.51 M | `prof-c-pgo.log` |
| d | 14.35 to 14.49 ms | 74.40 to 74.67 M | 197.85 M | 831 K | 14.08 ms | 73.92 to 74.20 M | `stat-d.log`, `stat-s.log`, `stat-f.log` |
| d4 | 14.35 to 14.37 ms | 73.93 to 73.97 M | 197.81 M | 830 K | 14.00 to 14.03 ms | 73.40 to 73.42 M | `stat-d.log` |
| d16 | 14.42 ms | 74.05 M | 197.80 M | 827 K | 14.07 ms | 73.75 M | `stat-d.log` |
| s2 | 14.13 to 14.15 ms | 72.68 to 72.79 M | | | | 72.14 to 72.16 M | `stat-s.log` |
| s4 | 14.19 ms | 72.56 to 72.60 M | | | | 71.89 to 71.91 M | `stat-s.log` |
| s8 | 14.31 to 14.32 ms | 72.49 to 72.50 M | | | | 71.34 to 71.49 M | `stat-s.log` |
| s4w4 | 14.06 ms | 71.81 to 71.84 M | | | | 71.16 to 71.24 M | `stat-s.log` |
| d16s, f1 | 13.97 to 14.05 ms | 71.84 to 72.09 M | 197.01 M | 792 K | 13.68 ms | 71.33 to 71.71 M | `stat-d.log`, `stat-f.log`, `prof-f1.log` |
| f2 | 14.02 to 14.03 ms | 72.00 to 72.01 M | | | | 71.22 to 71.64 M | `stat-f.log` |

`prof-a.log`'s and `prof-b.log`'s whole-process lines counted the `run.sh` wrapper (bash, dirname, taskset) with the
harness: 17.35 ms and 9.07 M kernel cycles for a, 17.01 ms and 8.71 M for b. `prof-b2.log` is b counted alone, as
every later log is. The profile's split at f1: the front 51.77%, the generator 45.70%, libc and the harness 2.31%.

## What bounds it

- **A profile-guided build** (c-pgo against c): 10% fewer instructions, the same cycles, 51 K more mispredictions.
- **Mispredictions by function and by line** (`results/misses-c.log`, `scripts/misses.sh`, `branch-misses:u`
  sampled over 300 compiles): the front 42.15%, the generator 56.01%; `tape_cc_expr` 14.80%, `front_lex_text` 14.60%,
  `tape_cc_function` 7.73%; no source line above 2.9% (5.26% have no line).
- **Cycles by instruction** (`results/annotate-b.log`, `scripts/annotate.sh`) for `front_lex_text`, `tape_cc_expr`
  and `tape_cc_function` in build b.
- **A name's lookup alone** (`scripts/lookbench.c`, `scripts/lookbench.sh`, `results/lookbench.log`; the names are
  `scripts/names.py`'s, from the parent record's `dispatch/tokstats.py`): 249,223 names, 11,313 distinct with the
  keywords, 32,768 slots, 12,118 longer than 16 bytes, 8,705 lookups outside their pair of slots.

| | cycles a name | mispredicted |
| --- | ---: | ---: |
| the lookups alone | 11.1 | 3 to 7 |
| with their kind and word stored | 12.2 | 5 to 11 |
| with a 64-byte block of the source read every four names | 13.4 | 12 to 170 |
| with the lexer's branches (a long name, a pair's miss) | 20.5 to 20.6 | 25.9 to 26.5 K |
| those cases to a list, looked up after the loop | 21.9 to 22.0 | 9.5 K |

- **The kernel's share** of a product compile by the tape path (`results/kernel-tape.log`, `scripts/kernel.sh`,
  `cycles:k` over 200 processes; the product of `b8bd142b`): `clear_page_erms` 20.54%, `_raw_spin_lock` 6.13%,
  `next_uptodate_folio` 3.81%, nothing else above 2.4%; 1,002 system calls a compile, 611 of them `openat` and 440
  of those the include search's misses.
- **Pages** (`results/census2.log`; `scripts/census.patch` is the throwaway patch to `c_tape_base.c` that counts
  resident pages a span and reads the arena's mappings from `/proc/self/smaps`; build a's sources): the identifier
  table's slots on 256 base pages and no huge page, the front's heap on three huge pages, the generator's tables and
  the object's parts on 714 base pages; 1,605 minor faults in the compile.

## The two stages' own records

`../front/` and `../generator/` are what the path's two halves were built and tested with before they were fused:
their harnesses (`front_main.c`, `gen_main.c`), their oracles against clang (`oracle.py`, `suite.sh`, `ctest.sh`,
`sqtest.sh`), their fuzzers (`skipfuzz.py`, `deffuzz.py`, `fuzz/`), their own programs (`t*.c`, `tricky/`) and their
9700X logs (`results/`). `../generator/RESUME.md` is the generator's state as it was handed over: its rounds'
readings, the fit `cycles = 0.27 x instructions + 30 x mispredictions` over seven builds, its mispredictions by
line and its next steps by size. Their scripts name the directories they ran in (`/home/user/wt-front`,
`/home/user/wt-gen`, `/home/user/work/...`, `~/buster-fast-bench/3743-claude/...`); those are not kept.
