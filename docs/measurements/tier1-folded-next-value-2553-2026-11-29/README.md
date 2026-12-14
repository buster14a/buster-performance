# Tier 1 selection: a folded read of a loop's value reads its next value (#2553), 2026-11-29

Evidence for [buster#3764](https://github.com/buster14a/buster/pull/3764), part of
[buster#2553](https://github.com/buster14a/buster/issues/2553). The pull request's design is in its body and in
`docs/tier1-allocation.md` ("Folded reads through the next value (#2553)"). **base** is main
`c1a223465bb875073b4eafb843161da37ff5bf36`; **head** is that commit with `scripts/head.patch` (v5, the pull request's
first commit `1cc1f24f`'s source; the commit adds the test and the docs too), and **head2** with
`scripts/9700x/head2.patch`, the pull request's final source: v5 with the rewrite's test out of line, the same
generated code (the 9700X's speedtest1 objects are byte-identical).

The session that made these runs: `session_01TiDLnvY4A1mhL6v9eGcqp1` (Claude Code, Anthropic / claude-opus-5-5).

## 1. Tagged instructions (callgrind)

Counted in a 4-CPU cloud container (Intel Xeon), not on the 9700X; instruction counts are not times.

- **Compilers.** `build.sh` (Develop, CI's LLVM 23.1.4) with `BUSTER_BUILD_DEFINES=-DBUSTER_TIER1_MEASURE_KINDS` on base
  plus `scripts/kinds-main-c1a22346.patch`, and on that plus `head.patch`. The kinds patch is the dispatch-latch
  record's `kinds-main-8e4d3287.patch` (#1189's tags) ported to `c1a22346`: two conflicts in `tier1_emit_cfg.c`'s vector
  moves kept main's `& 31` registers and added the tags; it also prints each dumped function's body index
  (`BUSTER_TIER1_DUMP_BLOCKS`), which the diagnosis used.
- **Programs** (`scripts/measure.sh`): #1217's inputs (SQLite 3.53.2's amalgamation and `speedtest1.c` as one unit,
  Lua 5.4.8 with its five scripts, Lua's string hash seed fixed), `--tier1 -fno-asynchronous-unwind-tables`, each run
  under `valgrind --tool=callgrind --dump-instr=yes`, joined with the tags by #1189's `gap.c`
  ([tier1-gap-1189-2026-11-03](../tier1-gap-1189-2026-11-03/tools/gap.c), `GAP_INSTRUCTIONS=1`). `scripts/fn.py`
  sums the edge tags by function, `scripts/fndiff.py` diffs two runs by function and tag.
- **Checks.** speedtest1's `--verify` hash is `1248168 a7fa3957...` for both, and each Lua script prints clang -O0's
  output for both (`callgrind/*/st.verify`, `*.cmp`). The unmatched counts (4,441 on speedtest1, 1.01 M on
  `strings.lua`) are the same on both sides and as in the current-slots record's runs.

| | base | head | change |
| --- | ---: | ---: | ---: |
| speedtest1 instructions | 2,234,995,842 | 2,230,040,528 | -4,955,314 (-0.22%) |
| speedtest1 tagged edge traffic (e h x T t U u) | 118,349,838 | 113,680,829 | -4,669,009 |
| of it phi moves (e) | 20,044,767 | 15,376,712 | -4,668,055 |
| of it live-in moves (h) | 12,990,968 | 12,990,014 | -954 |
| Lua's five scripts | 4,128.69 M | 4,128.69 M | 0 |

No other tag changes but jumps (`j`, -25,419), frame pushes and pops (`f`, -260,942: `substrFunc` saves one
callee-saved register fewer) and 56 ordinary instructions in `sqlite3GetToken`, whose bytes are the same in both
(that run's data). By function (`callgrind/functions.txt`): `substrFunc` -4,880,487, `walChecksumBytes` -61,810,
`sqlite3_str_vappendf` -10,004, `sqlite3ExprCollSeq` -2,115, `convertToWithoutRowidTable` -954. By the disassembly with
addresses normalized, 18 of speedtest1's 1,420 functions change; Lua's 33 objects are byte-identical, so its runtime
can't change.

### The variants (`callgrind/variants/`)

Each against main `3c81242b` (the session's first base), `vN.patch` its source and `vN-functions.txt` its counts:

- **v1**, every phi's next value, no liveness rule: speedtest1 -3.83 M, but `sqlite3VdbeExec` +1.10 M (phi moves
  -0.51 M, edge stores and reloads +1.38 M): two rewrites in its handlers, where the phi lived on, moved its opcode
  loop's convention.
- **v2**, the phi's uses counted in the next value's block alone: `sqlite3VdbeExec` unchanged, but `substrFunc`
  missed too (its `z` is read in the header and after the loop).
- **v4**, the bounded liveness walk: speedtest1 -4.89 M, `substrFunc` -4.88 M.
- **v5**, v4 that also takes a loop of one block (the pull request's): adds `walChecksumBytes` -61.8 K.
- **v6** (`variants/v6.patch`, against `c1a22346`, `callgrind/head-v6`, `functions-v6.txt`), the test reading `r`'s
  block first, so that a candidate without a folded load of `a` (or of `r`) after `r` skips the walk: speedtest1
  -4.89 M, all v5's but `walChecksumBytes`, whose second word is read through a node of `r`'s own chain; it compiled no
  faster (section 2), so the pull request keeps v5.

## 2. Runtime and compile time on the 9700X

`scripts/9700x/` (#2553's earlier records' method, speedtest1 alone since Lua's objects are the same bytes): `setup.sh`
clones base and head, `compilers.sh` builds each by `build.sh --config Release` with `BUSTER_HOST_ARCH=znver5` (a hold of
the lock each), `objects.sh` compiles speedtest1 as one unit by each (`--tier1 -fno-asynchronous-unwind-tables`), links it
after paddings of 0 to 3,696 bytes in 528-byte steps and checks all 16 executables' `--verify` hash (`checks.txt`),
`time.sh` and `round.sh` time one warm-up and 12 rounds, a hold each, every padding and build in a round, their order
rotated (the two-build Williams design), `perf stat` of task-clock, user cycles and instructions on CPU 2 from a fresh
tmpfs database; `analyze.c` (the earlier records') gives 100 ln(head / base) of each padding's medians, the paddings
as samples. `chain.log` and `revisions.txt` say what ran when; two earlier starts were stopped before their objects,
when the patch and then main changed (`chain.sh`, `chain2.sh`, `compilers-head.sh`).

| speedtest1, 8 paddings, 192 runs | mean (95% t interval) | median | head slower at |
| --- | ---: | ---: | ---: |
| user cycles | +0.20% (-0.28 to +0.67) | +0.17% | 6 of 8 |
| task-clock | +0.19% (-0.25 to +0.63) | +0.28% | 5 of 8 |
| user instructions | -0.21% (-0.21 to -0.21) | -0.21% | 0 of 8 |

Run to run within a cell, cycles vary by 0.28% (median coefficient of variation). `perf.sh`'s `cycles:u` profiles
(period 100,003, three runs each of padding 0, `perf/*.sym`): 728.6, 729.7, 727.9 M cycles on base and 728.5, 727.8,
728.9 M on head; `substrFunc` 7.9, 9.1, 8.9 M and 11.8, 10.0, 9.1 M, inside its run-to-run spread at this rate. The
change takes executed register moves out, which Zen 5 eliminates at rename, and saves no measurable time.

Compile time, `measure-compile` on CPU 2, `--tier1 --lanes 1 -c`, base as the reference (`compile*/`):

| | `sqlite3.c` instructions (21 runs) | cycles | `lvm.c` instructions (41 runs) | cycles |
| --- | ---: | ---: | ---: | ---: |
| base | 6,890.9 M | 3,006.2 to 3,008.6 M | 295.1 M | 108.1 to 110.0 M |
| head (v5, the test inlined into every memory operand's walk) | 6,896.3 M | 3,019.1 M | 295.3 M | 108.6 M |
| head2 (v5, the test out of line; the pull request) | 6,894.7 M | 3,005.0 M | 295.3 M | 108.3 M |
| head3 (v6) | 6,895.1 M | 3,005.8 M | 295.3 M | 109.9 M |

Each row's cycles are against its own run's reference (`compiler:` in each file), which read 3,008.6, 3,006.2 and
3,007.9 M on `sqlite3.c`: none of the heads differs from it beyond the runs' spread. head2's instructions are +3.8 M
(+0.055%) on `sqlite3.c` and +0.2 M (+0.07%) on `lvm.c`.
