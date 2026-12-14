# link-foreign's debug relocation check: which batches leave the vector path (buster#3453)

`foreign_debug_check_vector` (`foreign_debug.c`) checks a debug relocation section 8 relocations a batch. A batch that
was not a common one went to `foreign_debug_check`, one relocation at a time. This record has the measurements behind
[buster#3453](https://github.com/buster14a/buster/issues/3453)'s `foreign_debug_relocate` item:

- **Fields out of offset order now stay in the batch** (`final.patch`). They are the only uncommon batches real links
  have: the [census](../linker-inputs-census-3453-2026-12-06/) counted 22 such batches in the driver's `-g -static`
  links of Lua 5.4.8 and the `sqlite3` shell, each one field of our own objects' `.rela.debug_info`
  ([buster#4353](https://github.com/buster14a/buster/issues/4353)), and none in gcc's or clang's objects.
- **A batch with an `R_X86_64_NONE` or a relocation the link refuses stays one at a time.** Its rules as masks over the
  batch's lanes (`rare.patch`) lost where a batch has one or two relocations, and no size may choose a route
  ([buster#2924](https://github.com/buster14a/buster/issues/2924)). No real link reaches it.

## The gate

`gate.patch` adds `foreign_debug_gate` to `test-foreign` (`BUSTER_DEBUG_GATE=1`): the check's ticks a call (the least of
15 runs, `rdtsc`, 3.8 GHz) on sections of 1 to 17, 24, 31, 32, 33, 64, 128, 256, 1,024 and 4,096 relocations made of a
gcc `-g -O2` object's `.rela.debug_info` entries, in nine patterns: as they are; an `R_X86_64_NONE` first; one last; the
last field before the others; an `R_X86_64_NONE` in every batch; a field out of order in every batch; an
`R_X86_64_PC32` (refused) first; one last; the last one's symbol past the table. Each variant is a Release build of
base `e2537dc2b` (`base.commit`; its linker sources are main's) with its patch and the gate (`mk.sh`), run on CPU 2 of
the Ryzen 7 9700X under the host's lock, 7 rounds with the variants' order turning (`gate.sh`). `table.py` prints each
cell as the median over the rounds, main → variant (ratio). `compilers.sha256` has the compilers' hashes; `asm/` the
check's code by variant.

| Run | Variant | Common sections | A field out of order in every batch | An `R_X86_64_NONE` in every batch | A refused relocation first |
| --- | --- | ---: | ---: | ---: | ---: |
| g1 | `rare.patch`: every uncommon batch by masks over its lanes | 0.997 to 1.041, 25 of 26 above 1 | 0.369 to 1.042 | 0.387 to 1.042 | 2.660 to 2.895 |
| g2 | `order.patch`: fields out of order pass the batch | 0.993 to 1.016, 18 above 1 | 0.237 to 1.002 | 0.998 to 1.010 | 0.964 to 1.024 |
| g3 | control: `test.patch` alone (the check's code is main's) | 0.988 to 1.002, 10 above 1 | 0.997 to 1.001 | 0.999 to 1.002 | 0.967 to 1.034 |
| g4 | `order2.patch`: the end in a register, the one-at-a-time call outside the batches' loop | 0.972 to 1.031, 10 above 1 | 0.234 to 1.038 | 1.024 to 1.045 | 1.000 to 1.110 |
| g5 | `order3.patch`: one loop, the end in a register, the first start and last end read from the records | 0.971 to 1.002, 3 above 1 | 0.231 to 0.999 | 0.992 to 1.002 | 0.988 to 1.038 |
| g6 | `order3.patch` again | 0.971 to 1.003, 3 above 1 | 0.232 to 0.999 | 0.991 to 1.001 | 0.980 to 1.040 |
| g6 | `order4.patch`: as order3, each batch also stores the end (merged form) | 0.971 to 1.006, 4 above 1 | 0.231 to 1.007 | 0.992 to 1.002 | 0.971 to 1.039 |

The full tables are `g1-rare.md`, `g2-order.md`, `g3-control.md`, `g3-order.md`, `g4-order2.md`, `g5-order3.md`,
`g6-order3.md` and `g6-order4.md`; the runs' outputs are in `g1` to `g6`.

### What the merged form does (g6, `order4.patch`)

| Relocations | Common, ticks a call | A field out of order in every batch | The last field first |
| ---: | ---: | ---: | ---: |
| 1 | 27 → 27 (0.994) | 27 → 27 | 27 → 27 |
| 8 | 28 → 28 (1.002) | 117 → 28 (0.243) | 118 → 28 (0.242) |
| 16 | 53 → 53 (0.987) | 227 → 52 (0.231) | 146 → 52 (0.360) |
| 64 | 209 → 205 (0.982) | 869 → 205 (0.236) | 304 → 206 (0.677) |
| 256 | 840 → 815 (0.971) | 3,435 → 815 (0.237) | 923 → 815 (0.884) |
| 4,096 | 13,266 → 13,049 (0.984) | 54,883 → 13,057 (0.238) | 13,395 → 13,064 (0.975) |

The common path's four cells above 1 are 2 relocations (1.006) and 6 to 8 (1.002 to 1.004), at most 0.2 tick of 28;
from 9 relocations every cell is 0.971 to 0.992, because the last field's end no longer goes through memory between
batches and no longer needs a reduction over the batch. The cells above 1 in the other columns are on the route the
change does not touch (`foreign_debug_check`, which a batch with an `R_X86_64_NONE` or a refused relocation takes): at
most 0.6 tick of 17 where a refused relocation is first, and 2 ticks of 39 to 135 elsewhere. The control build, whose
check is main's code at other addresses, moves the same column by 0.967 to 1.034.

### Why a rare batch stays one at a time (g1, `rare.patch`)

`rare.patch` checked every uncommon batch by masks over its lanes: each relocation's symbol read by a gather, the
failures' order kept by the lowest failing lane. A batch cost it 40 to 47 ticks whatever it held; one at a time costs
13 ticks a relocation:

| Relocations in the batch | One at a time | By lanes |
| ---: | ---: | ---: |
| 1 | 14 | 40 |
| 2 | 27 | 40 |
| 3 | 40 | 41 |
| 4 | 53 | 41 |
| 8 | 106 | 41 |
| a refused relocation first (any count) | 16 to 17 | 45 to 47 |

It also made the common path slower at 25 of 26 sizes (up to 1.041). The gather of eight symbols and the masks cost more
than one or two symbol reads; a route chosen by the batch's count would be size routing, which buster#2924 rules out.
So `foreign_debug_check` stays as the one implementation of these batches, and no input of the census reaches it.

## Reproducing

```sh
./mk.sh main gate.patch
./mk.sh order4 order4.patch gate.patch
./gate.sh g6 7 main order4
python3 table.py g6 main order4
```

`chain1.sh` to `chain6.sh` are the runs as made (`chain1.sh`'s `head.patch` is `rare.patch`). `final.patch` is the
merged change; it differs from `order4.patch` in comments and the design note only. `test.patch` is its test alone:
`foreign_debug_test_kernels` now also changes a second relocation one or three later (6,693 copies of the fixture's
sections instead of 777).
