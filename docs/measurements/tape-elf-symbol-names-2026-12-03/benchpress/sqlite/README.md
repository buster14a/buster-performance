# SQLite amalgamation, each sample writing the same persistent object

Benchpress ran Buster revisions `1f3e40a0dd37e261a7a8f462b1d966a86c11af8d` and `cfdea2cbc9a2749d0a658f5423dbc92098e4c3e4` under its shared per-run 9700X lock. A byte-identical reflinked copy of the base was the third build. [Compiler PR](https://github.com/buster14a/buster/pull/4039)

| Build | Median elapsed (ms) | Elapsed range (ms) | Median user + system (ms) | Median user cycles | Median user instructions |
| --- | ---: | ---: | ---: | ---: | ---: |
| Base | 13.961 | 13.779–14.150 | 13.734 | 66,825,476.0 | 156,968,804.5 |
| Head | 13.846 | 13.774–14.186 | 13.639 | 66,482,994.5 | 156,850,118.0 |
| Control | 13.821 | 11.817–14.012 | 13.675 | 66,630,718.5 | 156,968,875.0 |

Successive invocations wrote the same existing object pathname in the frozen working directory. Every output object had the same SHA-256 across all three binaries.

## Method

Linux 6.18.50-2-lts, AMD Ryzen 7 9700X, CPU 2, amd-pstate-epp performance governor, Linux perf 7.2.9-1, Clang 23.1.4 (LLVM `7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`). Both builds used `BUSTER_HOST_ARCH=znver5 ./build.sh --config Release --jobs 8`. Each timed process ran through `~/buster-fast-bench/exclusive.sh` with a bounded timeout and `taskset -c 2 perf stat`. One warmup per build preceded six rounds. The order was BHC, HCB, CBH, BCH, HBC, CHB, with B for base, H for head and C for the copy. The table excludes warmups. Output hashes were collected after timing. All outputs were on the host’s normal compressed Btrfs home filesystem.

The complete commands, measured counters and elapsed/user/system times are in `perf.txt`. `samples.tsv` includes all 21 observations, output digests and starting and ending one-minute load. `host-load.txt` contains the lock’s busy-process notices and both process snapshots for every timed command.

## SHA-256

| Artifact | SHA-256 |
| --- | --- |
| Base compiler | `e36a5c0f4f63f20388d03fba93e3cfb64ef138a89f1c04190073d7bc1802e0f9` |
| Candidate compiler | `bea56ef3abad2ec7d4a7b3bce4c7d2d8711628f7c3bcf2fb4b765c98cf96e637` |
| Base compiler copy | `e36a5c0f4f63f20388d03fba93e3cfb64ef138a89f1c04190073d7bc1802e0f9` |
| Workload | `0a409f1633283fa31a9126b11fbfd64a1991c5d30defad07e5745d4667f5e23d` |
| Pinned predefines | `a39036d8215977b5a205f7fd3c4e7dfe6576b58eaa76a7bb0b0e214a164e8d33` |

---
Agent session: 6b10a339-cc48-83eb-b530-cc5ac6960050 (Codex thread ID, no share URL is exposed)
Model: OpenAI / GPT-6
