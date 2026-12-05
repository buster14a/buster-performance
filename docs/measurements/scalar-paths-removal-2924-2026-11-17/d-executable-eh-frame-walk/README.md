# Executable unwind fallback (#3454)

Baseline `3866c56df05054e3baeeaccda147d3391453923c`. Candidate `f1d9f78ee1474b217eb1db972b225cc4c3635e41` applies patch SHA-256 `f2b4806dd588401e4a1f05b08d9820a02bf6fba37e85f00bcd5ac97bd536eb3d`. [Candidate patch](source/production-v4.patch)

| Native Release binary | SHA-256 |
| --- | --- |
| Baseline | `f64e0be30e0b4b294b8980fc1bd74ce760355a7d0c7f986c752ebfbfe7302fdc` |
| Candidate | `2e9d934a576c279eb4d1335b97ebd5dd1369079de42d7bea92b698f4ba2233a2` |

The patched source-file hashes on benchpress match the working tree. [Native hashes](native/full/binaries.sha256)

The ordered record reader tests each FDE's CIE against the validated CIE offsets in one AVX-512 comparison. It also writes both table words together and advances the cursors independently of the range-result dependency. The frame record length gives the next header's offset.

## Native measurements

The isolated comparison uses the 9700X's shared lock, CPU 2, pinned Clang 23.1.4 and `-O3 -march=znver5`. The C definitions are the baseline and candidate record scans extracted from `executable_impl.c`, with the same CIE and fixup helpers and Link member layout. The fixture producer computes the expected FDE count and both table words independently. Each timing uses 16 address placements, seven alternating process-local comparisons and up to about 65,000 FDEs per timing arm. The CSV ratios are candidate over baseline in TSC ticks. Process and load snapshots accompany the native runs.

| Shape | Inputs |
| --- | --- |
| 0 | A single `zR` CIE and one PC32 per FDE, with the walk forced for context |
| 1 | Eight CIEs, subsequent FDEs using all eight |
| 2 | A `zPLR` CIE with personality and LSDA fixups |
| 3 | Interleaved `zR` and `zPLR` CIE groups and FDEs |
| 4 | PC32 FDEs with wide addends |

The selected-size sweep measures 20 counts from 0 to 256 separately for counting and for writing table entries. The dense sweep measures every count from 0 through 256 and the 257, 511, 512, 513, 1,023 and 1,024 boundaries. Native results reported so far are below.

| Experiment | Cases at parity | Slowest ratio | Evidence |
| --- | ---: | ---: | --- |
| Initial candidate, first native sweep | 179/200 | 1.12986 | [CSV](native/v1/run1.csv) |
| Final candidate, first native sweep | 200/200 | 0.99363 | [CSV](native/v4/run1.csv), [lock log](native/v4/run1.log) |
| Final candidate, second native sweep | 200/200 | 0.99362 | [CSV](native/v4/run2.csv), [lock log](native/v4/run2.log) |
| Final candidate, third native sweep | 200/200 | 0.99995 | [CSV](native/v4/run3.csv), [lock log](native/v4/run3.log) |
| Final candidate, first dense sweep | 2,630/2,630 | 0.99662 | [CSV](native/v4dense/run1.csv), [lock log](native/v4dense/run1.log) |
| Final candidate, second dense sweep | 2,622/2,630 | 1.00711 | [CSV](native/v4dense/run2.csv), [lock log](native/v4dense/run2.log) |
| Final candidate, third dense sweep | 2,630/2,630 | 0.99630 | [CSV](native/v4dense/run3.csv), [lock log](native/v4dense/run3.log) |
| Final candidate, median of three dense sweeps | 2,630/2,630 | 0.99662 | [Per-case medians](native/v4dense/summary.csv) |

The initial candidate passed every count-only case. Its worst loss was the 256-FDE entry writer with wide addends. The final candidate saves 33.307% of TSC ticks on that case in its first sweep. Across the three selected grids, the 570 nonempty observations save 4.531% to 49.544%. The largest case median for the 200 selected cells is `0.99362`. Intermediate alternatives were superseded before native timing. [Selected-grid summary](native/v4/summary.csv)

Every nonempty case wins in each dense sweep, with the closest ratio `0.95733`. The eight individual misses in the second dense sweep are zero-FDE inputs, with at most 0.711% or 0.250 TSC ticks of slowdown per call. Each of those cases passes in the other two dense sweeps and the median for each passes. [Scanner assembly](native/v4/scanners.asm)

## Correctness

The pinned Cloud Release compiler completed `test-executable` (75,015 checks), `test-dynamic --cross-check` (85,936), `test-static --cross-check` (2,018), and `test-foreign-corpus --compilers gcc --linkers ld.lld` (110). The executable scanner generated 3,120 atoms. Of those, 502 are accepted only by the noncanonical route. The `.eh_frame` inputs from the GCC C++ corpus carry two CIEs and more relocations than FDEs. GNU readelf counts 22 FDEs and 25 relocations in `corpus_shapes.cpp.o`, then 9 FDEs and 15 relocations in each of `corpus_throw.cpp.o` and its PIC build. Ordinary C objects from that corpus use one CIE and one fixup per FDE.

