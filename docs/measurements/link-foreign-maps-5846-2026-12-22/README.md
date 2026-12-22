# String merging and CIE pooling as offset maps: the ceiling, Ryzen 7 9700X, 22 December 2026

Measurements behind the design in [buster#5846](https://github.com/buster14a/buster/issues/5846): what
`--merge-strings` and `--dedup-unwind` cost `buster-ld` today at equal work, and what the same work would cost as
per-section offset maps built on the lanes. Main `c03ccb09c84aceaa3ea5f724cae41b9f562ce1c4`, `./build.sh --config
Release` on benchpress with its staged Clang 23.1.4, under the exclusive lock, one hold an input. No product code was
changed; the probe is `patches/probe.patch`, a throwaway.

This record has no other linker's times: they are [buster#5842](https://github.com/buster14a/buster/issues/5842)'s,
whose matrix wasn't finished when it was taken.

## Results

Medians in milliseconds. "default", "both steps" and the maps' sums are whole-process wall times; the steps are
`--time`'s `dedup-unwind` and `merge-strings` stages in the link with both on. "as maps" is the probe's round.
"1t" is `--lanes 1` pinned to CPU 2, "mt" default lanes on every CPU.

| Input (1t) | default | both steps | CIE pooling | string merging | the steps' share | as maps (probe) | default + maps | both steps over that |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| synth_o | 63.6 | 91.7 | 25.4 | 4.0 | 32% | 3.53 | 67.1 | 1.37x |
| synth_g | 88.2 | 117.5 | 24.7 | 4.1 | 25% | 2.91 | 91.2 | 1.29x |
| buster_self | 59.0 | 85.3 | 25.0 | 4.0 | 34% | 5.96 | 65.0 | 1.31x |
| synthcpp_o | 42.9 | 52.7 | 8.9 | 1.1 | 19% | 0.68 | 43.5 | 1.21x |
| synthcpp_g | 175.0 | 184.5 | 9.0 | 1.1 | 5% | 0.92 | 176.0 | 1.05x |

| Probe step (1t), ms | select | merge | mark | symbols | section fixups | CIEs | CIE pointers |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| synth_o | 0.068 | 2.093 | 0.238 | 0.491 | 0.323 | 0.048 | 0.257 |
| synth_g | 0.012 | 1.467 | 0.284 | 0.494 | 0.329 | 0.054 | 0.262 |
| buster_self | 0.122 | 1.482 | 0.209 | 0.352 | 3.648 | 0.099 | 0.038 |
| synthcpp_o | 0.026 | 0.175 | 0.254 | 0.071 | 0.082 | 0.053 | 0.013 |
| synthcpp_g | 0.273 | 0.118 | 0.281 | 0.073 | 0.086 | 0.068 | 0.015 |

| buster#4444's merge (1t), ms | convert.debug concatenated | merged | difference | write.chunks concatenated | merged |
| --- | ---: | ---: | ---: | ---: | ---: |
| synth_g | 2.666 | 9.067 | 6.401 | 18.94 | 19.96 |
| buster_self | 2.843 | 7.426 | 4.583 | 29.00 | 28.91 |
| synthcpp_g | 9.899 | 56.578 | 46.679 | 95.53 | 67.78 |

| Input (mt) | default | both steps | CIE pooling | string merging | the steps' share | as maps (probe) | default + maps | both steps over that |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| synth_o | 24.2 | 65.7 | 36.6 | 4.4 | 62% | 1.63 | 25.9 | 2.54x |
| synth_g | 33.8 | 76.3 | 37.4 | 4.5 | 55% | 1.57 | 35.3 | 2.16x |
| buster_self | 28.8 | 70.7 | 37.5 | 4.6 | 60% | 1.95 | 30.7 | 2.30x |
| synthcpp_o | 22.6 | 36.8 | 12.5 | 1.1 | 37% | 0.35 | 22.9 | 1.60x |
| synthcpp_g | 66.3 | 80.1 | 13.4 | 1.1 | 18% | 0.53 | 66.8 | 1.20x |

| Probe step (mt), ms | select | merge | mark | symbols | section fixups | CIEs | CIE pointers |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| synth_o | 0.012 | 1.154 | 0.072 | 0.172 | 0.134 | 0.007 | 0.074 |
| synth_g | 0.009 | 1.044 | 0.077 | 0.170 | 0.143 | 0.012 | 0.114 |
| buster_self | 0.045 | 0.676 | 0.123 | 0.162 | 0.833 | 0.049 | 0.037 |
| synthcpp_o | 0.016 | 0.129 | 0.105 | 0.035 | 0.033 | 0.015 | 0.007 |
| synthcpp_g | 0.136 | 0.145 | 0.146 | 0.023 | 0.044 | 0.019 | 0.009 |

| buster#4444's merge (mt), ms | convert.debug concatenated | merged | difference | write.chunks concatenated | merged |
| --- | ---: | ---: | ---: | ---: | ---: |
| synth_g | 2.025 | 3.447 | 1.422 | 7.76 | 8.01 |
| buster_self | 1.179 | 3.109 | 1.930 | 11.59 | 11.47 |
| synthcpp_g | 3.877 | 17.182 | 13.305 | 40.35 | 26.20 |

## What the probe is

`patches/probe.patch` adds a round on the link's own lanes between the conversion and the write
(`BUSTER_PROBE=time`). It changes nothing in the link: its output was byte-identical to the unpatched linker's on every
input (`results/*/check.txt`). The round does the work that maps need, each step between two barriers:

- **select**: the `STRINGS` atoms by a compare of the class column, and their sections, costs and indices.
- **merge**: buster#4444's own kernel, `foreign_debug_strings_merge`, over those sections: the pool's bytes and each section's
  map. It ignores alignments above 1 (`census strings1 aligned` counts those sections), which changes places and no work.
- **mark**: the section symbols of the mapped atoms, by a read of every object's local symbols. The importer knows them,
  so the real form has no such step.
- **symbols**: every symbol of the link, 16 a gather, and a map lookup for each one in a mapped atom.
- **section fixups**: every fixup, 16 a gather, and a lookup of `S + A` for each one to a marked symbol.
- **CIEs**: each `.eh_frame` atom's CIEs hashed with their fixups and pooled, a lane at a time and then by lane 0.
- **CIE pointers**: each FDE's CIE pointer read, moved by its atom's distance and stored elsewhere.

What it leaves out: writing the smaller output, and references from debug sections to literals (clang's `-g` has one
for each literal: at the 9.6 ns a lookup of `buster_self`'s section fixups, about 1 ms on one lane for `synth_g`'s
104,449). `BUSTER_PROBE=census` counts what the steps work on.

## The estimate from buster#4444's costs

`plain-debug` is the same link with `--no-merge-debug-strings`, so the difference in `convert.debug` is what buster#4444's
merge costs. `results/estimate.txt` fits a cost a byte and a cost a string to the three `-g` inputs and applies it to
the literals of all five.

## How objects refer to mergeable sections

`scripts/relscan.c` over 22,058 objects: 16,676 from the 539 `.a`, `.o` and `.rlib` files of an Ubuntu 24.04 container
(GCC, GNU as, rustc), and the 5,382 of LLVM 23.1.4's own archives (clang). `results/relscan-gnu.txt` and
`results/relscan-llvm.txt` have the counts. Every reference through a section's own symbol, 132,306 of them, has `S + A`
at the start of an entry; none has it at `S + A + 4`, an instruction's end less its field. The biased references all
name a symbol of their own.

`scripts/bias.sh` makes the case that no assembler emits, a biased `R_X86_64_PC32` to the section's symbol. LLD 23.1.4,
mold 3.0.0, wild 0.10.0 and GNU ld 2.42 all map `S + A` as it stands and link a program that prints another string
(`results/bias.txt`).

## A prototype of CIE pooling in the writer

`patches/proto.patch`, a throwaway: once the frames are counted, each `.eh_frame` atom that is a CIE and its FDEs and
whose CIE is the first such atom's loses it. Its address is its place less the bytes it lost, the three chunk functions
add them where they turn a place in a piece into one in the atom, and each FDE's CIE pointer gains the atom's distance.
`scripts/proto-check.sh` (`results/proto-check.txt`): its outputs of both C programs, on 1 and 4 lanes, are the current
pass's byte for byte but for the build ID, which hashes the chunks and so depends on where they are cut; and exceptions
are caught through pooled frames in a PIE, a shared library and a static executable (403 CIEs dropped there).

Timed in whole links (`scripts/proto-hold.sh`, 31 rounds on one lane and 41 on default lanes, every row the prototype's own
executable; medians, ms), with its plan still serial on lane 0:

| Input | Lanes | default | prototype | current pass | write stage: default | prototype | current pass and its write |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| synth_o | 1 | 63.85 | 64.15 | 87.67 | 11.14 | 11.29 | 25.38 + 9.53 |
| synth_o | default | 25.06 | 24.93 | 62.02 | 4.74 | 4.88 | 36.29 + 5.12 |
| buster_self | 1 | 60.84 | 61.07 | 83.49 | 38.96 | 39.06 | 25.17 + 35.97 |
| buster_self | default | 29.15 | 29.13 | 67.02 | 18.36 | 18.46 | 38.50 + 17.54 |

The patch also gives `foreign_unwind_dedup_link.c` a field its copy of the link forgets: on main, `--dedup-unwind`
loses the output's `.note.gnu.property`.

## An edit through the daemon

`results/edit/edit.txt`: one of the 512 C objects rewritten in place with a version of the same size, then relinked
through a `buster-ld --daemon`, default lanes. `s7b` differs in one immediate, `s7s` in one letter of a literal. Every
last output was compared with a fresh link's.

## Files

- `results/INPUT/`: `1t.tsv` and `mt.tsv` (median, minimum, maximum and runs of every phase), `check.txt` (outputs' sizes
  and hashes on 1 and 8 lanes, their runs, the census), `before.txt` and `after.txt` (load, busiest processes, huge page
  counters). The raw rounds are archived (`ARCHIVED.tsv`).
- `results/proto-INPUT/`: the prototype's timing, as above.
- `results/sections.txt`: `.rodata` and `.eh_frame` sizes of the C and C++ programs from each linker, in the container.
- `scripts/hold.sh` (one hold), `steps.c` (the interleaved timer), `edit-hold.sh` and `edits.c` (the daemon),
  `queue.sh`, `table.sh` (these tables), `estimate.sh`.

## Inputs

[buster#4273](https://github.com/buster14a/buster/issues/4273)'s five large ones, made again: `synth_o`, `synth_g` (512 C units and `main.c`,
`linker-comparison-2026-12-06/scripts/generators/synth.py 512 200`), `synthcpp_o`, `synthcpp_g` (128 C++ units,
`synth_cpp.py 128 40 64`), compiled `-O2` and `-O2 -g` with clang 23.1.8 in the container; and `buster_self`, the 45
Release objects of buster `fe606dc70c9dcefaac26b3fd87522a5acd6368c0`, linked `-static`.
