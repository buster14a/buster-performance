# Tier 1 local-copy pairing and corpus compile cost

The comparison isolates [Buster PR #3635](https://github.com/buster14a/buster/pull/3635) between its parent `8e4d32879e17b7d9548cad54257a2f8461328366` and head `7d40f6ec05f6cd24744a0d58c136155f8c2c466b`. Both are Release `BUSTER_HOST_ARCH=znver5` builds. The project Ryzen 7 9700X ran each compile under its exclusive lock, pinned to CPU 2.

| Workload and metric | Parent median | PR median | Median paired change |
| --- | ---: | ---: | ---: |
| SQLite user cycles, millions | 3,282.478 | 3,283.860 | -0.053% |
| SQLite retired instructions, millions | 7,549.063 | 7,557.134 | +0.107% |
| SQLite CPU time, ms | 641.660 | 646.220 | +1.787% |
| SQLite elapsed time, ms | 748.572 | 733.417 | +1.009% |
| Lua user cycles, millions | 1,078.642 | 1,082.496 | +0.313% |
| Lua retired instructions, millions | 2,310.435 | 2,311.613 | +0.051% |
| Lua CPU time, ms | 244.010 | 247.110 | +1.459% |
| Lua elapsed time, ms | 255.193 | 257.768 | +1.224% |

Counters and process CPU time use nine alternating pairs after one warm-up pair. Elapsed time uses five separate alternating pairs after one warm-up pair, timed with a monotonic clock inside the lock. The ratios are the median of matched per-round ratios. Timing includes one compiler invocation for SQLite and 34 successive compiler invocations for Lua.

GNU `size` reports 1,603,045 → 1,603,077 bytes in its SQLite text column (+32 bytes, including read-only data). The executable ELF `.text` section is 1,438,056 → 1,438,088 bytes. For Lua the GNU `size` text total is 351,640 bytes and the ELF `.text` total is 299,413 bytes on each revision. All 34 Lua object files are byte-identical across revisions. The raw file also lists both SQLite object hashes.

The SQLite input is the frozen 3.53.2 amalgamation, SHA-256 `0a409f1633283fa31a9126b11fbfd64a1991c5d30defad07e5745d4667f5e23d`. SQLite used strict Tier 1 with the four speedtest feature macros. Lua 5.4.8 uses archive SHA-256 `4f18ddae154e793e46eeab727c59ef1c0c0c2b744e7b94219710d76f530629ae`. Both compilers used the ordinary Tier 1 pipeline for every Lua source. On the parent the strict driver refused `luaD_rawrunprotected` in `ldo.c`. The capture scripts list all flags. Round zero is excluded throughout.

To reproduce the counters, stage the parent and head compilers as `base` and `head` and the Lua tarball as `buster-tier-lua-5.4.8.tar.gz`. Run the SQLite part of `buster-issue-2818.sh`, then `buster-2818-lua.sh` for the full Lua set. Run `buster-2818-clock.sh` with `clock-run.py` beside it for the independent elapsed-time comparison. The scripts refer to the project host's corpus and lock.

The earlier single-layout native copy-kernel campaign includes the freshly built local and cold-memory controls on both targets. [Kernel results](https://github.com/buster14a/buster-performance/tree/9799f023d1467831095141b0fb5ab3ed4f8d199d/docs/measurements/local-copy-pairs-pr3635-2026-11-26)