The exact native Release candidate passed all 75,015 executable checks, including 18,736 scanner checks and 40 unwind-output checks. The native GCC/LLD foreign corpus also passed all 110 checks. [Native executable tests](native/full/test-executable.log) · [Native foreign corpus](native/full/test-corpus.log)

The extracted final scanner agrees with the baseline on 120,000 malformed and valid fixture variations under ASan and UBSan, including the entry values stored before a rejection. The independent fixture rejects a scanner that recognizes only the latest CIE. The protected short-tail fixture faults when the combined record-header load is incorrectly allowed to read eight bytes from the four-byte terminator.

## Complete C++ links

The two GCC objects contain personality and LSDA fixups and hold FDEs referring to multiple CIEs. The baseline and candidate produced byte-identical executables and identical runtime streams in all four comparisons. Each `time-runs` comparison uses three compiler file copies per build and 11 measured rounds per copy. Deltas are candidate against baseline.

| Link | Lanes | Median wall time | Median user cycles | Evidence |
| --- | ---: | ---: | ---: | --- |
| Dynamic PIE | 1 | −0.05% | +0.17% | [Log](native/full/link-dynamic-1.log) |
| Dynamic PIE | 8 | −5.84% | −0.32% | [Log](native/full/link-dynamic-8.log) |
| Static | 1 | −4.95% | −3.90% | [Log](native/full/link-static-1.log) |
| Static | 8 | +0.56% | −0.74% | [Log](native/full/link-static-8.log) |

The two positive medians fall within the corresponding file-copy spreads. Dynamic eight-lane wall time varied from −52.36% to +20.60% across copy comparisons. Its user-cycle median is a steadier comparison.

Two matched repeats interleave `base`, `head`, `base-again`, and `head-again`. Each binary receives three fresh file copies under each label. The pooled column combines the two labels for each binary, 66 observations each. The two A/A columns compare each binary's own labels.

| Disputed metric | Original | Pooled repeat | Base A/A | Head A/A | Evidence |
| --- | ---: | ---: | ---: | ---: | --- |
| Dynamic one-lane user cycles | +0.17% | +0.298% | −0.73% | −1.59% | [Log](native/full/link-control-dynamic-1.log) |
| Static eight-lane wall time | +0.56% | −1.688% | +2.52% | −0.31% | [Log](native/full/link-control-static-8.log) |

The dynamic one-lane relative median changes from +0.94% to −0.64% across the two candidate labels against `base`. Both candidate labels have lower eight-lane static wall medians in the repeat. [Pooled medians](native/full/paired-control-summary.csv)

## Reproduce

Run the C pair on the approved host from `native/`. The wrapper takes the lock separately for the build and each of the three runs.

```bash
bash run-variants.sh v4 v4dense
bash ../source/summarize.sh v4/run{1,2,3}.csv
bash ../source/summarize.sh v4dense/run{1,2,3}.csv
```

For complete Release tests, copy the five shell scripts from `native/` other than `run-variants.sh`, and `production-v4.patch` from `source/`, into a fresh experiment directory. Run the following from that directory with the pinned baseline available in the checkout.

```bash
git -C "$BUSTER_CHECKOUT" archive --prefix=tree/ 3866c56df05054e3baeeaccda147d3391453923c | tar -xf -
EXCLUSIVE_OWNER=Codex-3454 EXCLUSIVE_TITLE='Build Release baseline for unwind validation' \
  EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3454#issuecomment-7447039770 \
  "$HOME/buster-fast-bench/exclusive.sh" timeout -k 10 350 bash build-release.sh base
bash qualify-head.sh
bash qualify-link-control.sh
```

The qualification scripts take one lock per build, suite or comparison. They apply the exact patch, run the native executable and foreign corpus tests, and check program bytes and runtime streams before timing the C++ links. The control script repeats the single-lane dynamic and eight-lane static links with fresh copies under both the original labels and the two `-again` labels.

Run the extracted sanitizer comparison from `native/v4/` with pinned Clang.

```bash
clang -O2 -march=znver5 -fwrapv -funsigned-char -fno-strict-aliasing \
  -fsanitize=address,undefined -fno-sanitize-recover=all -Wall -Werror \
  -o verify verify.c
./verify
```

The extracted scanner and helpers come from buster's `executable_impl.c` and adjacent linker sources at the revisions above. They retain the source files’ license and copyright notice, Copyright (c) 2026 David Gonzalez Martin, Apache-2.0 WITH LLVM-exception. [Source license](https://github.com/buster14a/buster/blob/3866c56df05054e3baeeaccda147d3391453923c/LICENSE)
