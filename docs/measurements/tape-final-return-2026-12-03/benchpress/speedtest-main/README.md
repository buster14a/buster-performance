# SQLite speedtest1 main, in-memory, size 8 with result verification

Benchpress ran Buster revisions `50c0f5d51cd5c22535594a9b3a982c9a6ec6df01` and `7b1b7298c67f72b6abcaf2f31ea3fe54a66e7587` under its shared per-run 9700X lock. A byte-identical reflinked copy of the base was the third build. [Compiler PR](https://github.com/buster14a/buster/pull/4034)

| Build | Median elapsed (ms) | Elapsed range (ms) | Median user + system (ms) | Median user cycles | Median user instructions |
| --- | ---: | ---: | ---: | ---: | ---: |
| Base | 121.132 | 118.945–121.593 | 121.276 | 665,478,963.5 | 1,672,793,059.5 |
| Head | 121.511 | 121.120–122.968 | 121.388 | 665,616,008.5 | 1,672,793,052.0 |
| Control | 121.337 | 121.023–122.622 | 121.198 | 664,956,962.0 | 1,672,793,046.5 |

Both executables were linked with the same Clang -O2 speedtest1 driver object. The PR changes the Buster-generated SQLite library. Every run printed the same speedtest1 verification hash.

## Method

Linux 6.18.50-2-lts, AMD Ryzen 7 9700X, CPU 2, amd-pstate-epp performance governor, Linux perf 7.2.9-1, Clang 23.1.4 (LLVM `7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`). Both builds used `BUSTER_HOST_ARCH=znver5 ./build.sh --config Release --jobs 8`. Each timed process ran through `~/buster-fast-bench/exclusive.sh` with a bounded timeout and `taskset -c 2 perf stat`. One warmup per build preceded six rounds. The order was BHC, HCB, CBH, BCH, HBC, CHB, with B for base, H for head and C for the copy. The table excludes warmups. The driver used an in-memory SQLite database. The verification line was collected from each process after timing.

The complete commands, measured counters and elapsed/user/system times are in `perf.txt`. `samples.tsv` includes all 21 observations, output digests and starting and ending one-minute load. `host-load.txt` contains the lock’s busy-process notices and both process snapshots for every timed command.

## SHA-256

| Artifact | SHA-256 |
| --- | --- |
| Base compiler | `84371884708ec63bbd486d6683c9d58cf176ff25773a1124fcca936941dbcd93` |
| Candidate compiler | `3d8ff1194da2da1d69700bb409a57209217d38abe7ecf0a841fd235993a25793` |
| Base compiler copy | `84371884708ec63bbd486d6683c9d58cf176ff25773a1124fcca936941dbcd93` |
| Workload | `b5eaf4bbcbb320fd8eb3f3e6c4cd5f51a64dd0cd70efe969634d1785e3419675` |
| Pinned predefines | `a39036d8215977b5a205f7fd3c4e7dfe6576b58eaa76a7bb0b0e214a164e8d33` |
| SQLite amalgamation | `0a409f1633283fa31a9126b11fbfd64a1991c5d30defad07e5745d4667f5e23d` |
| Common speedtest1 driver object | `ed5a1787c710790e884e3d69c07e9cda236ee8084cb7b437a189196f74a70192` |
| Base SQLite object | `abfde1f82aaa4acd43fdde7bb7f64bc458266f2b7f484713d31ace7fb95f434b` |
| Candidate SQLite object | `aa4616d2e7e444f247a9de4bd5a81eab55dadc93ba84f7327a6e3a78b102d3a9` |
| Base executable | `2ec292cf80fba437db5e4aafe7c459c26ed8c69e1a8df50088938766b0c2103b` |
| Candidate executable | `ba763f3820dd7f526d6316dfa315dada5d7522ee8e2e7d3846109c782ec85615` |
| Base executable copy | `2ec292cf80fba437db5e4aafe7c459c26ed8c69e1a8df50088938766b0c2103b` |

---
Agent session: 6b10a339-cc48-83eb-b530-cc5ac6960050 (Codex thread ID, no share URL is exposed)
Model: OpenAI / GPT-6
