# FILE_SCOPE on `sqlite3.c` (buster#4961)

FILE_SCOPE is `wf_lower_tile`'s work at file scope: everything except function bodies, which run as FUNC_BODY.

**The gate and the starting point.** At `f8bbbd890` it reads 2.38 M cycles against its 2.0 M gate (`--perf-stages 5`,
`profile/stages-k24.txt`):

| measure | value |
|---|---|
| instructions | 5.71 M |
| IPC | 2.40 |
| mispredicts | 31.5 K |
| empty front-end slots | 11.3 M |
| op-cache misses | 0.65 M |
| L1I misses | 36.4 K |

All runs are on the 9700X under the host lock.

## What it handles

The trace census counts, per compile:

| item | count |
|---|---|
| prototypes | 3,670 |
| function definitions | 2,608 |
| typedefs | 508 |
| struct definitions | 366 |
| variable definitions | 102 |

These come to 152,714 file-scope tokens, 21.7% of the 702,361 expanded tokens.

## Where its time goes

**By function.** `fsprof.sh` builds the stages driver with frame pointers and gives each sample the stage of its
innermost stage entry. At a period of 100,003 it isn't throttled. The functions are from `profile/fs-k24u/`, built
with PIE; addr2line can't place PIE addresses, so the by-line data in `profile/fs-k24n/` comes from a build without PIE,
which the script now always makes:

| function | share of FILE_SCOPE |
|---|---|
| `wf_lower_tile` itself | 22% |
| type parsing | 15% |
| parameter parsing | 15% |
| `wf_next_bit_long` | 5% |
| attribute skipping | 4% |
| the `)` search | 4% |
| everything else, each | under 3% |

The lines are flat: the top source line is 3.3% (`fs-k24n/lines.txt`). The L1I-miss and empty-slot profiles have the same
shape. The profile also counts `wf_flush_and_patch_tile` and `wf_encode_flush` here, though the stage counters charge
them to ENCODE.

**By stretch.** The timing copies (`timing/`) split FILE_SCOPE by what runs between two function bodies:

| stretch | share |
|---|---|
| header only: the next definition's header, about 420 core cycles each, 2,598 a compile | 44% |
| stretches holding other items | 41% |
| tile tails | 15% |

Within the other items, the larger parts are:

| item | count per compile | time each | share of FILE_SCOPE |
|---|---|---|---|
| `extern` prototypes | 2,389 | about 124 TSC | about 15% |
| initialized `static` tables | 116 | about 2,060 TSC | about 12% |
| `struct` items | 256 | 367 TSC | about 5% |

**Why so much of it is fetch stall.** FUNC_BODY's large hot code evicts FILE_SCOPE's between every two function
bodies. A header then runs about 970 instructions of evicted code.

## What was tried

- **Grouping 19 FILE_SCOPE functions into one section** (`layout/`, `patches/t-fsl.patch`): FILE_SCOPE 2.375 M against
  2.394 M, means of six runs over three placements, within noise. Refuted: where the code sits doesn't cut the stalls.
- **A pointer-parameter fast path** (`ptr-param/`): `[const] (T | void | char | int | unsigned char) *... name`,
  qualifiers among the stars, before `,` or `)`. It gives the type and `last_ty_extra` the general path gives.
  FILE_SCOPE reads 2.337-2.391 M against 2.398-2.424 M off on one binary: -0.054 M, -2.2%, with 0.176 M fewer
  instructions. That is about a third of what the timers suggested; their own cost had inflated the general path.
- **Its qualification** (`ptr-param/k25/`, against `f8bbbd890` at three placements): objects identical on 1,592 units,
  batch equal to single in three orders, RAD's five unity builds at tile targets 4096 and 49152, `wf_gates` 9/9;
  `sqlite3.c` 1.0006, 1.0020, 0.9950 and `shell.c` 1.0004, 1.0005, 0.9995 (paired cold time, within noise). But musl's
  one-process batch was slower at every placement: 1.0042, 1.0024, 1.0052. That version refused unnamed parameters
  after doing its work, so every unnamed prototype parameter paid both paths, and FUNC_BODY retired 77 K more
  instructions (prototypes are kept lazily and parsed at their first call).
- **The landed version** (buster `931c5d5a8`) takes an unnamed parameter with id 0, as the general path does. On one
  binary with the path behind a knob (`ptr-param/arms.txt`): FILE_SCOPE 2.342-2.358 M against 2.371-2.388 M off
  (-0.027 M, -1.1%), 0.169 M fewer instructions, FUNC_BODY 65 K fewer; musl's batch 0.16% faster with it on
  (off/on 1.0016, quartiles 0.9998-1.0062) and Lua's within noise (0.9976, quartiles 0.9956-1.0007). Its own checks
  (`ptr-param/k26/`): objects identical on 1,592 units against `f8bbbd890`, batch equal to single in three orders
  (musl, syn), RAD 10 of 10, `wf_gates` 9/9. Its cold single-unit times weren't paired again: the change from the
  version above only skips work on unnamed parameters.

## Where this leaves the gate

Fast paths of this size close the 0.38 M gap only about 0.05 M at a time. The large remaining cost is re-fetching
evicted code between function bodies, which only a different order of work would cut. One such order: a tile's
file-scope items in one pass while their code is warm, then its bodies. But that changes object layout and which
declarations a body sees, which matters for legal edge cases such as a K&R call before a later prototype.
