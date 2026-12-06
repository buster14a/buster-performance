# The unwind writer's exact lanes from templates: their reach and their gate (#3454)

2026-12-06. [buster14a/buster#3454](https://github.com/buster14a/buster/issues/3454), Phase D of
[#2924](https://github.com/buster14a/buster/issues/2924): `unwind_write` (`unwind.c`) expanded templates for a closed
function without a frame pointer or tail calls, and left the others to an exact writer in their lanes
(`unwind_fde_scalar`: `unwind_fixed_scalar` and `unwind_tails_scalar`, an instruction at a time, and
`unwind_fde_bytes`, their sizes). This record counts those lanes in compiled code, and gates on the 9700X a writer that
has no exact lanes: a frame pointer's shapes get templates, and a function with tail calls or an open frame is written
in parts (its template through the prologue, its tail calls' segments, its epilogue). It writes the same bytes and is
at least as fast in 232 of 234 configurations; the two where it isn't are a shape no compiled function has.

## What the writer is given

`census/census.patch` (against main `61a04307e`, not for merge) counts each function `unwind_write` is given by the
route that writes it, into a file `BUSTER_CENSUS` names; `census/corpus.sh` compiles `sqlite3.c`, Lua 5.4.8's units
and musl's units (the CI corpus) with `-c --lanes 1`, with and without `-g` and `--tier1`; `census/read.py` prints
the counters (`census/*.txt`). Develop build, in the session's container: the counts don't depend on the machine.

| | Tier 0, `-g` | Tier 1 | Tier 1, `-g` |
| --- | ---: | ---: | ---: |
| `unwind_write` calls | 1,337 | 33 | 1,337 |
| of one function | 680 | 1 | 1,051 |
| of 2 to 8 | 601 | 6 | 254 |
| of 9 to 64 | 49 | 24 | 30 |
| of more | 7 | 2 | 2 |
| Functions | 6,521 | 2,027 | 3,857 |
| from templates | 6,514 | 1,274 | 2,507 |
| exact, a frame pointer | 7 | 0 | 0 |
| exact, tail calls | 0 | 0 | 0 |
| exact, open | 0 | 0 | 0 |
| row programs (`unwind_rows`, #4265) | 0 | 753 | 1,350 |

Tier 0 without `-g` writes no unwind tables for these units. So the exact fixed writer's reach is seven functions
with a frame pointer in 6,521, and no function with tail calls or an open frame in a fixed
descriptor: Tier 1's exceptional frames are all row programs since #1056, and Tier 0 wrote no tail calls for
these units. What every `-g` compile does reach is the template path, mostly in calls of one to
eight functions.

## The change

`gate/final.patch` (against main `61a04307e`; `gate/bench.patch` is its benchmark part alone, which `main` below is
built with):

- A frame pointer's 64 shapes have templates, after the 384 (`BUSTER_UNWIND_SHAPE_POINTERS`).
- `unwind_prologues` and `unwind_ends` give each template's bytes through its prologue and through its epilogue. A
  function with tail calls or an open frame is written in parts (`unwind_function_parts`): the template's first
  range, the tail calls, and the second range unless it is open, each compacted after the one before.
- A tail call's CFI has its own 192 templates (`unwind_tail_templates`, by the saves and whether the function
  allocates or has a frame pointer), each holding as many tail calls as sixteen events and 64 bytes do. A step
  (`unwind_tails_vector`) loads their events' ends, subtracts each one's predecessor, forms the advance opcodes and
  operands, permutes them into the template, compresses the short advances' operand bytes away and stores.
- Sizes: `unwind_parts_bytes`, the templates' two ranges and the tail calls' segments less the operand bytes their
  deltas don't need, sixteen deltas a comparison.
- `unwind_fixed_scalar`, `unwind_tails_scalar`, `unwind_fde_scalar`, `unwind_fde_bytes`, `unwind_fixed_bytes`,
  `unwind_advance`, `unwind_advance_size`, `unwind_uleb` and `unwind_uleb_size` are gone. Row programs keep the row
  writer.
- `benchmark-unwind --writer` times `unwind_write` alone on one shape of descriptor (`--saved`, `--frame`,
  `--pointer`, `--open`, `--tails`, `--delta`, `--functions`), and prints its bytes' hash.

The bytes are the exact writer's: `test-unwind`'s frozen digests of the emitters hold, the benchmark's hash is the
same by both compilers in each of the gate's 234 configurations, and `sqlite3.o` with `-g` is the same file at both
tiers. `test-unwind` now also writes 6,272 shapes in parts (64 save masks with no allocation, 16 bytes and 4,096,
and a frame pointer's 32; closed and open; none to 28 tail calls) and compares each with the row writer's bytes for
the same rows, and decodes it.

## Time on the 9700X

`gate/gate.sh`, under the host's lock, pinned to CPU 2; Release builds of main `61a04307e` with `gate/bench.patch`
(`main`) and with the change, by `gate/mk.sh` (clang 23.1.4; the compilers' SHA-256 in `gate/compiler-*.sha256`).
Each of `gate/configs.sh`'s 234 configurations of `benchmark-unwind --writer`, the two compilers in turn, five
rounds; each figure is the median of the rounds' cycles per function (each a 21-pass median). `gate/g3.md` is the
table (`main` against `final`, the change as proposed); below, change over main (`gate/summary.py`).

Without tail calls, by the functions a call writes (`plain`: the shapes the templates had; `s03`: the saves' mask;
`frame64`: the allocation):

| Shape | 1 | 2 | 8 | 9 | 64 | 1024 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `plain-s00` | 0.631 | 0.649 | 0.597 | 0.852 | 0.887 | 0.858 |
| `plain-s03-frame64` | 0.641 | 0.634 | 0.620 | 0.843 | 0.879 | 0.867 |
| `plain-s3f-frame4096` | 0.659 | 0.627 | 0.562 | 0.784 | 0.851 | 0.869 |
| `pointer-s00` | 0.732 | 0.631 | 0.545 | 0.789 | 0.770 | 0.792 |
| `pointer-s01` | 0.665 | 0.545 | 0.458 | 0.680 | 0.663 | 0.665 |
| `pointer-s3d` | 0.496 | 0.399 | 0.327 | 0.481 | 0.450 | 0.461 |
| `open-s00` | 0.792 | 0.726 | 0.672 | 0.999 | 0.985 | 0.978 |
| `open-s03-frame64` | 0.598 | 0.553 | 0.462 | 0.719 | 0.690 | 0.696 |
| `open-pointer-s01` | 0.643 | 0.600 | 0.510 | 0.788 | 0.768 | 0.769 |

With tail calls, by their count in each function:

| Shape, functions a call | 1 | 2 | 3 | 4 | 5 | 8 | 9 | 10 | 16 | 17 | 64 | 256 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `tails-s00`, 1 | 0.988 | 0.909 | 0.778 | 0.741 | 0.699 | 0.552 | 0.527 | 0.542 | 0.350 | 0.343 | 0.244 | 0.175 |
| `tails-s00`, 64 | 1.257 | 1.022 | 0.863 | 0.785 | 0.723 | 0.528 | 0.494 | 0.505 | 0.322 | 0.327 | 0.270 | 0.208 |
| `tails-s00-frame64`, 1 | 0.785 | 0.674 | 0.595 | 0.539 | 0.508 | 0.385 | 0.384 | 0.357 | 0.366 | 0.379 | 0.296 | 0.262 |
| `tails-s00-frame64`, 64 | 0.969 | 0.769 | 0.660 | 0.584 | 0.554 | 0.403 | 0.434 | 0.405 | 0.462 | 0.467 | 0.348 | 0.339 |
| `tails-s03-frame64`, 1 | 0.589 | 0.473 | 0.411 | 0.349 | 0.337 | 0.370 | 0.362 | 0.318 | 0.322 | 0.321 | 0.273 | 0.264 |
| `tails-s03-frame64`, 64 | 0.661 | 0.508 | 0.444 | 0.376 | 0.391 | 0.449 | 0.426 | 0.379 | 0.367 | 0.375 | 0.351 | 0.334 |
| `tails-s3f-frame64`, 1 | 0.373 | 0.305 | 0.268 | 0.336 | 0.292 | 0.297 | 0.272 | 0.253 | 0.285 | 0.270 | 0.268 | 0.265 |
| `tails-s3f-frame64`, 64 | 0.390 | 0.337 | 0.296 | 0.396 | 0.346 | 0.351 | 0.326 | 0.294 | 0.341 | 0.326 | 0.339 | 0.331 |
| `tails-pointer-s00`, 1 | 0.819 | 0.710 | 0.621 | 0.547 | 0.496 | 0.366 | 0.363 | 0.341 | 0.333 | 0.345 | 0.257 | 0.220 |
| `tails-pointer-s00`, 64 | 0.985 | 0.809 | 0.655 | 0.565 | 0.544 | 0.379 | 0.408 | 0.381 | 0.394 | 0.411 | 0.291 | 0.257 |
| `tails-pointer-s3d`, 1 | 0.458 | 0.374 | 0.327 | 0.301 | 0.411 | 0.320 | 0.284 | 0.365 | 0.348 | 0.326 | 0.378 | 0.386 |
| `tails-pointer-s3d`, 64 | 0.498 | 0.410 | 0.376 | 0.328 | 0.499 | 0.362 | 0.318 | 0.436 | 0.399 | 0.378 | 0.482 | 0.483 |
| `tails-open-s03-frame64`, 1 | 0.704 | 0.552 | 0.465 | 0.384 | 0.351 | 0.374 | 0.353 | 0.316 | 0.331 | 0.339 | 0.276 | 0.267 |
| `tails-open-s03-frame64`, 64 | 0.685 | 0.518 | 0.442 | 0.356 | 0.352 | 0.444 | 0.400 | 0.346 | 0.355 | 0.361 | 0.348 | 0.333 |

With longer advances (`--delta`: one, two and four operand bytes), 64 functions a call:

| Shape | 100 | 300 | 70000 |
| --- | ---: | ---: | ---: |
| `plain-s03-frame64-f64` | 0.880 | 0.856 | 0.889 |
| `pointer-s01-f64` | 0.540 | 0.517 | 0.525 |
| `tails-s00-f64-t9` | 0.366 | 0.396 | 0.342 |
| `tails-s03-frame64-f64-t4` | 0.269 | 0.259 | 0.258 |

Ratios from 0.175 to 1.257; two of 234 above 1, both a frameless function's tail calls in calls of 64 functions:
one tail call (95.2 cycles a function by main, 119.7 by the change) and two (111.3 and 113.7). Their FDE is 17
bytes of header and three or four more a tail call, which the exact writer stored a byte at a time; the parts pay a
sizing of the tail calls' deltas in both of `unwind_write`'s passes (a call of more than eight functions sizes its
batches twice) and three compacted stores (`gate/prof/*-tails-s00-64-1.*`: `unwind_batch`, which holds the sizing,
is 54% of the change's samples and 39% of main's). No function of the corpus has tail calls in a fixed descriptor,
so under #2924's rule (a route no realistic input reaches goes, the vector path covering it with a fixture) the
exact writer goes all the same; the configurations are in `test-unwind`'s shapes.

The compile (`gate/compile.sh`, `gate/c2.md`: `benchmark-unwind`'s backend chain with CFI, and `-c -g` of
`sqlite3.c` under `perf stat`, five rounds):

| Run | main | head2 | head2/main |
| --- | ---: | ---: | ---: |
| chain, vector CFI, 256 functions: cycles/entry | 127.183 (126.559-127.296) | 125.024 (124.775-125.509) | 0.983 |
| chain, vector CFI, 4096 functions: cycles/entry | 136.392 (136.123-137.135) | 134.588 (134.454-135.124) | 0.987 |
| chain, published CFI, 256 functions: cycles/entry | 75.243 (74.635-76.581) | 74.231 (73.804-74.491) | 0.987 |
| chain, published CFI, 4096 functions: cycles/entry | 94.316 (94.147-94.532) | 93.180 (93.126-93.505) | 0.988 |
| `-c -g` `sqlite3.c`, tier0: user cycles, millions | 700.4 (698.8-718.4) | 703.6 (700.4-709.4) | 1.0045 |
| `-c -g` `sqlite3.c`, tier0: user instructions, millions | 1,509.8 (1,509.8-1,509.8) | 1,509.7 (1,509.7-1,509.7) | 0.9999 |
| `-c -g` `sqlite3.c`, tier1: user cycles, millions | 6,054.8 (6,047.9-6,081.2) | 6,038.7 (6,033.8-6,047.8) | 0.9973 |
| `-c -g` `sqlite3.c`, tier1: user instructions, millions | 13,434.8 (13,434.8-13,434.8) | 13,434.7 (13,434.7-13,434.7) | 1.0000 |

`sqlite3.o`, tier0, every run of both: `4ce191fb717fe56d75a4be58a3a59448e85383701bfdd558e9006cde13170f54`
`sqlite3.o`, tier1, every run of both: `e798546df9959398d2bc301018c0b468c3aec7095bc7aa002cf61f89f2ef8709`

The chain's CFI is 0.98 to 0.99 of main's cycles; the whole compile is main's within the runs' spread, with the
same instruction count to 0.01%.

`g2` and `c2` ran `head2`, and `g3` ran `final`: `gate/head2.patch` with its comments brought up to date and one
local renamed. The two compilers' `.text` is the same bytes (SHA-256
`886e0190b01a28d6bb24e26f2d2239776b8f6342f492861d3625be4f115919be`), and `g2.md` agrees with `g3.md` (three
configurations above 1 there: the same two, and `tails-pointer-s00-f64-t1` at 1.002).

## A constant mask in the lane loop

The change's first form (`gate/head.patch`, gate `g1`) lost on the shapes it didn't mean to touch: 1.20 to 1.52 of
main's cycles on the `plain` shapes from eight functions a call (`gate/g1.md`), with fewer instructions:

| Millions | main | head | final |
| --- | ---: | ---: | ---: |
| User cycles | 341.6 | 509.1 | 304.6 |
| User instructions | 1,515.7 | 1,357.8 | 1,271.5 |
| Loads forwarded from a store (`ls_stlf`) | 91.8 | 61.1 | 37.2 |
| The benchmark's cycles a function | 61.8 | 91.5 | 55.2 |

(`gate/stat.sh`, `gate/s1.md`: `perf stat` of `benchmark-unwind --writer --functions 64`, the whole process, the median
of three runs; `head` is the first form and `final` the change.) Its lane loop loaded each function's 14 offsets by
`_mm512_maskz_loadu_epi32(0x3fff, …)`, and clang materializes a constant `__mmask16` as `mov $0x3fff,%r10w; kmovd
%r10d,%k1`: a write of the register's low 16 bits, which keeps the rest of the register as an input. Where that register
last held a value computed from the lane before (here a `setne`'s result), every lane's load waits for the last lane's
work, and the loop that should run several lanes at once in the reorder buffer runs them one after another
(`gate/prof/head-plain-64.*`: `unwind_batch` 71% of the samples against main's 48%). `gate/imm16-*.txt` lists the 16-bit
immediates moved to registers in the writer's functions: five in main's, seven in the first form's, none in the
change's.

The change forms its deltas and holes without mask constants: the offsets' load is the whole 64 bytes, which the
descriptor holds (a static assertion), their predecessors come by `valignd` with zero, the holes' last lanes by a
two-source permute, and the advance operands' don't-care lanes by an OR with a constant vector. With that, the lane
loop's totals in locals, and the size pass's batch kept for a call of eight functions or fewer, the `plain` shapes
went from 1.2 to 1.5 of main's cycles to 0.56 to 0.89.

## Files

- `census/`: `census.patch`, `corpus.sh`, `read.py`, and the counters as text.
- `gate/`: the base commit; the patches (`bench.patch`, `head.patch`, `head2.patch`, `final.patch`); `mk.sh`,
  `configs.sh`, `gate.sh`, `compile.sh`, `stat.sh`, `prof.sh`, `chain1.sh` to `chain5.sh`; `table.py`, `summary.py`,
  `compile-table.py`, `stat-table.py`; the compilers' hashes; the tables (`g1.md` to `g3.md`, `c1.md`, `c2.md`,
  `s1.md`); the 16-bit immediates (`imm16-*.txt`); every run's output (`raw.tar.xz`: `g1` to `g3`, `c1`, `c2`, `s1`);
  and the profiles (`prof/`: `perf report`'s head and the benchmark's output of each; `prof.tar.xz`: those and
  the annotations).
