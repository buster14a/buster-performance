# Producer unwind row encoding for buster#3454

The candidate packs CFI opcodes, registers, and LEB operands before the bounded
write. It uses one ordered CFA row interpreter with distinct compiled sizing
and emitting modes. Extended advances and record padding use bounded stores.
The patch covers the general FDE row-program fallback used by Tier 1 probe
frames. The comparison base is `3866c56df05054e3baeeaccda147d3391453923c`.

## Exact source and binaries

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

## Signed commit and complete native qualification

The exact tested patch is the signed-off commit
`ee3f1a84d260edd09b75d9280eed33e36fd5288f`. It is based on
`3866c56df05054e3baeeaccda147d3391453923c`. `commit-receipt.txt` records the
parent, patch hash, source hash, and sign-off. The committed diff matches the
native build's `production.patch` byte for byte.

All five separate native checks completed after the exact Release build.
`test-unwind --cross-check` passed 7,621 analyzer checks, all three GDB
consumers, and all three perf call-graph consumers.
`test-emitted-code --cross-check` passed 57,774 checks, including 73 GDB
stops in the Tier 1 probe frame. A Tier 1 compile with a 64 KiB stack probe
produced identical ELF object bytes, `.eh_frame` bytes, and GNU readelf frame
output. The `.eh_frame` SHA-256 was
`15c21f73e3b10f548dc64a69013f1816f237ab6956861d063afcf759b27ad3b6`.

The complete native `--tier1 -g -O2 -fomit-frame-pointer
-fstack-clash-protection -c` timing exercised a file with 128 probe frames
and an ordinary eight-FDE corpus. Both builds emitted identical objects.
Each timing ran 33 measured processes per label. Both the base and head used
independent same-binary labels to measure placement variation. Pooled
candidate medians against pooled baseline medians were as follows.

| Workload | Wall | User cycles | Instructions |
| --- | ---: | ---: | ---: |
| 128 probe frames | −0.247% | +0.166% | −0.118% |
| Ordinary compiler corpus | −0.535% | −0.309% | +0.003% |

Probe user cycles varied +0.225% between the baseline labels and −0.163%
between the candidate labels. The pooled +0.166% cycle shift was within the
matched-control variation. Ordinary wall medians for the baseline labels
differed by −0.569%. `qualification/records/` contains each locked command's
raw runs and pass status alongside the GNU readelf decoder outputs and the
aggregate `qualification/timing-summary.log`.

To reproduce the integrated run, extract `git archive --prefix=tree/
3866c56df05054e3baeeaccda147d3391453923c` into `qualification/`, apply
`production.patch` in `tree/`, and place the checksum-verified native
baseline executable at `qualification/compiler-base`. Run
`bash qualify-full.sh` from `qualification/` on benchpress. It invokes each
native build, test, or comparison through its own shared lock hold. Run
`python3 summarize-timing.py records/compile-probe.log records/compile-corpus.log`
there to regenerate the complete timing summary.

The extracted unwind sources retain their original license and copyright notice, Copyright (c) 2026 David Gonzalez Martin, Apache-2.0 WITH LLVM-exception. [Source license](https://github.com/buster14a/buster/blob/3866c56df05054e3baeeaccda147d3391453923c/LICENSE)
