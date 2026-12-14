# The lazy archive reader: one reader for indexes in and out of archive order (buster#3453)

`import_archive_lazy` (`import.c`) reads an archive's symbol index alone, which is what a link reads of an archive it
does not take whole. On main it had a vector path (`import_archive_lazy_vector`) and an exact one
(`import_archive_lazy_scalar`), which took what the vector path gave up on: an index out of archive order, an archive
without an index or with an empty one, and damaged ones. The
[census](../linker-inputs-census-3453-2026-12-06/) counted the exact path's reach in real links: glibc 2.39's
`libdl.a`, `libpthread.a`, `librt.a` and `libutil.a`, each an archive's magic and nothing else.

This record has the measurements behind the reader that replaces both (`final.patch`,
[buster#3453](https://github.com/buster14a/buster/issues/3453)'s `import_archive_lazy_scalar` item):

- `import_archive_specials` parses the magic and the special members once, with the error and offset the exact path
  reported.
- `import_archive_index_ordered` is the vector path's ranking, unchanged: the offsets byte-swapped eight at a time,
  checked in order and ranked by an expand of their changes and a prefix maximum.
- `import_archive_index_sorted` takes every other archive. It sorts the offsets with their places eight at a time by a
  sorting network, merges the sorted blocks bottom-up two blocks a step by a bitonic merge, and ranks by a prefix count
  of the lanes where the sorted offset changes. The exact path sorted one offset at a time.

## The gate

`gate.patch` adds `import_index_gate` to `test-import` (`BUSTER_INDEX_GATE=1`): `import_archive_lazy`'s ticks a call
(the least of 15 runs, `rdtsc`, 3.8 GHz) on archives that are an index of 1 to 17, 24, 31, 32, 33, 64, 128, 256, 1,024
and 4,096 symbols and a member's header, in seven patterns (each symbol in its own member in archive order; three
symbols a member in order; descending; in order but for the last two; in order but for the first two; at random from
few members; at random from many), and on three archives of no symbols (the magic alone, as glibc's `libdl.a` is; an
index of no symbols; a member and no index). It prints each read's error, counts and a checksum of the ranks, and
`table.py` marks a cell `DIFFERENT` where two compilers disagree; none does.

Each variant is a Release build of base `9908caf58` (`base.commit`) with its patches and the gate (`mk.sh`), run on CPU
2 of the Ryzen 7 9700X under the host's lock, 7 rounds with the variants' order turning (`gate.sh`). `table.py` prints
each cell as the median over the rounds, base → variant (ratio). `compilers.sha256` has the compilers' hashes.

| Variant | Patches |
| --- | --- |
| main | `gate.patch` |
| control | `control.patch`, `gate.patch`: main's readers behind code of no effect, which moves them |
| head | `head.patch`, `gate.patch`: the first form, the sort's keys compared with their places as a tie-break, the special members parsed again by the sort |
| head2 | `head2.patch`, `gate.patch`: the special members parsed once, keys by minimum and maximum, one scratch allocation, ranks by a prefix count |
| head3 | head2 and `noinline.patch`: `import_archive_specials` and `import_archive_index_ordered` never inlined. **The merged form** (`final.patch` is it with its documentation) |
| head4 | head2 and `noinline-ordered.patch`: the ranking alone never inlined |
| head5 | head2 and `noinline-specials.patch`: the special members' parse alone never inlined |

### The merged form against main (g6, `g6-main-head3.md`)

| Symbols | In archive order | Descending | Last two swapped | At random, many members |
| ---: | ---: | ---: | ---: | ---: |
| 1 | 102 → 79 (0.776) | 102 → 79 (0.775) | 102 → 79 (0.776) | 102 → 79 (0.776) |
| 2 | 106 → 84 (0.791) | 223 → 153 (0.689) | 223 → 153 (0.685) | 223 → 152 (0.684) |
| 8 | 129 → 106 (0.820) | 467 → 176 (0.378) | 460 → 176 (0.383) | 473 → 177 (0.375) |
| 16 | 161 → 133 (0.826) | 788 → 264 (0.335) | 771 → 272 (0.353) | 821 → 264 (0.322) |
| 64 | 366 → 339 (0.926) | 3,315 → 987 (0.298) | 3,162 → 1,057 (0.334) | 3,594 → 986 (0.274) |
| 256 | 1,250 → 1,216 (0.973) | 15,923 → 5,325 (0.334) | 14,993 → 5,661 (0.378) | 18,468 → 5,335 (0.289) |
| 4,096 | 21,531 → 20,919 (0.972) | 436,973 → 142,245 (0.326) | 440,029 → 155,808 (0.354) | 987,715 → 141,546 (0.143) |

The magic alone 53.7 → 20.0 (0.373); an index of no symbols 136.7 → 46.9 (0.343); a member and no index 63.5 → 24.0
(0.379). Over all 26 sizes: in archive order 0.776 to 0.991, three symbols a member 0.776 to 0.987, descending 0.292 to
0.775, the last two swapped 0.308 to 0.776, the first two swapped 0.297 to 0.775, at random from few members 0.178 to
0.818 and from many 0.143 to 0.819. No cell is above 1, in g4 and g5 either.

The reader in archive order shares its ranking with main. Its cells are 23 ticks lower at one symbol, where the
special members' parse is most of the call, and 3% lower at 4,096, which is within what the variants' inlining moves
(head2 0.947, head5 0.960).

### The variants

| Run | Variant | In archive order | Out of order (five patterns) | The three archives of no symbols |
| --- | --- | ---: | ---: | ---: |
| g1 | head | 0.953 to 1.001, 1 of 52 above 1 | 0.276 to 1.252: 1.25 at 2 symbols, 1.07 at 3 | 0.328 to 0.660 |
| g2 | head2 | 0.749 to 0.947 | 0.146 to 0.792 | 0.241 to 0.302 |
| g3 | control | 0.994 to 1.013, 25 of 52 above 1 | 0.989 to 1.377 | 1.005 to 1.012 |
| g5 | head4 | 0.779 to 0.988 | 0.143 to 0.797 | 0.313 to 0.357 |
| g6 | head2 | 0.749 to 0.948 | 0.143 to 0.787 | 0.238 to 0.299 |
| g6 | head3 (merged) | 0.776 to 0.991 | 0.143 to 0.819 | 0.343 to 0.379 |
| g6 | head5 | 0.740 to 0.960 | 0.143 to 0.780 | 0.311 to 0.355 |

What the first form lost at 2 and 3 symbols out of order (g1): it parsed the special members a second time for the
sort, made several scratch allocations, and compared keys with their places as a tie-break. head2 parses them once, pads a
block with its first offset so that the keys need no tie-break and go by `vpminuq` and `vpmaxuq`, and takes one
allocation. The merge is bound by the chain through the block it carries, about 5 cycles an element a pass: the keys'
minimum and maximum are that chain, and the places follow the comparison off it.

The control shows what moving main's code does to main's own numbers: up to 1.377 on main's one-at-a-time sort, and
0.994 to 1.013 in archive order.

## Whole archives (`benchmark-import`)

`import_archive_vector`, which reads an archive whole, shares the special members' parse and the ranking, so the change
moves it too. `bench.sh` runs `benchmark-import` by each compiler on CPU 2 under the lock, 7 rounds; `bench.py` prints
the archive rows, cycles an index entry as the median (and range) and instructions an entry. `b1.md` to `b5.md` have
every row; the exact rows are `import_archive_scalar`, which no variant changes, and they move by 0.986 to 1.097.

The vector rows, ratio to main in each run:

| Archive (index entries) | control (b2 to b5) | head2 (b1 to b5) | head3, merged (b3 to b5) | head4 (b4) | head5 (b5) |
| --- | ---: | ---: | ---: | ---: | ---: |
| `libc_nonshared.a` (5) | 0.997 to 0.999 | 0.938 to 0.942 | 0.986 to 0.999 | 0.992 | 0.989 |
| `libgcc.a` (699) | 0.999 to 1.003 | 1.005 to 1.011 | 1.001 to 1.003 | 1.018 | 1.002 |
| `libgcc_eh.a` (37) | 0.994 to 1.001 | 0.960 to 0.966 | 0.989 to 1.005 | 0.988 | 0.977 |
| `libatomic_asneeded.a` (227) | 0.997 to 1.002 | 0.996 to 0.999 | 1.009 to 1.011 | 1.025 | 1.003 |
| `libc.a` (4,880) | 1.001 to 1.009 | 1.007 to 1.013 | 0.997 to 1.005 | 1.013 | 1.016 |

Instructions an entry, which do not vary between rounds:

| Archive | main and control | head2 | head3 (merged) | head4 | head5 |
| --- | ---: | ---: | ---: | ---: | ---: |
| `libgcc.a` | 119.79 | 122.90 | 120.30 | 122.89 | 121.11 |
| `libatomic_asneeded.a` | 111.30 | 114.31 | 111.98 | 114.33 | 112.61 |
| `libc.a` | 134.96 | 138.10 | 135.45 | 138.12 | 136.20 |

head2 read `libgcc.a` and `libc.a` 0.5 to 1.3% slower than main, a little outside the control's 0.999 to 1.009, with 3
instructions an entry more. They are not in the ranking: the unit `benchmark-import` reads archives in (the runtime's
direct links, which the test and benchmark commands use) has one caller of each function, so the compiler inlined both
into `import_archive_vector`, and one read of
`libatomic_asneeded.a` single-stepped under gdb (`count.py`, `count2.sh`, `c1/`) spends its 682 more instructions in
that function's own range (20,110 → 20,792), 7 to 8 a member, with every callee's count unchanged. Keeping the ranking
out of line (head4) leaves them there and keeping the parse out of line (head5) removes more than half, so most of them
are what the inlined parse costs the walk of the members after it. With both out of line (head3) every unit's
whole-archive reader is the code of `asm/asm-import_archive_vector-head2.txt`, the build of a unit where the compiler
inlined neither: main's instructions in the same order after the two calls. Its rows are within the control's range
but `libatomic_asneeded.a`'s (1.009 to 1.011: 0.2 cycle of 23.5 an entry, 50 cycles a read), and every unit's readers
run the code the gate measured. That form is the merged one.

A `perf record` of instructions by symbol (`perf1.sh`) could not tell the units' copies of a function apart; the
single-stepped count did.

## Reproducing

```sh
./mk.sh main gate.patch
./mk.sh head3 head2.patch gate.patch noinline.patch
./gate.sh g 7 main head3
python3 table.py g main head3
./bench.sh b 7 main head3
python3 bench.py b main head3
```

`chain1.sh` to `chain6.sh` are the runs as they were made; `mk.sh` expects a clone of the repository at
`../3449-claude-fable/base`. `asm/` has the readers' code by variant.
