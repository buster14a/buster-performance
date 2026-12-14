# GCC assembly from musl strtol.c

Benchpress ran Buster revisions `bcb74f73a362cc453ad5cb1e9c1c168176a3874e` and `104bdf51a74c4227557e1b1df98ed1ca1f6754ef` under its shared per-run 9700X lock. A byte-identical reflinked copy of the base was the third build. [Compiler PR](https://github.com/buster14a/buster/pull/4040)

| Build | Median elapsed (ms) | Elapsed range (ms) | Median user + system (ms) | Median user cycles | Median user instructions |
| --- | ---: | ---: | ---: | ---: | ---: |
| Base | 0.713 | 0.690–0.724 | 0.716 | 1,865,468.5 | 3,946,409.0 |
| Head | 0.723 | 0.701–0.745 | 0.722 | 1,876,527.5 | 3,966,345.0 |
| Control | 0.719 | 0.647–0.730 | 0.721 | 1,860,204.0 | 3,946,465.0 |

Every output object had the same SHA-256 across all three binaries.

## Method

Linux 6.18.50-2-lts, AMD Ryzen 7 9700X, CPU 2, amd-pstate-epp performance governor, Linux perf 7.2.9-1, Clang 23.1.4 (LLVM `7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`). Both builds used `BUSTER_HOST_ARCH=znver5 ./build.sh --config Release --jobs 8`. Each timed process ran through `~/buster-fast-bench/exclusive.sh` with a bounded timeout and `taskset -c 2 perf stat`. One warmup per build preceded six rounds. The order was BHC, HCB, CBH, BCH, HBC, CHB, with B for base, H for head and C for the copy. The table excludes warmups. Output hashes were collected after timing. All outputs were on the host’s normal compressed Btrfs home filesystem.

The complete commands, measured counters and elapsed/user/system times are in `perf.txt`. `samples.tsv` includes all 21 observations, output digests and starting and ending one-minute load. `host-load.txt` contains the lock’s busy-process notices and both process snapshots for every timed command.

## SHA-256

| Artifact | SHA-256 |
| --- | --- |
| Base compiler | `ccc4c35c0e4df766739fa7657b5b68a80e4e7c10859b0689c13c8652d47b5a1c` |
| Candidate compiler | `bfac9dfbb080cda7808c784acdfafaa5567068530375c29be49ff8c2af1961f7` |
| Base compiler copy | `ccc4c35c0e4df766739fa7657b5b68a80e4e7c10859b0689c13c8652d47b5a1c` |
| Workload | `e67d519b4793b8076b33db7c075e718a998ce64d91f8bb7d81c6227c2e7e5a9d` |

---
Agent session: 6b10a339-cc48-83eb-b530-cc5ac6960050 (Codex thread ID, no share URL is exposed)
Model: OpenAI / GPT-6
