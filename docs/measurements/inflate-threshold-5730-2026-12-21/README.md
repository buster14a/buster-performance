# `inflate.c`'s short-stream step-table threshold ([buster#5730](https://github.com/buster14a/buster/issues/5730)), Ryzen 7 9700X, 21 December 2026

The threshold slice of #5705's step-table follow-up (#5730): the step table costs about 11,000 cycles to build per
dynamic block, so short streams and blocks paid more for it than its fast loop saved. Main's `inflate.c` after
[buster#5729](https://github.com/buster14a/buster/pull/5729) built the table whenever the stream had 1,024 or more
output bytes left, and decoded blocks without the table in the careful loop, losing main's symbol-at-a-time fast loop.
This record measures the threshold and the return of that fast loop for blocks that build no steps, on valid
zlib-compressed debug sections.

Base is main `6929515dc457669039e04b570f79136a865a4154` (`./build.sh --config Release`, executable SHA-256
`868556a854851bffc6ffddff14a27756b66ad3d0681c1db6eb23b1ce57874426`); head is `735b20c342572495be4567f49df8ecd84fe0b791`
(same tree and toolchain, executable SHA-256 `b279a9dd2a92213af58f9d872ed518e754a7aba3fce8edeba4e85ba68453d8ce`).
The change raises `BUSTER_INFLATE_STEP_FROM` from 1,024 to 3,584 (the lowest under-4K total in the threshold sweep
below) and runs the pre-step-table symbol fast loop for blocks without steps, keeping the step loop for blocks with
steps and the careful loop for both blocks' rest. `scripts/build-base.sh` and `scripts/build-head.sh` build the two
executables; `results/build-*.txt`, `results/build-*.log` and `results/versions.txt` hold the hashes, logs and tools.

Both measurement arms are built in the same tree at `6929515dc`, the PR's merge base when the record was made. GitHub's
PR base later moved to `9d04bfa19` and then `acaf6bd23` (#5803, #5804); `git diff 6929515dc..acaf6bd23` touches only
wavefront files (`docs/commands/wavefront.md`, `c_wavefront*.c`, `tests/wavefront/driver/check.sh`, `wf_driver.c`) and
leaves `inflate.c`, `inflate_test.c`, `foreign_debug.c` and `main.c` unchanged, so the two arms and the `self`/`tools`
inputs all come from `6929515dc` while the PR base is newer.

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
| `sqlite/zl` | base | 1,193 | 4.62 | 18.88 | 13.6 | 0.044 | 16,898,179 |
| `sqlite/zl` | head | 1,194 | 4.62 | 18.85 | 13.6 | 0.044 | 16,885,985 |
| `sqlite/gcc-gz` | base | 1,773 | 3.10 | 13.46 | 13.0 | 0.069 | 15,579,419 |
| `sqlite/gcc-gz` | head | 1,776 | 3.09 | 13.45 | 12.9 | 0.069 | 15,545,751 |
| `self/zl` | base | 1,211 | 4.56 | 19.07 | 13.3 | 0.050 | 53,535,763 |
| `self/zl` | head | 1,216 | 4.55 | 19.03 | 13.3 | 0.050 | 53,354,167 |
| `tools/zl` | base | 1,114 | 4.97 | 20.23 | 14.2 | 0.050 | 161,495,010 |
| `tools/zl` | head | 1,121 | 4.94 | 20.11 | 14.1 | 0.052 | 160,314,830 |

Total decoder cycles over the four groups: 247,508,371 -> 246,100,733 (-0.57%). Under-4K class
(`scripts/classes.sh final base head`, `results/final-*`):

| Group | Streams | Out bytes | Base cycles | Head cycles | Delta | Base cycles/byte | Head cycles/byte | Base cycles/stream | Head cycles/stream |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite/zl` | 4 | 5,626 | 106,296 | 98,633 | -7.2% | 18.89 | 17.53 | 26,574 | 24,658 |
| `sqlite/gcc-gz` | 5 | 4,071 | 95,274 | 94,731 | -0.6% | 23.40 | 23.27 | 19,055 | 18,946 |
| `self/zl` | 23 | 47,099 | 762,043 | 643,862 | -15.5% | 16.18 | 13.67 | 33,132 | 27,994 |
| `tools/zl` | 377 | 573,019 | 11,049,331 | 9,881,083 | -10.6% | 19.28 | 17.24 | 29,309 | 26,210 |

The `builds+steps` row (a block's three code builds and its step table) is unchanged, as expected: `self/zl`
7,247,458 -> 7,229,964 cycles (23,531 -> 23,474 a dynamic block, -0.2% noise), `sqlite/gcc-gz` 1,936,927 -> 1,928,007,
`sqlite/zl` 2,100,984 -> 2,098,828 and `tools/zl` 27,694,838 -> 27,690,960 (23,195 -> 23,192; the step-build code is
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
| `self` | base, `none` | 8.010 | 29,914,971 | 14,329,265 | 65,443,215 | 226,748 |
| `self` | head, `none` | 7.960 | 29,917,543 | 14,142,719 | 65,443,182 | 226,996 |
| `self` | base, `zl` | 17.520 | 82,496,655 | 14,646,341 | 288,966,482 | 428,065 |
| `self` | head, `zl` | 17.500 | 82,514,065 | 14,562,094 | 288,686,054 | 431,664 |
| `sqlite` | base, `none` | 2.020 | 6,042,260 | 5,116,240 | 11,093,490 | 47,752 |
| `sqlite` | head, `none` | 2.040 | 6,048,535 | 5,190,915 | 11,092,551 | 47,860 |
| `sqlite` | base, `zl` | 5.040 | 22,724,995 | 5,184,263 | 80,107,192 | 104,633 |
| `sqlite` | head, `zl` | 5.050 | 22,734,487 | 5,157,485 | 80,056,699 | 105,530 |

Default lanes (`scripts/wall.sh 15`, `link-foreign --time` wall time, `results/wall-all.txt`; 15 rounds):

| Input | base `none` | head `none` | base `zl` | head `zl` |
| --- | ---: | ---: | ---: | ---: |
| `self` | 4.694 ms, 8 lanes | 4.628 ms, 8 lanes | 7.133 ms, 6 lanes | 7.055 ms, 6 lanes |
| `sqlite` | 1.439 ms, 3 lanes | 1.453 ms, 3 lanes | 3.669 ms, 2 lanes | 3.645 ms, 2 lanes |

The one `--time` run per arm at a link hold's end measured one-lane `zl` at 17.366 -> 17.143 ms on `self` and
4.867 -> 4.855 ms on `sqlite`. The links are neutral-to-slightly-faster within the arm spread; the under-4K decoder
class is 0.6-15.5% faster and total decoder cycles fall 0.07-0.73%.

## `test-inflate`

The head executable's `test-inflate` on the 9700X: `195 of gzip's streams, 21843 cuts, 65529 changed bytes (2542
accepted, all giving the input back)`, `inflate: 88842 checks, 0 failures` (`results/test-head.log`). The 15 new checks
are three valid gzip streams of DWARF's strings at 3,583, 3,584 and 3,585 output bytes (level 6), each asserted to be
a single dynamic block (`BFINAL` set, `BTYPE` = 2) with at least 64 bytes of DEFLATE data (565, 549 and 561 bytes) and
an output size over the fast loops' 276-byte room: 3,583 takes the symbol fast loop, 3,584 and 3,585 build and take
the step table, and outputs a byte short or long are refused.

## Files

- `scripts/`: `prep.sh` (inputs and census build), `mkvariants.sh`, `ab.sh`, `classes.sh`, `table.sh`, `build-base.sh`,
  `build-head.sh`, `linkargs.sh`, `link.sh`, `links.sh`, `wall.sh`, `gate.sh`, `final2.sh`, `hold.sh`, `stream_sizes.py`, `census.c`.
- `results/`: `inputs.sha256`, `versions.txt`, `stream_sizes.txt`, `build-*`, `prep.log`, `test-head.log`,
  `sweep-*` (2 turns, 5 rounds, step-only threshold sweep including `old`), `sym-*` (3 turns, 11 rounds, full sweep
  with the symbol fast loop), `sym2-*` (5 turns, 15 rounds, refined thresholds), `final-*` (5 turns, 15 rounds,
  base against head at `735b20c3`), `link-*`, `wall-all.txt`, and the logs (`*.log`).
