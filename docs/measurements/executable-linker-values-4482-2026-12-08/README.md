# The linker's names' values once a link (#4482)

2026-12-08. [buster14a/buster#4482](https://github.com/buster14a/buster/issues/4482): `executable_linker_value`
(`executable_impl.c`) gives one of the linker's 20 names (`_GLOBAL_OFFSET_TABLE_`, `__init_array_start`, `_end`, ...)
its value. Since [#3454](https://github.com/buster14a/buster/issues/3454) the name is found by ten 512-bit compares
(`executable_linker_index`), but each call then computed all 20 values (`executable_linker_values`, `_edata`'s by a pass
over every one of the 57 sections) to take one. This record gates on the 9700X the values computed once a link, after
the layout, in `ExecutableLayout.linker_values`, each lookup taking its own by the name's index; and, as the issue
suggested, a form that takes a block's names' values by one gather on their indices, which the PR doesn't take.

## The change

`patches/h.patch` (against main `14a44cc8`), the PR's code; `patches/gated-to-pr.diff` is how the PR's commit differs
from it: comments only.

- `ExecutableLayout.linker_values[20]` (`BUSTER_EXECUTABLE_LINKER_NAMES`), filled by `executable_linker_values(layout)`
  once the layout succeeds, beside `bound_sections`; every lane has its layout and fills its own.
- `executable_linker_value`: a name's value is `layout->linker_values[index]`. Its callers are unchanged: the symbols'
  phase (`executable_resolve_rare`), the far-address check, the symbol table, the dynamic table's bound symbols and the
  debug addresses.
- `benchmark-executable --only references` builds its layout by hand and fills the values after it.

`patches/g.patch`, not in the PR: `h` with `executable_resolve_rare` taking the block's names' indices into a vector
during the lookups and their values by one `vpgatherdd` (scale 8, the low half of each value: a reference is 32 bits)
after them; the bound names (`__start_`/`__stop_`) one at a time as before; the GOT slots after the store.

## Method

As the [#3454 record](../executable-references-3454-2026-12-08)'s: `scripts/mkr.sh NAME COMMIT PATCH` builds a variant
on the 9700X (Release, the PR's toolchain) and links it again with 64, 448, 1,024 and 2,560 bytes of padding before
`executable_benchmark.c`'s code (`./build.sh shifts`): `b` (main), `h` and `g`. `scripts/gater.sh g1 3 b h g` runs
`benchmark-executable --only references` by each build at each placement, three rounds, the order turning, pinned to
CPU 2, a hold of `exclusive.sh` a run: 15 pairs a row. `scripts/rsum.py` prints each row's medians, their ratio, the
range of the pairs' ratios and of the placements' medians', and checks that every run printed the same sums (all 73
rows, all runs: they do). `scripts/linkr.sh l1 5 b h g` runs `benchmark-executable --only
dynamic|static|static-pie|shared` (32 links of 1, 64, 2,000 and 180,000 workers, one lane), five rounds;
`scripts/table.py` prints each link's symbols' phase and whole write.

The 64-byte multiples move code between lines and pages but not within its 64-byte lines. `scripts/shifts2.sh` links
`b` and `h` again with 16, 32 and 48 bytes (`compiler-bs16` ...), and `g2` (`scripts/gater2.sh`, three rounds: 9 pairs
a row) and `l2` (`linkr.sh` over the six, three rounds) run them.

Four of the 105 runs of `g1` and `l1` had another user's `sha256sum` busy on CPU 0 or 8 as the lock was taken
(`exclusive.sh`'s report, in the runs' files: `g1/gs64-2`, `g1/hs448-2`, `g1/hs64-1`, `l1/static-pie-g-4`).

## The result

### The linker's names' rows

`gates/g1-b-h-summary.txt`, ns a block, main then the head:

| Names in the block | 1 | 2 | 3 | 4 | 8 | 16 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Every block | 38.5 to 30.7 (0.798) | 59.0 to 40.2 (0.682) | 78.9 to 50.1 (0.636) | 99.2 to 56.9 (0.573) | 170.6 to 90.6 (0.531) | 309.0 to 158.6 (0.513) |
| One block in four | 18.5 to 17.4 (0.938) | 23.4 to 19.2 (0.822) | 28.6 to 21.7 (0.761) | 32.9 to 24.1 (0.733) | 52.2 to 32.8 (0.629) | 85.6 to 49.7 (0.581) |

Every pair of the 12 rows is below 1 (the highest, 0.958, one name in one block of four), and every placement's
median. Each further name in a block costs about 8.5 ns, against 18.0 by main. At the 16-, 32- and 48-byte placements
(`gates/g2-b-h-summary.txt`) the same rows read 0.501 to 0.929.

What a name still costs is its lookup: in `executable_linker_index` clang combines the ten compares' masks through a
chain of `vpinsrb`, and `link_bound_suffix_bytes` is a call (`scripts/zasm.py`'s assembly of `main_unit_dynamic.c`).

### The rows whose code is the same

The head's `executable_resolve_symbols` is main's but for one displacement, 7,392 to 7,552 (`asm/functions.txt`,
`asm/resolve-symbols-b-h.diff`; `executable_resolve`'s three differing instructions are displacements too): the layout
has the 160 bytes of the values before the fields they read. `executable_resolve_rare` is the same instructions, and
`executable_linker_value` 148 lines for 293.

- `g1`: the rows with a static runtime's mix (one name in 16) read 0.828 to 1.003; the thread-local, weak, absolute and
  one-block-in-four IFUNC rows 0.999 to 1.006; the IFUNC rows of every block 1.009 to 1.016, every placement's median
  above 1 with 1 to 8 a block.
- `g2`, the code within its lines: the IFUNC rows of every block read 0.995 to 1.004 (placements 0.986 to 1.005), and
  every other row 1.004 at most, but the row of plain blocks alone.
- The row of plain blocks alone reads about 11.4 or about 16 ns a block from one run to the next by either build
  ([buster#4481](https://github.com/buster14a/buster/issues/4481)); `gates/plain-row-modes.txt` (`scripts/modes.py`):
  within each mode the head reads 0.995 to 1.001 of main in `g1` and `g2` (11.381 and 11.362; 15.710 and 15.317;
  11.369 and 11.308; 16.586 and 16.609). Its medians over all runs, 0.997 (`g1`) and 1.112 (`g2`), follow how many
  runs each build had in the slow mode.

So the IFUNC rows' 1.5% in `g1` is where the unchanged loop sits within its lines: `executable_linker_value`, before it
in the unit, is 145 instructions shorter.

### The links

`links/l1-b-h.table.txt` (five rounds, as built): the symbols' phase of the static executables and static PIEs reads
0.967 to 0.996 of main's (3.0 to 2.9 us at 1 and 64 workers, 4.4 to 4.3 at 2,000; static PIEs 3.2 to 3.1, 4.5 to
4.4); every link's phase 0.800 to 1.019, five above 1: four of 180,000 workers (1.001 to 1.009, the head's medians
inside main's runs' range) and the dynamic PIE of 2,000 with a local-dynamic probe each, 5.3 to 5.4 us at the table's
0.1 us. The whole writes: 0.983 to 1.014.

At the 16-, 32- and 48-byte placements, pooled (`links/l2-pooled.table.txt`, nine runs a side): 0.956 to 1.011, the
static ones 0.956 to 1.001, five above 1 (1.001 to 1.011, all of 180,000 workers with overlapping ranges). Each
placement alone spans 0.935 to 1.053, 0.935 to 1.025 and 0.956 to 1.038 (`links/l2-bsN-hsN.table.txt`): those links'
phase moves with the code's place by more than the change.

The instructions (`links/c1-instructions.txt`, `perf stat` of each mode's whole run, two rounds, each side's within
7 K):

| Mode | main | head | Difference |
| --- | ---: | ---: | ---: |
| Dynamic PIEs | 49,723.37 M | 49,723.40 M | +26 K |
| Static executables | 6,615.93 M | 6,614.72 M | -1.21 M |
| Static PIEs | 6,751.82 M | 6,750.66 M | -1.17 M |
| Shared libraries | 10,110.10 M | 10,110.10 M | +6 K |

The values are computed once a write by each lane, about 300 instructions, also in links that look up few names or
none.

### The gather (`g`)

Against `h` (`gates/g1-h-g-summary.txt`), the names' rows of every block read 1.168, 1.048, 1.014, 1.002, 0.953 and
0.916 with 1, 2, 3, 4, 8 and 16 names a block; of one block in four 1.043, 1.007, 0.995, 0.969, 0.932 and 0.903. The
links: `g` against `h` 0.968 to 1.004 (`links/l1-h-g.table.txt`), as built; against main 0.800 to 1.000.

`names-per-block/counts.txt`: the real static links of `hello` and the `sqlite3` shell have 1 to 4 names in a block
(their dynamic PIEs one, in two blocks), counted by `names-per-block/count.patch` on main. There the gather reads 0.97
to 1.17 of the loads' time, 1.17 with one name in every block, so each name keeps its load.

## Same bytes

`links-bytes/cmp.sh` (Develop builds in the session's container, glibc 2.39): main (`14a44cc8`) and the head write the
same bytes for `hello`, the `sqlite3` shell (3.50.4) and Lua 5.4.8 as dynamic PIEs, static executables and static PIEs,
and for `sqlite3.c` and Lua's library units as shared libraries (`links-bytes/main.sha256`, `head.sha256`); and Lua
with `-g` in all three executable forms (`cmp-g.sh`, `main-g.sha256`, `head-g.sha256`). Every program ran.

## Tests

On the PR's commit, in the session's container: `test-executable`, `test-static --cross-check`, `test-dynamic
--cross-check`, `test-link`, `test-foreign --cross-check` and `test-bind --cross-check` (Develop), the Release build
and `check-call-graph`. `g` passed `test-executable` and `test-static --cross-check`.

## Files

- `patches/`: `h.patch` (the PR's code), `g.patch` (the gather), `gated-to-pr.diff`.
- `scripts/`: `mkr.sh`, `all.sh`, `gater.sh`, `gates.sh`, `linkr.sh`, `shifts2.sh`, `gater2.sh`, `gates2.sh`,
  `gates3.sh`, `countr.sh`, `env.sh`, `rsum.py`, `rsum2.py` (the 16/32/48 placements), `table.py`, `modes.py` (the last
  four the #3454 record's), `zasm.py`.
- `gates/`: the summaries of `g1` (`b`/`h`, `b`/`g`, `h`/`g`) and `g2`, `plain-row-modes.txt`, every run in
  `raw.tar.xz` (`rsum.py g1 b h` where it is unpacked makes a summary again).
- `links/`: the tables of `l1` and `l2`, the instructions (`c1`), every run in `raw.tar.xz`.
- `links-bytes/`, `names-per-block/`, `asm/`; `binaries.sha256`, the 21 compilers measured.
