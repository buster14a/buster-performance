# COMDAT fixup batching

Baseline `3866c56df05054e3baeeaccda147d3391453923c`. Candidate `c6f4ca412b866c77e50a7b38ab9df9295bb45bcf`. The candidate patch SHA-256 is `fb2c367b725f8ebb26279a324ac579db0c7b7c6fb23c87a0bb1247a577dee9a4`. [Candidate patch](comdat-v9.patch)

The candidate preserves the existing COMDAT join order. It reads target mappings in source order and publishes the fixup prefix preceding the first reference to a discarded local. It copies the prefix's offset, kind and addend columns with AVX-512, remapping the wide addends into the destination side table. [#3453](https://github.com/buster14a/buster/issues/3453)

The runtime importer appends wide addends in fixup order. This applies to both the scalar and vector import implementations, including the case that sorts the relocations before replaying the pass. Snapshot writing copies each original piece's fixup columns unchanged, and the snapshot loader requires the stored compiler identity to match `/proc/self/exe`. [Runtime import](https://github.com/buster14a/buster/blob/3866c56df05054e3baeeaccda147d3391453923c/src/buster/compiler/runtime.c#L2016) · [Vector relocation import](https://github.com/buster14a/buster/blob/3866c56df05054e3baeeaccda147d3391453923c/src/buster/compiler/import.c#L1985) · [Snapshot implementation](https://github.com/buster14a/buster/blob/3866c56df05054e3baeeaccda147d3391453923c/src/buster/compiler/snapshot.c#L20)

## Correctness

- Exact candidate Cloud Release passed all 2,661 `test-bind --cross-check` checks and all 29,573 `test-snapshot` checks. Native Release passed all 2,661 binder cross-checks and all 30,389 snapshot checks.
- The focused `bind_join` fixture passed all 733 cases under Clang 23.1.4 with AddressSanitizer and UndefinedBehaviorSanitizer. It checks every possible discarded-target position at the sampled sizes through 256 fixups, along with valid links.
- The complete static pthread and atexit fixture produced the expected lines `43` and `complete` in Cloud. GDB on the native Release candidate hit the fixup helper through `bind_join_records` during snapshot construction. [Native stack trace](production-v9/complete/reach.log)

## Isolated Ryzen 7 9700X measurements

Each cell contains nine alternating A/B and B/A comparisons from one pinned core under the shared lock. The 90 cells cover 15 fixup counts from 1 to 1,024 and six narrow, wide, mixed and rejected-prefix shapes. Both kernels had to reproduce the expected output columns, counts and diagnostic cutoff for each shape before timing.

The selected v9 candidate met or improved all 90 pinned size and shape medians. Candidate-to-baseline tick ratios ranged from 0.151 to 0.939, with a median of 0.241. The v2 comparison met 84 cells. `native-v9.csv` and `native-v2.csv` contain the paired results. An additional vector path that checks the index sequence and gathers irregular indices met 89 of 90 canonical medians and all 15 artificial reversed-index medians. Its canonical median was 0.272. The production candidate uses the importer’s contiguous side-table layout. [Native arbitrary-index experiment](isolated-v11/runs.csv)

## Complete cold links

The complete program starts and joins a pthread, registers an `atexit` callback, and links a static x86-64 executable. Each invocation uses a fresh snapshot cache, so it reaches the COMDAT join during startup packet construction. GDB confirmed that call chain in the exact native Release candidate. The five A/B and B/A pairs ran on CPU 2, each invocation under the benchpress lock. All ten executables had SHA-256 `33ccecaed280d2e128795baaa60e95927b8cbccde54b85c7ab2472d2c1592610` and the compiler diagnostics agreed. Both exact measured ELF files ran in Cloud and printed `43` then `complete`; their GNU readelf section, segment and relocation outputs matched.

| Pair | Base user cycles | Candidate user cycles | Base user instructions | Candidate user instructions |
| --- | ---: | ---: | ---: | ---: |
| 1 | 29,944,168 | 27,375,075 | 63,940,833 | 63,438,245 |
| 2 | 29,695,412 | 29,431,161 | 63,940,836 | 63,438,232 |
| 3 | 29,869,509 | 37,031,379 | 63,940,835 | 63,441,342 |
| 4 | 31,959,144 | 27,504,883 | 63,942,523 | 63,438,664 |
| 5 | 29,532,398 | 27,871,879 | 63,941,243 | 63,438,819 |

Median paired changes were −5.623% user cycles and −0.786% user instructions. The third candidate sample used 23.98% more cycles and 0.78% fewer instructions than its baseline. All samples and before/after host state are included. [Native counters and output hashes](production-v9/cold-links)

## Reproduction

`measure.c` uses the production binder's kernel extracted into `kernels.inc`. The baseline loop uses the original checked insertion and addend readers. On benchpress, `run-isolated.sh` records the context, compiles with Clang 23.1.4 for `znver5`, and pins the run to CPU 2. Run it from the evidence directory via `exclusive.sh`.

```sh
EXCLUSIVE_OWNER=Codex-3453-COMDAT \
EXCLUSIVE_TITLE='COMDAT fixup join size sweep' \
EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3453 \
~/buster-fast-bench/exclusive.sh timeout -k 5 75 ./run-isolated.sh
```

The exact production run applies `comdat-v9.patch` to the revision in `base-commit.txt`. `build-native.sh` builds that source as Release under the shared lock, and `qualify.sh` takes a separate held run for each native test. `qualify-cold-links.sh` measures full links with fresh cache directories per invocation to include the verified COMDAT route. The recorded native run finished all ten timed links before its two queued runtime replays were canceled. The archived replay outputs come from executing those byte-identical native ELF files in Cloud.

The focused sanitizer run uses the Release driver's shared TLS and arenas, while instrumenting the linker unit and its fixture. From the compiler checkout, set `record` to this evidence directory and run the following with the pinned Clang.

```sh
objcopy --redefine-sym main=buster_main_for_piece_tests \
  build/cmake/native/CMakeFiles/buster_main.dir/Release/src/buster/compiler/main.c.o \
  "$record/main-support.o"
clang -O1 -g1 -march=znver4 -Isrc -fwrapv -funsigned-char \
  -fno-strict-aliasing -fsanitize=address,undefined -ffunction-sections \
  -fdata-sections -Wl,--gc-sections "$record/check-piece.c" \
  "$record/main-support.o" -o "$record/check-piece-sanitized"
ASAN_OPTIONS=detect_leaks=0 timeout 45 "$record/check-piece-sanitized"
```

The extracted binder, link and import sources retain their original license and copyright notice, Copyright (c) 2026 David Gonzalez Martin, Apache-2.0 WITH LLVM-exception. [Source license](https://github.com/buster14a/buster/blob/3866c56df05054e3baeeaccda147d3391453923c/LICENSE)
