# SQLite amalgamation, new output file for every sample

Benchpress ran Buster revisions `a86d7d8aaef9a7c14763f084865cd48491c21cd7` and `a6d46ffdd476122ab13f50d6fa43cf20028fa316` under its shared per-run 9700X lock. A byte-identical reflinked copy of the base was the third build. [Compiler PR](https://github.com/buster14a/buster/pull/4041)

| Build | Median elapsed (ms) | Elapsed range (ms) | Median user + system (ms) | Median user cycles | Median user instructions |
| --- | ---: | ---: | ---: | ---: | ---: |
| Base | 16.052 | 15.862–16.445 | 15.746 | 74,812,277.0 | 173,890,348.0 |
| Head | 15.786 | 15.695–15.878 | 15.516 | 74,156,236.0 | 173,967,571.0 |
| Control | 15.845 | 15.803–15.963 | 15.581 | 74,505,429.5 | 173,890,406.0 |

Before each timed command the collector unlinked its own prior output, so every sample created its object from scratch. All base and control objects had one digest and all candidate objects had a second digest. The enclosing receipt gives the independent decoded-row, section and executable comparisons.

## Method

Linux 6.18.50-2-lts, AMD Ryzen 7 9700X, CPU 2, amd-pstate-epp performance governor, Linux perf 7.2.9-1, Clang 23.1.4 (LLVM `7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`). Both builds used `BUSTER_HOST_ARCH=znver5 ./build.sh --config Release --jobs 8`. Each timed process ran through `~/buster-fast-bench/exclusive.sh` with a bounded timeout and `taskset -c 2 perf stat`. One warmup per build preceded six rounds. The order was BHC, HCB, CBH, BCH, HBC, CHB, with B for base, H for head and C for the copy. The table excludes warmups. Output hashes were collected after timing. All outputs were on the host’s normal compressed Btrfs home filesystem.

The complete commands, measured counters and elapsed/user/system times are in `perf.txt`. `samples.tsv` includes all 21 observations, output digests and starting and ending one-minute load. `host-load.txt` contains the lock’s busy-process notices and both process snapshots for every timed command.

## SHA-256

| Artifact | SHA-256 |
| --- | --- |
| Base compiler | `31f55d604c3e4d08676ea6762df1b522c2406285a3430edd922f23b268e43aee` |
| Candidate compiler | `2b2769e519f8ae5073917a976f672d94afb4755604d99177184445f82f6baaf4` |
| Base compiler copy | `31f55d604c3e4d08676ea6762df1b522c2406285a3430edd922f23b268e43aee` |
| Workload | `0a409f1633283fa31a9126b11fbfd64a1991c5d30defad07e5745d4667f5e23d` |
| Pinned predefines | `a39036d8215977b5a205f7fd3c4e7dfe6576b58eaa76a7bb0b0e214a164e8d33` |

---
Agent session: 6b10a339-cc48-83eb-b530-cc5ac6960050 (Codex thread ID, no share URL is exposed)
Model: OpenAI / GPT-6
