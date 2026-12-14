# A shared library's stubs after the blocks, and the blocks' slots from their vectors (#4480)

2026-12-13. [buster14a/buster#4480](https://github.com/buster14a/buster/issues/4480): `executable_resolve_plain`
(`executable_impl.c`) wrote a block's 16 references with one masked 64-byte store, then wrote each stub of a shared
library's preemptible definitions from `reference_of[symbol]`, a 4-byte load from the bytes that store had just written
(with those lanes masked off), and the load waited for the store. The
[#3454 record](../executable-references-3454-2026-12-08) ("The stubs before the store") had a form (`rh15`) that took
the library's symbols' phase to 0.90, but the links without stubs read 1.02 to 1.04, so it was left out.

The PR (`patches/pr.patch`, against main `1ef26815`; `patches/v10.patch` is the same code but for one comment):

- `executable_write_dynamic_stubs`: every dynamic symbol's stub (an import's, and a shared library's preemptible
  definition's) in a pass of its own, by the bitsets' words, after the blocks: 16 symbols at a time, the stubs'
  references and GOT slots compressed into the low lanes, each stub's 8 bytes made in a 64-bit lane, stored one after
  another (`executable_place` numbers these stubs after the IFUNCs' in the symbols' order, so a word's are
  consecutive). The plain block no longer writes stubs; a mixed block writes only the IFUNCs', and its store leaves a
  stubbed lane's reference as it is (the pass may read it in another lane).
- A block's GOT slots take their references from the block's vector, compressed in the slots' order and rotated a lane
  a slot, rather than from the column the block's store has just written. A mixed block loads its stubbed lanes' stub
  references into the vector before the store, for their slots' values.
- A word's undefined dynamic symbols by masks of its atoms (four loads) and sources (one), not by testing each dynamic
  symbol one at a time (`executable_is_defined`): a shared library's every export went through that loop.

## Method

As the #3454 record's, with its scripts adapted to `~/buster-fast-bench/4480-claude` (`scripts/`): `mkr.sh` builds a
variant (Release, the 9700X job's clang 23.1.4) and four placements of its unit (64, 448, 1,024 and 2,560 bytes of
padding); `linkr.sh OUT ROUNDS VARIANT...` runs `benchmark-executable --only dynamic|static|static-pie|shared` (32 links
of 1, 64, 2,000 and 180,000 workers, one lane), the variants' order turning, a hold of `exclusive.sh` a run, pinned to
CPU 2; `table.py` prints the symbols' phase and the whole write; `gater.sh GATE ROUNDS NAME...` runs
`benchmark-executable --only references` (73 rows) by each build at each placement; `rsum.py` summarizes. Added:
`qcmp.sh` (one mode, as-built compilers), `qref.sh` (the rows, as-built compilers only), `sub.sh` (a variant's tree
built again and linked at given shifts, e.g. 16 and 32 bytes), `zobj.sh` (the unit compiled locally as Release does,
for `-march=znver5`, and `executable_resolve_symbols` disassembled: it gives the 9700X binary's instructions one for
one).

The base is main, `m0` (`1ef26815`, no patch).

## The result: v10, the PR's code

The links, five rounds (`links/l2-m0-v10.table.txt`; runs in `links/raw.tar.xz`, `l2/`), symbols' phase in us:

| Link | 1 / 64 / 2,000 / 180,000 workers, main | v10 | Ratio |
| --- | ---: | ---: | ---: |
| Shared library | 0.5 / 0.6 / 5.2 / 610.3 | 0.4 / 0.6 / 3.6 / 431.8 | 0.800 / 1.000 / 0.692 / 0.708 |
| Dynamic PIE | 0.4 / 0.5 / 1.9 / 192.9 | 0.4 / 0.5 / 2.0 / 185.1 | 1.000 / 1.000 / 1.053 / 0.960 |
| with a control probe each | 0.5 / 0.6 / 4.5 / 514.1 | 0.4 / 0.6 / 4.9 / 515.5 | 0.800 / 1.000 / 1.089 / 1.003 |
| with a general-dynamic TLS probe each | 0.5 / 0.6 / 5.3 / 572.9 | 0.4 / 0.7 / 5.5 / 579.4 | 0.800 / 1.167 / 1.038 / 1.011 |
| with a local-dynamic TLS probe each | 0.5 / 0.6 / 5.3 / 579.0 | 0.4 / 0.7 / 5.6 / 587.7 | 0.800 / 1.167 / 1.057 / 1.015 |
| with an imported general-dynamic TLS probe each | 0.5 / 0.6 / 5.3 / 566.3 | 0.5 / 0.7 / 5.6 / 584.3 | 1.000 / 1.167 / 1.057 / 1.032 |
| Static executable | 3.0 / 3.1 / 4.4 / 191.5 | 3.2 / 3.2 / 4.5 / 193.8 | 1.067 / 1.032 / 1.023 / 1.012 |
| Static PIE | 3.2 / 3.2 / 4.5 / 199.2 | 3.2 / 3.3 / 4.7 / 197.8 | 1.000 / 1.031 / 1.044 / 0.993 |

The whole writes read 0.964 to 1.018 of main's. The shared library of 180,000 workers has 113,884 stubs (1,273 at
2,000); its whole write is 21,156.6 to 20,942.3 us (0.990).

The references' rows, five placements, three rounds, 15 pairs a row (`gates/g10-m0-v10.txt`): 0.954 to 1.042. Plain
blocks alone 11.286 to 11.352 ns (1.006, placements 0.999 to 1.010). Above 1.01: one thread-local symbol in every block
(1.042), the thread-local rows of one block in four (1.010 to 1.019), absolute 16 a block (1.011 to 1.013), the IFUNC
rows (1.015 to 1.028) and two of the names' (1.016). Below: a static runtime's mix of 16 (0.954), the names' row of one
a block (0.973), thread-local 8 and 16 a block (0.989 to 0.992).

Main and v10 write the same bytes for `hello`, the `sqlite3` shell (3.50.4) and Lua 5.4.8 as dynamic PIEs, static
executables and static PIEs, and for `sqlite3.c` and Lua's library units as shared libraries: 11 files
(`links-bytes/`: `cmp.sh`, `main.sha256`, `head.sha256`, the sources' `sources.sha256`; Develop builds in the session's
container; the programs run). `libsqlite3.so` has 169 stubs. `test-executable`, `test-dynamic --cross-check`,
`test-static --cross-check` and `test-link` pass (each form's below as well, where noted).

## The forms

| Form | What it is | Shared library, 2,000 / 180,000 | Other links' phase, 180,000 | Rows: plain blocks; others (gate) |
| --- | --- | --- | --- | --- |
| `v1` | the stubs' pass after the blocks | 0.788 / 0.753 | 0.998 to 1.039 | |
| `v2` | v1, and the undefined dynamic symbols by masks | 0.712 / 0.719 | 1.005 to 1.031 | 1.031; 0.957 to 1.061 (`g1`, five placements) |
| `v4` | v2, the plain block's addresses by one 32-bit gather (their low halves, scale 8) and the values' low halves by a `vpermt2d` | | | 1.023 to 1.034; 0.961 to 1.063 (`g4`, `g5`) |
| `v5` | v4, and the mixed block's so | | | 1.064; 0.983 to 1.055 (`g5`) |
| `v6` | v4, the plain block's slots by a masked scatter from the vector | | | 1.175; 0.887 to 1.119 (`g6`) |
| `v7` | v5 and v6's plain block | | | 1.180; 0.905 to 1.117 (`g7`) |
| `v8` | v7, and the mixed block's slots scattered | | | 1.179; 0.914 to 1.162 (`g7`) |
| `v9` | v5, both blocks' slots' references compressed from the vector | | | 1.041; 0.956 to 1.029 (`g8`) |
| `v10` | v2, both blocks' slots' references compressed from the vector: the PR | 0.692 / 0.708 | 0.960 to 1.032 | 1.006; 0.954 to 1.042 (`g9`, and `g10` at five placements) |

`v1` and `v2` are `links/l1-*.table.txt` (five rounds); `v1` to `v2` alone: 0.800 to 1.032, 3 of 32 above 1. `q1` and
`q2` (`links/q1-q2-shared-symbols.txt`) were the first look: the shared library's phase at 180,000 by main 606.6 to
676.2 us, `v1` 457.3 to 462.9, `v2` 430.9 to 436.2. The rows' gates without placements ran each build as built, five
rounds. `v2`, `v4`, `v8` and `v10` passed the four suites in the session's container.

What the forms say:

- **Where the time of a library's stubs went.** In main's profile of `--only shared` (`profiles/m0-shared.report`,
  `m0-shared-rs.annotate.xz`) `executable_resolve_symbols` has 2.83% of the samples and `executable_resolve` 0.53%; by
  `v2`, 2.02% and 0.40%. The library's phase dropped by 178 us, three times `rh15`'s 52, with no stub written in a
  block at all.
- **Not the loop's placement.** `v2`'s plain and mixed rows read 1.02 to 1.06 at every placement (the names'
  about 1.00). The placements move code by whole
  lines, so `asm/loop-heads.txt` checks the line offset: main's loop head is at offset 0 of its 64-byte line, `v2`'s at
  48. Main linked 16 and 32 bytes later (heads at 16 and 32) and main with the function `aligned(64)` read as main
  (0.999 to 1.002 on the plain row); `v2` with its head at 0 and 16 read as `v2` (1.028 to 1.036; `gates/g2-*`,
  `gates/g3-*`).
- **Not the instructions.** `v2` retires 2.6% fewer instructions over the rows than main and 4% fewer taken branches,
  in 2% more cycles (`counters/README.txt`); its plain block's instructions are main's but for the stubs' test and the
  registers (`asm/m0-plain.s`, `asm/v2-plain.s`). The one-gather plain block (`v4`) retires 11.6% fewer instructions on
  the plain row, halves the store-to-load interlocks (15.7 to 7.1 M), and takes 3% more cycles: the cycles with the
  load queue full rose from 234 M to 313 M. A gather's elements are loads, 32 a block with the class gather, and they
  leave the queue in order.
- **The slots' reload.** On the plain row, 57% of main's samples and 38% of `v4`'s are at the instruction after the
  slots' loop's reload of `reference_of[symbol]` (`profiles/pm0-row0.ann.xz`, `pv4-row0.ann.xz`), the same wait as the
  stubs'. Taking the slots' values from the vector removed it: by a scatter (`v6` to `v8`) the plain row read 1.18,
  since a `vpscatterdq` costs more than the wait on the 9700X even with one or two lanes set; compressed and rotated
  (`v9`, `v10`), the plain row read 1.041 with the one-gather block and 1.006 with main's two gathers. As the #3454
  record found, the samples mark where the pipeline waits rather than what makes it wait.
- **The mixed blocks move with the plain block.** `v6` changed only the plain block and its mixed rows of a symbol in
  every block read 0.887 to 0.992 (`v4`'s 1.010 to 1.056); `v5` and `v7` have the same mixed block and read 0.983 to 1.019
  and 0.905 to 0.937 on those rows. Ten forms of this loop read within about 3% of main's either way on most rows;
  main's own form was chosen in #3454 from 17 for reading best on them.

## What else ran on the host

`exclusive.sh` listed other processes busy as some runs took the lock (in the runs' logs): short-lived ones of 0
seconds each, `objdump`, `perf`, `addr2line`, `sha256sum`, `git`, `rm` (one of `linkr.sh`'s cleanups), `python3` and
`clang-23`. The `objdump`, `perf report`/`perf annotate` (`addr2line`) and `sha256sum` processes were this session's
analyses, started outside the lock; each overlapped at most the start of a run.

## Files

- `patches/`: `v1` to `v10` (each against main `1ef26815`), `m1` and `v3` (main and `v2` with
  `executable_resolve_symbols` aligned to 64), `prof.patch` (#3454's, one row a run), `pr.patch` (the PR's commit).
- `scripts/`: as above.
- `links/`: the links' tables (`l1-m0-v1`, `l1-m0-v2`, `l1-v1-v2`, `l2-m0-v10`), the first look's shared phases, and
  every run's output in `raw.tar.xz`.
- `gates/`: the rows' summaries by `rsum.py` (`gN-BASE-HEAD.txt`) and every run's output in `raw.tar.xz`.
- `counters/`: `perf stat` of the rows and of the plain row.
- `profiles/`: `perf report` of `--only shared` by main and `v2`, and annotations of `executable_resolve_symbols` and
  `executable_resolve` (xz).
- `asm/`: the loop heads' offsets, the plain block's instructions by main and `v2`, and `executable_resolve_symbols`
  by main and `v10` (`zobj.sh`).
- `links-bytes/`: the real links' script and hashes.
