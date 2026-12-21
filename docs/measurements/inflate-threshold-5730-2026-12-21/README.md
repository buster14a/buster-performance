# `inflate.c`'s short-stream step-table threshold ([buster#5730](https://github.com/buster14a/buster/issues/5730)), Ryzen 7 9700X, 21 December 2026

The threshold slice of #5705's step-table follow-up (#5730): the step table costs about 11,000 cycles to build per
dynamic block, so short streams and blocks paid more for it than its fast loop saved. Main's `inflate.c` after
[buster#5729](https://github.com/buster14a/buster/pull/5729) built the table whenever the stream had 1,024 or more
output bytes left, and decoded blocks without the table in the careful loop, losing main's symbol-at-a-time fast loop.
This record measures the threshold and the return of that fast loop for blocks that build no steps, on valid
zlib-compressed debug sections.

Base is main `6929515dc457669039e04b570f79136a865a4154` (`./build.sh --config Release`, executable SHA-256
`868556a854851bffc6ffddff14a27756b66ad3d0681c1db6eb23b1ce57874426`); head is `bdd7b76260003b15a9322a5c23a1a54b9034ed82`
(same tree and toolchain, executable SHA-256 `f2e6b0af0a3a3e1d3d2c20d34bffb653a59796167d2b44a21af0d641c68f2860`).
The change raises `BUSTER_INFLATE_STEP_FROM` from 1,024 to 3,584 (the lowest under-4K total in the threshold sweep
below) and runs the pre-step-table symbol fast loop for blocks without steps, keeping the step loop for blocks with
steps and the careful loop for both blocks' rest. `scripts/build-base.sh` and `scripts/build-head.sh` build the two
executables; `results/build-*.txt`, `results/build-*.log` and `results/versions.txt` hold the hashes, logs and tools.

## Inputs

`scripts/prep.sh` prepares four groups of real objects with zlib-compressed debug sections: SQLite's shell and
`sqlite3.c` from the pinned corpus (`sqlite/zl`, and GCC 16.2.1's `-gz=zlib` DWARF in `sqlite/gcc-gz`), Buster's own
10 Release objects (`self/zl` and `self/zg`), and 78 single-file tools (`tools/zl` and `tools/zg`). All groups used
for timing are `zl`: `sqlite/zl`, `sqlite/gcc-gz`, `self/zl` and `tools/zl`. The streams are valid zlib streams:
`scripts/census.c` checks every stream's output byte for byte against the system zlib 1.3.2's `uncompress` before
timing it (and dies on any mismatch), and every object's SHA-256 is in `results/inputs.sha256`. The inputs are the
census's preparation on this main; `tools` has 78 compiled tools rather than the earlier record's 74.

`results/stream_sizes.txt` lists the streams by output size: `self/zl` has 23 streams under 4 KiB (47,099 bytes),
`tools/zl` 377 (573,019 bytes), `sqlite/zl` 4 (5,626 bytes) and `sqlite/gcc-gz` 5 (4,071 bytes).

## Threshold sweep

`scripts/mkvariants.sh` makes `inflate.c` variants from the base tree and substitutes `BUSTER_INFLATE_STEP_FROM`;
`scripts/ab.sh TAG TURNS VARIANT...` compiles each variant's census (same flags, same tree, only `inflate.c` differs),
then runs whole-process censuses taking turns on CPU 2 under the 9700X lock. `scripts/classes.sh` and
`scripts/table.sh` take the medians of the turns. Every variant after `s1024` includes the returned symbol fast loop, so
the sweep isolates the threshold; `base` is main's current `inflate.c` without that loop and `old` is pre-#5729 main
(`3bb0f1036`).

Under-4K decoder cycles summed over the four groups (5-turn `sym2` and 3-turn `sym` results):

| variant | threshold, bytes | under-4K cycles, `sym2` (5 turns) | under-4K cycles, `sym` (3 turns) | delta vs `base` (`sym2`) |
| --- | ---: | ---: | ---: | ---: |
| `base` | 1,024 (main, no symbol loop) | 12,028,879 | — | — |
| `s1024` | 1,024 | — | 11,956,144 | — |
| `s1536` | 1,536 | — | 11,488,267 | — |
| `s2048` | 2,048 | — | 11,049,075 | — |
| `s2560` | 2,560 | 10,867,661 | 10,911,642 | -9.7% |
| `s3072` | 3,072 | 10,770,854 | 10,770,549 | -10.5% |
| `s3584` | 3,584 | **10,716,488** | **10,697,923** | **-10.9%** |
| `s4096` | 4,096 | 10,724,677 | 10,727,194 | -10.8% |

3,584 is lowest in both sweeps (within 0.08% of 4,096). A block's step loop saves about 3.4 cycles a byte over the
symbol fast loop once the copy's masked load/store is counted, against the ~11,000-cycle build, putting the measured
break-even near 3.5 KiB. `sym`'s `old` variant (pre-step-table main) read 11,275,639 under-4K cycles in its 3-turn hold:
the final head is below pre-#5729 main's under-4K total too, and 10.9% below the step-table-only base.

## Final gate: decoder and `builds+steps`

`scripts/ab.sh final 5 base head` (`ROUNDS=15`, 5 turns, `results/final-*`), medians:

| Group | Decoder | MB/s out | Cycles/byte | Instructions/byte | Cycles/symbol | Misses/symbol | Cycles |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite/zl` | base | 1,192 | 4.62 | 18.88 | 13.6 | 0.044 | 16,898,241 |
| `sqlite/zl` | head | 1,194 | 4.61 | 18.85 | 13.6 | 0.044 | 16,877,480 |
| `sqlite/gcc-gz` | base | 1,771 | 3.10 | 13.46 | 13.0 | 0.069 | 15,591,999 |
| `sqlite/gcc-gz` | head | 1,777 | 3.09 | 13.45 | 12.9 | 0.069 | 15,550,765 |
| `self/zl` | base | 1,211 | 4.57 | 19.08 | 13.3 | 0.050 | 53,546,178 |
| `self/zl` | head | 1,215 | 4.55 | 19.03 | 13.3 | 0.050 | 53,380,814 |
| `tools/zl` | base | 1,112 | 4.98 | 20.23 | 14.2 | 0.050 | 161,772,582 |
| `tools/zl` | head | 1,122 | 4.94 | 20.11 | 14.1 | 0.052 | 160,320,071 |

Under-4K class (`scripts/classes.sh final base head`, `results/final-*`):

| Group | Streams | Out bytes | Base cycles | Head cycles | Delta | Base cycles/byte | Head cycles/byte | Base cycles/stream | Head cycles/stream |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite/zl` | 4 | 5,626 | 106,054 | 98,810 | -6.8% | 18.85 | 17.56 | 26,514 | 24,702 |
| `sqlite/gcc-gz` | 5 | 4,071 | 94,794 | 94,946 | +0.2% | 23.29 | 23.32 | 18,959 | 18,989 |
| `self/zl` | 23 | 47,099 | 762,257 | 643,040 | -15.6% | 16.18 | 13.65 | 33,142 | 27,958 |
| `tools/zl` | 377 | 573,019 | 11,072,546 | 9,882,535 | -10.7% | 19.32 | 17.25 | 29,370 | 26,214 |

The `builds+steps` row (a block's three code builds and its step table) is unchanged, as expected: `self/zl`
7,249,615 → 7,233,996 cycles (23,538 → 23,487 a dynamic block, -0.2% noise), `sqlite/gcc-gz` 1,934,285 → 1,929,046,
`sqlite/zl` 2,100,283 → 2,099,885 and `tools/zl` 27,724,777 → 27,685,882 (23,220 → 23,188; the step-build code is
untouched, and instructions/block are identical). The other three size classes are unchanged within noise; the long
streams keep the step loop.

## Final gate: `zl` links

`scripts/link.sh` links each input with the clang driver's own ld line (`scripts/linkargs.sh`), four arms taking turns
over their own outputs on tmpfs, 21 rounds under the 9700X lock; medians from `scripts/links.sh` (`results/link-*`).
All four arms of an input write the same bytes (`results/link-*.log`: `self` 18,719,632 bytes SHA-256 prefix
`d3fbc429167e22ca6624b8c5610f63ab`, `sqlite` 5,277,048 bytes `c3947fe402e6fc03f1ed50d78eef6b6c`).

One lane (`--lanes 1`, CPU 2), medians of 21 links under `perf stat`:

| Input | Arm | Task ms | User cycles | Kernel cycles | User instructions | User branch misses |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| `self` | base, `none` | 7.920 | 29,741,338 | 14,098,879 | 65,443,216 | 226,764 |
| `self` | head, `none` | 7.920 | 29,809,105 | 13,954,324 | 65,442,516 | 227,496 |
| `self` | base, `zl` | 17.520 | 82,521,563 | 14,665,183 | 288,966,482 | 427,704 |
| `self` | head, `zl` | 17.420 | 82,384,564 | 14,301,131 | 288,685,384 | 432,085 |
| `sqlite` | base, `none` | 2.020 | 6,042,027 | 5,118,318 | 11,093,489 | 47,739 |
| `sqlite` | head, `none` | 2.040 | 6,026,616 | 5,142,796 | 11,091,584 | 48,248 |
| `sqlite` | base, `zl` | 5.060 | 22,734,082 | 5,163,780 | 80,107,190 | 104,576 |
| `sqlite` | head, `zl` | 5.060 | 22,763,406 | 5,204,466 | 80,055,745 | 105,877 |

Default lanes (`scripts/wall.sh 15`, `link-foreign --time` wall time, `results/wall-all.txt`; 15 rounds):

| Input | base `none` | head `none` | base `zl` | head `zl` |
| --- | ---: | ---: | ---: | ---: |
| `self` | 4.649 ms, 8 lanes | 4.640 ms, 8 lanes | 7.026 ms, 6 lanes | 7.046 ms, 6 lanes |
| `sqlite` | 1.437 ms, 3 lanes | 1.424 ms, 3 lanes | 3.662 ms, 2 lanes | 3.638 ms, 2 lanes |

The one `--time` run per arm at a link hold's end measured one-lane `zl` at 17.326 → 17.072 ms on `self` and
4.873 → 4.796 ms on `sqlite`. The links are neutral-to-slightly-faster within the arm spread; the under-4K decoder
class is 6.8–15.6% faster and total decoder cycles fall 0.12–0.90%.

## `test-inflate`

The head executable's `test-inflate` on the 9700X: `204 of gzip's streams, 21843 cuts, 65529 changed bytes (2542
accepted, all giving the input back)`, `inflate: 88875 checks, 0 failures` (`results/test-head.log`). The 48 new
checks are valid gzip streams at 3,583, 3,584 and 3,585 output bytes for each input kind at level 6: threshold - 1
exercises the symbol fast loop, threshold and threshold + 1 the step table, with short and long output sizes refused.

## Files

- `scripts/`: `prep.sh` (inputs and census build), `mkvariants.sh`, `ab.sh`, `classes.sh`, `table.sh`, `build-base.sh`,
  `build-head.sh`, `linkargs.sh`, `link.sh`, `links.sh`, `wall.sh`, `gate.sh`, `hold.sh`, `stream_sizes.py`, `census.c`.
- `results/`: `inputs.sha256`, `versions.txt`, `stream_sizes.txt`, `build-*`, `prep.log`, `test-head.log`,
  `sweep-*` (2 turns, 5 rounds, step-only threshold sweep including `old`), `sym-*` (3 turns, 11 rounds, full sweep
  with the symbol fast loop), `sym2-*` (5 turns, 15 rounds, refined thresholds), `final-*` (5 turns, 15 rounds,
  base against head), `link-*`, `wall-all.txt`, and the logs (`*.log`).
