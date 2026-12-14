# Packed constant selection on Zen 5

This comparison uses Buster’s per-lane IR constant select at `0d70e015c4e499a88c942d8fc73cbc2ebf795706` and its replacement with AVX-512 masked moves. The replacement has one operation for each IR lane width. The result has zeroes beyond the vector’s logical width. [Issue #3445](https://github.com/buster14a/buster/issues/3445)

The harness reproduces the original and replacement statements in separate functions. Clang 23.1.4 built both at `-O3 -march=znver5`. The test ran on CPU 2 of the Ryzen 7 9700X under the benchpress lock. Each cell compares every byte of the result on 128 inputs, including filled words above the logical width. It records eleven pairs of 4,096 calls and reverses their order each round. Mask kinds 0–3 are all-off, all-on, alternating and pseudo-random. Offsets are byte offsets from a 64-byte-aligned base.

| Vector width | Lane widths | Masks | Placements | At or below baseline |
| ---: | --- | ---: | ---: | ---: |
| 128 bits | 8, 16, 32, 64 | 4 | 3 | 48/48 |
| 256 bits | 8, 16, 32, 64 | 4 | 3 | 48/48 |
| 512 bits | 8, 16, 32, 64 | 4 | 3 | 48/48 |

All 18,432 byte comparisons agreed. The highest median paired TSC ratio was 0.1402 at 128 bits with 64-bit lanes, an 8-byte offset, and a pseudo-random mask. The median across all cells was 0.0810. The CSV retains every individual measurement. The archive contains both disassemblies and the native output.

## Complete compilations with default Tier 1 passes

Three alternating pairs compiled each corpus at `-g -c --lanes 1 --tier1`. All 1,371 objects and both compiler streams matched in each pair. The native optimizer suite passed 388,277 checks. The change remains in draft while the timing work continues. [PR #3780](https://github.com/buster14a/buster/pull/3780)

| Corpus | Median user cycles | Paired range | Median user instructions |
| --- | ---: | ---: | ---: |
| Lua | −0.107% | −0.174% to +0.247% | <0.001% change |
| SQLite | +0.102% | −0.742% to +0.147% | <0.001% change |
| musl | +0.313% | +0.112% to +0.637% | −0.003% |

The archive contains the raw counters, object manifests and compiler streams for the default mode. Whole-compiler medians for SQLite and musl exceed the baseline. [Hosted checks](https://github.com/buster14a/buster/actions/runs/46393420558)

## Complete compilations with all Tier 1 passes

Three alternating pairs reproduced all 1,371 objects and both compiler streams. The paired median cycle changes were −0.303% for Lua, −0.155% for SQLite and +0.132% for musl. `whole-compiler.tar.gz` includes all six comparisons, raw counters, object manifests and runner.

The eleven-round repeat interleaves the candidate and two invocations of the
same baseline binary. In default SQLite, wall time changed by −0.372% and user
cycles by +0.308%. In default musl they changed by −0.080% and −0.165%, and in
all-pass musl they changed by +0.217% and −0.063%. The cycle result in SQLite
and the all-pass musl wall result remain visible in the repeat. The archive
and text summary preserve the paired spread and same-binary control.

Moving the packed select helper out of the shared fold cleared all 144
isolated timing cells even with the extra call in the harness. The worst
median ratio was 0.2741. Eleven-round controls measured cycle changes of
−0.205% for default SQLite and −0.245% for all-pass musl, with median
wall time down 0.411% and 0.821%. This code is submitted at
`e638b5a12a08eb18faf1d601850f8872008eb56f`. The exact revision's full
optimizer and corpus qualification is underway.

The exact submitted compiler passed 388,277 optimizer checks and matched
all 2,742 objects and both streams from the six workloads. Its machine
code matches the measured prototype. Both `.text` sections hash to
`669a651b87b902d4b2f747a33a3803a4cb96f8a0aee715698b76b51ed368feff`.

The final eleven-round wall medians were within the corresponding
same-binary ranges. Default SQLite user cycles changed by +0.076% and
all-pass SQLite by +0.176%. The earlier run of identical machine code
measured −0.205% in default SQLite. Default musl cycles changed by
+0.072%. Both Lua modes and all-pass musl used fewer median cycles.

The integrated baseline is `78bb45d80dd09b38be375b8d6ecc6cc49c7fcfa6`.
Merge resolution `fc50629882cdcc85566c407a7d5b699292e22f9d` retained
both the packed shift and packed select folds. Its compiler passed
389,646 optimizer checks and reproduced all 2,742 objects and streams.
It used 0.386% more cycles on default Lua and 0.282% more on default
SQLite, beyond the corresponding same-binary ranges.

Removing the cold annotation while retaining a separate helper measured
+0.155% and +0.025% cycle changes, respectively. Inlining the select
measured −0.078% and −0.167%, with median wall time also lower on both.
The inline form is submitted at `bbbe9b0a9f95f5cbf99f31be099f7b2282e10347`.
Its exact whole-compiler qualification is underway.

The exact inline revision passed 389,646 optimizer checks and hosted CI.
It matched all 2,742 objects and both streams. Its `.text` section and
the earlier inline prototype both hash to
`f088018bfe5a3aed021c0c02a8f97b0a4d0e01351ad9a9b7c1f1306155cf89a0`.
Controlled median wall time fell by 0.158% to 0.927% across the six
workloads, and median cycles fell by 0.125% to 0.396%.
