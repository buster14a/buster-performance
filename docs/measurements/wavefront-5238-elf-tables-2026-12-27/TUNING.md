# Testing the causes of the ELF_WRITE costs

[Baseline and memory samples](PROFILE.md) on
[44984253b78fc8c52df1d770e010955903999858](https://github.com/buster14a/buster/tree/44984253b78fc8c52df1d770e010955903999858)
preceded these experiments for [#5238](https://github.com/buster14a/buster/issues/5238).

## First comparison

Each row changes one part of the writer. Each unit had a separate exclusive grant on
benchpress (Ryzen 7 9700X), CPU 2. First compile the unit with stock buster-cc. Require every
diagnostic compiler to reproduce that object byte for byte before timing. Then run all 20 builds
40 times each, rotating the first participant every round, in fresh processes writing to the
same tmpfs file. The baseline uses exactly the same probe at phase boundaries as the variants.
The measurements cover user cycles within the phase. The trace driver and the full cold
compile have different costs. See [raddbg](first-raddbg.txt) and [SQLite](first-sqlite3.txt) for every
variant. All columns are medians in thousands. The first five numeric columns count cycles,
the BE columns count stalled backend dispatch slots, and insns counts retired instructions for
the whole writer. The two Rela columns are text and data. [Raw repetitions](first/) accompany the two summary tables.

| Change | raddbg kcycles | SQLite kcycles | raddbg BE_STAL (k) | SQLite BE_STAL (k) |
|---|---:|---:|---:|---:|
| Original fold | 516.0 | 132.7 | 2098.8 | 522.5 |
| Drain after 64 patches (`f64`) | 484.9 | 121.7 | 2036.6 | 471.0 |
| Drain after 128 with compiler scatter (`f128v`) | 525.3 | 128.9 | 2553.8 | 576.5 |
| Original symbols + names | 470.0 | 88.2 | 3253.0 | 339.6 |
| Look ahead 24 only (`n24`) | 468.0 | 84.5 | 3241.6 | 310.6 |
| Prefetch name and length, masked copy (`n24ml`) | 416.6 | 80.4 | 2869.6 | 303.7 |
| Same prefetch, fixed-width copies at both ends (`n24g`) | 326.0 | 95.0 | 1743.3 | 154.5 |
| Original Rela, text + data | 262.9 | 53.7 | 528.9 | 51.4 |
| 16-wide masked gather (`rgather`) | 168.4 | 13.5 | 1002.0 | 63.2 |
| 16 indexed loads (`rscalar`) | 168.6 | 14.6 | 935.6 | 86.9 |

The Rela rows add the two column medians. A faster loop can record **more** backend stalls.
In the gather experiment the writer retired 2.016M instructions on raddbg, down from 2.639M,
but packing alone gained 473k stalled slots. On SQLite the copy change that gave the lowest
stall count cost an extra 6.8k cycles. Prefetching 24 names ahead alone accounted for little
of the raddbg win. Keep those tradeoffs in view when measuring the complete writer.
Adding gains from isolated builds cannot establish the effect of combining them.

## Second comparison

Same procedure, 34 builds rotated twice on each unit. See [raddbg](second-raddbg.txt),
[SQLite](second-sqlite3.txt), and [raw repetitions](second/). Each family again changes
one part. The first and last bytes of a nonempty name can sit on different cache lines.
The `g24t` experiment requests both 24 symbols ahead. This also brings the length into
use early. For an empty name it requests the starting address twice.

| Change | raddbg kcycles | SQLite kcycles | raddbg BE_STAL (k) | SQLite BE_STAL (k) |
|---|---:|---:|---:|---:|
| Original fold | 526.2 | 133.2 | 2172.6 | 519.7 |
| Drain after 64 patches | 492.7 | 122.1 | 2100.5 | 470.4 |
| Drain every 128 **input** records (`fi128`) | 489.8 | 117.3 | 2049.0 | 466.2 |
| Direct masked scatter of 32-bit offsets (`fscatter`) | 476.6 | 103.2 | 2377.9 | 459.3 |
| Original symbols + names | 471.9 | 91.8 | 3263.3 | 372.3 |
| Fixed-width copies alone (`g8`) | 364.7 | 98.7 | 2020.7 | 169.1 |
| Prefetch start and length (`n24g`) | 329.7 | 94.3 | 1772.1 | 150.7 |
| Prefetch both ends (`g24t`) | 268.5 | 93.6 | 1280.2 | 131.1 |
| Prefetch both ends, 48 ahead (`g48t`) | 271.7 | 93.5 | 1304.5 | 134.5 |
| Original Rela, text + data | 265.2 | 53.1 | 544.8 | 49.5 |
| Gather 8 (`r8`) | 183.0 | 18.5 | 916.6 | 80.3 |
| Gather 16 (`rgather`) | 171.4 | 14.1 | 1020.1 | 68.9 |

The direct scatter beats the delayed stores on cycles. It increases backend stalls on raddbg and
the shipping ISA layer does not implement it for the v3 build. Gathering 16 indices at once
amortizes the cost of the gather, including the masked-off lanes. Skipping it on blocks entirely
made of section references (`rskip` and `r8s`) did not help. Packing and folding both benefit
from fewer branchy short loops. The comparisons still leave a small SQLite cost in name copying.

A supplementary IBS run on the original raddbg driver used `ldlat=128`. Of just 467 samples
in 560 entire compiles, only three loads landed inside the ELF intervals (see [ibs128](ibs128/)).
It cannot separate the costs of the table loads. The [unfiltered IBS results](PROFILE.md#memory-samples)
and the interventions above give the more useful evidence.

## Combined changes

The third comparison used 23 builds in each of 46 rounds. Each build had to reproduce the
unmodified compiler's object first. All candidates use the same 16-wide gather and packer.
The [raddbg](third-raddbg.txt) and [SQLite](third-sqlite3.txt) tables give every interval,
including total retired instructions. See the [raw samples](third/). Medians below are
thousands per fresh process. The last two columns cover the whole measured ELF writer,
including the file handoff.

| Version | raddbg names | SQLite names | raddbg cycles | SQLite cycles | raddbg BE_STAL | SQLite BE_STAL |
|---|---:|---:|---:|---:|---:|---:|
| Baseline | 469.1 | 95.9 | 2075.4 | 365.8 | 11386.4 | 1283.4 |
| Start and length, flush from 64 patches (`join`) | 333.0 | 95.1 | 1772.4 | 296.3 | 10128.3 | 901.5 |
| No name prefetch (`jno`) | 519.9 | 101.4 | 1961.5 | 302.1 | 11721.9 | 1010.3 |
| Extra pass over identifier metadata (`j1`) | 271.9 | 97.9 | 1717.3 | 298.6 | 9636.0 | 896.5 |
| Both ends, flush every 128 inputs (`b128`) | 265.4 | 94.2 | 1720.6 | 293.1 | 9594.1 | 869.7 |
| Same with explicit 16–32 byte case (`b128s`) | 267.3 | 94.1 | 1706.8 | 291.8 | 9442.9 | 877.1 |
| **Same as b128 with four bounded words (`b128q`)** | **257.2** | **78.2** | **1703.0** | **278.0** | **9583.9** | **929.6** |
| Four words and direct hardware scatter (`bscq`) | 254.6 | 77.9 | 1697.8 | 270.2 | 9950.6 | 965.3 |

Use the `b128q` approach. The 8–32 byte case copies four 8-byte words starting at 0, step,
length minus 8 minus step, and length minus 8. Step is 8 if the length is at least 16
and 0 otherwise. In the shorter case two of the stores repeat. This costs 41.1k and 33.8k
extra instructions over `b128` respectively, but avoids a length branch in the middle of
the distribution and saves 16.0k cycles in SQLite's name loop. No source or destination
padding is needed. The masked-load/full-store experiment (`b128w`) cost 411.1k cycles on
raddbg's names alone. A preliminary pass (`j1`) saved time over `join`. The rolling
prefetch of both ends still beat it on the name loop on both units. Asking for the next
six output lines early (`jp32` to `jp256`, `b128p`) has no consistent benefit.

Hardware scatter (`bscq`) would save 5.2k raddbg and 7.8k SQLite cycles in these
prototype totals. It raises stalled slots on both. Keeping ordered stores needs no new
host operation and also preserves the last write to a repeated location. Draining by
input count bounds both temporary arrays at exactly 128 elements, including the final
full-width store. The production version removes the extra 16 spare elements in the
prototype and factors the name copy into an inline helper. The final comparison must
measure that version independently.

## Reproducing the comparisons

Use the [baseline setup](METHOD.md), including the cross-build toolchain, inputs, stock driver
and `probe-bin`. Start in the work directory containing `base`, `probe` and `scripts`.
Each patch below is relative to the same instrumented baseline. Use a disposable experiment tree.

```sh
mkdir -p logs
git -C base worktree add --detach ../experiments HEAD
git -C experiments apply ../scripts/probe.patch
cp scripts/elf_probe.h experiments/src/buster/compiler/
for pair in fold:fold name:names pack:relas fold2:inputs pack8:eight name2:lengths name2:ends scatter:scatter together:together bounded:bounded; do
    cp probe/src/buster/compiler/encode.c experiments/src/buster/compiler/encode.c
    git -C experiments apply "../scripts/${pair%:*}.patch"
    scripts/build-many "scripts/${pair#*:}.variants"
done
```

Transfer the named driver directories and measurement scripts to the private benchpress
work directory, with `scripts/read` built as in the baseline. Run there from the same directory.

```sh
scripts/sequence scripts/first.plan
scripts/sequence scripts/second.plan
scripts/sequence scripts/third.plan
scripts/compare first raddbg
scripts/compare first sqlite3
scripts/compare second raddbg
scripts/compare second sqlite3
scripts/compare third raddbg
scripts/compare third sqlite3
```

The [initial combined prototype](scripts/combined.patch) applies to the clean baseline. It
shares the bounded input loads between folding and packing, with one packing helper for ordinary
data and text. [guards.c](scripts/guards.c) exercises that interface with inaccessible pages
following the input, output and remap tables. It also checks the signed displacement limits,
survivor order, repeated locations, and zero to 258 bytes per name at the end of a page.
These checks [passed](logs/guard-design.log) locally on the x86-64-v3 and Zen 5 builds before
placing the packer next to its caller and renaming two variables. The tables above measure the
individual experiments.

```sh
git -C base worktree add --detach ../design HEAD
git -C design apply ../scripts/combined.patch
scripts/guards design guard-design
```

## Testing the first candidate

The [first production comparison](RESULTS.md) on `7c257cc58` found a clear cycle saving
but a small, variable warm stall saving. I compared that revision directly with the
unmodified source and 12 more builds. Every build uses the same boundary measurements.
The [fourth plan](scripts/fourth.plan) runs 42 rotating cold rounds per unit and three
warm passes per build of seven repetitions each, rotating the starting build by five.
Each unit had a separate exclusive grant. Require byte parity on the two units before
timing, as in the earlier trials. [Reproduction](REPRODUCE.md#additional-alignment-and-prefetch-trials)
covers the extra builds.

Cold cycle counts (thousands) below are sums of the two Rela column medians in
[raddbg](fourth-raddbg.txt) and [SQLite](fourth-sqlite3.txt). Warm cycle counts are medians
of sums from the [raddbg](warm-raddbg.tsv) and [SQLite](warm-sqlite3.tsv) reports.
See [raw data](fourth/) and the [variant flags](scripts/lines.variants).

| Rela stores | Cold raddbg | Warm raddbg | Cold SQLite | Warm SQLite |
|---|---:|---:|---:|---:|
| Original | 262.8 | 262 | 53.5 | 51 |
| First candidate | 173.8 | 169 | 14.1 | 11 |
| Align within each section (za) | 172.6 | 167 | 14.4 | 12 |
| Aligned 512-bit streaming stores (zan) | 245.6 | 248 | 22.9 | 22 |
| Two 256-bit streaming stores (zan2) | 246.7 | 250 | 23.1 | 22 |
| Aligned plus write prefetch 256 ahead (zap) | 169.0 | 157 | 15.4 | 12 |
| Also prefetch input 128 ahead (zapi) | 169.9 | 160 | 13.6 | 12 |

Aligning the body consumes zero to seven leading records with the same bounded packer.
Both streaming versions include the store fence. Streaming raises the cost on both
inputs. The small benefit of alignment with write prefetch depends on the unit.
Prefetching the text locations as the patch array drains costs cycles on both units.

### Prefetching the metadata first

There are two dependent accesses before a source name can be copied. First the ID
stored in the symbol selects an entry in each of two tables. Only then are the
locations of the first and last bytes known. The earlier `g48f` trial brought in
both tables, but it prefetched only the first byte of the name. The new `zid` test
adds the table lookups 64 symbols ahead while keeping **both** name addresses 24
ahead and the four bounded word copies of `7c257cc58`.

| Symbols and names (thousands) | Cold cycles | Cold BE_STAL | Warm cycles | Warm BE_STAL |
|---|---:|---:|---:|---:|
| raddbg first candidate | 256.5 | 1,365.1 | 189 | 773 |
| raddbg with ID prefetch | 148.2 | 449.2 | 136 | 368 |
| SQLite first candidate | 76.1 | 183.5 | 73 | 144 |
| SQLite with ID prefetch | 77.2 | 152.7 | 74 | 128 |

The full cold raddbg writer dropped from 1,690.0k to 1,579.4k cycles and from
9.473M to 8.558M stalled slots, despite 61.7k additional instructions. SQLite's
writer went from 274.1k to 275.1k cycles. Prefetching the output symbols and string
table too (zboth) cost 3.1k cycles more on SQLite's names for no further gain on
raddbg. I kept the metadata prefetch for a comparison of distances.
