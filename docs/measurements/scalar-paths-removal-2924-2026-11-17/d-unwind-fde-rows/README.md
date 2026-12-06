# Producer unwind row encoding for buster#3454

The candidate packs CFI opcodes, registers, and LEB operands before the bounded
write. It uses one ordered CFA row interpreter with distinct compiled sizing
and emitting modes. Extended advances and record padding use bounded stores.
The patch covers the general FDE row-program fallback used by Tier 1 probe
frames. The comparison base is `3866c56df05054e3baeeaccda147d3391453923c`.

## Exact source and binaries

The exact candidate is `ee3f1a84d260edd09b75d9280eed33e36fd5288f`. [Candidate patch](production.patch)

| Material | SHA-256 |
| --- | --- |
| `production.patch` | `dff3d6fa14db3c3e9a5811ad7091723bb26d572e4c0210996e08502c19541108` |
| Ryzen 9700X Release baseline compiler | `edfd074d949ef5db62348d2a97123c7edda73960deb260a89a45a6b54676779a` |
| Ryzen 9700X Release candidate compiler | `04d622e33a77b49c1ab96ebeb4682c1835d1da0c617ccde7af9e4edff359a637` |

The full native build used pinned Clang 23.1.4, CMake 4.4.3, and Ninja 1.13.2
with `BUSTER_HOST_ARCH=znver5`. `qualification/records/build.log` records the
build and binary hashes. `qualification/stage-integrity.log` records the
verified source archive, patch, baseline, and fixture inputs. The tested
compiler's unwind translation unit matched the production worktree byte for
byte.

## Paired producer benchmarks

Each exact extraction checks output bytes, exact size, and output sentinels
across 16 fixtures before timing. The benchmark rotates baseline, candidate,
and an independent measurement of the same baseline function through the
same call site. Three blocks change placement and operation order. The two
holds use the native Ryzen 9700X, fixed CPU 2, the shared benchpress lock, and
before/after process and load snapshots.

| Grid | Case medians at parity | Individual blocks at parity | Mode/mix median change | A/A case median range |
| --- | ---: | ---: | ---: | ---: |
| Sparse | 168/168 | 504/504 | −54.00% to −10.99% | −0.25% to +0.10% |
| Dense | 912/912 | 2,736/2,736 | −54.11% to −12.89% | −0.62% to +1.87% |

The closest individual dense result improved by 0.51%. Sizing at three common
counts that missed in an early Cloud sweep improved 12.885% (55 rows),
12.935% (58 rows), and 12.967% (68 rows) on benchpress. The respective
same-binary controls were 0%, +0.033%, and −0.013%. The 912 cases cover every
count from 0 to 96 and 17 larger checkpoints up to 256, in four row mixes and
both modes. Each directory contains the complete native CSV, sample hold logs,
source, and binary integrity receipts.

To rebuild an extraction in its directory with the logged Clang, use
`clang -static -O3 -march=znver5 -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Werror measure.c -o measure`.
`run-matched.sh` runs the host's shared lock command and verifies the receipts.
`python3 summarize.py native.csv` computes the reported medians and lists all
misses. `source-check/prepare.sh` reproduces the exact extraction from a
worktree containing the patch and the baseline commit. In that directory,
`clang -O1 -g -march=znver5 -funsigned-char -fsanitize=address,undefined -fno-omit-frame-pointer verify.c -o verify && ./verify`
replays 100,000 deterministic byte, size, and sentinel comparisons.

## Integrated coverage

The exact Cloud Release passed `test-unwind --cross-check` with 7,621 analyzer
checks and 150 debugger stops across three fixtures. It passed
`test-emitted-code --cross-check` with 57,774 checks, 1,536 Tier 1 frames,
64 probe loops without a frame pointer, and 73 debugger stops in a probe
frame. GNU readelf decoded the same CFA transitions from byte-identical Tier 1
probe objects. The Cloud VM lacked the hardware cycles event required for
that host's optional perf sampling check.

## Commit and queued follow-ups

The exact tested patch is the signed-off commit
`ee3f1a84d260edd09b75d9280eed33e36fd5288f`. It is based on
`3866c56df05054e3baeeaccda147d3391453923c`. `commit-receipt.txt` records the
parent, patch hash, source hash, and sign-off. The committed diff matches the
native build's `production.patch` byte for byte.

The full native Release build completed. The native debugger and perf replay,
native emitted-code replay, Tier 1 probe object byte/CFI comparison, and
complete Tier 1 timings for the 128-probe and ordinary compiler-corpus
workloads are queued follow-ups. The timings use independently measured
base-again and head-again controls on the Ryzen 9700X. The completed native
per-size measurements and Cloud debugger checks are recorded above.

The optional full native debugger replays, probe compilation, and whole Tier 1 timings were queued when this record was published. The per-size Benchpress sweeps and the exact native Release build completed.

The extracted unwind sources retain their original license and copyright notice, Copyright (c) 2026 David Gonzalez Martin, Apache-2.0 WITH LLVM-exception. [Source license](https://github.com/buster14a/buster/blob/3866c56df05054e3baeeaccda147d3391453923c/LICENSE)
