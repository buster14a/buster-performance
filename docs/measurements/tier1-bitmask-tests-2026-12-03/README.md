# Tier 1 constant-mask tests in SQLite and Lua

SQLite 3.53.2's varint decoder uses six continuation-bit tests after the two shortest encodings. Buster formerly copied a register, masked off all but bit 7 and tested the result. It now tests bit 7 in the original byte register. The function shrank from 471 to 422 bytes. [Baseline disassembly](base.asm) · [Changed disassembly](changed.asm)

The baseline is Buster `a86d7d8aaef9a7c14763f084865cd48491c21cd7`. The candidate is its child `3d53eeecc90b725ad70dba1d81f2232bb52920fc`. Both compilers used the Release configuration. Both produced baseline x86-64 code. [Compiler changes](https://github.com/buster14a/buster/compare/a86d7d8aaef9a7c14763f084865cd48491c21cd7...3d53eeecc90b725ad70dba1d81f2232bb52920fc)

## Generated program measurements

Each process ran on CPU 2 of the Ryzen 7 9700X under benchpress's exclusive lock. Buster's `time-runs` interleaved two copies of each build for 11 measured rounds after two warmup rounds. Wall times are the timing tool's reported medians across the 22 observations per build. Each build has one link layout.

| Varint length distribution | Baseline | Changed | Wall time change | Retired instructions change |
| --- | ---: | ---: | ---: | ---: |
| 1–2 bytes | 7.698 ms | 7.727 ms | +0.38% | 0.00% |
| 1–9 bytes | 12.821 ms | 11.968 ms | −6.65% | −12.03% |
| 5–9 bytes | 16.412 ms | 14.781 ms | −9.94% | −13.93% |
| 9 bytes only | 19.974 ms | 17.060 ms | −14.59% | −14.11% |

Each timed sample calls the actual `sqlite3GetVarint` function 8,388,608 times. The harness picks lengths uniformly within the indicated range from a fixed seed and sums the returned values and lengths. The 1–2 byte workload returns before the changed instructions. The independent verification mode separately checks the decoded value and consumed length for 4,096 inputs at each of the nine lengths. Both builds passed all 36,864 inputs and matched all four timed checksums. [Driver](varints.c) · [Raw varint samples](varints-native.log)

SQLite's full `speedtest1 --testset mix1` workload at size 5 used WAL journaling, repreparation, heap allocation and memory shrinking. On the host filesystem, median wall time went from 2,029.113 to 2,059.168 ms (+1.48%). Individual copy comparisons ranged from −1.45% to +3.94%. Median user cycles fell 0.24% and retired instructions fell 1.93%. Baseline, candidate and Clang 23.1.4 produced the same verification hash, `1248168 a7fa3957840af6d608d53fcdd57a125b35385b9d1e813739`. [Raw disk-backed samples](speedtest-native.log)

With the same WAL workload on a private tmpfs database, the median was 145.711 ms before and 145.744 ms after (+0.02%). Individual copy comparisons ranged from −0.21% to +0.21%. Retired instructions fell 1.93%. Reproduce this run by supplying a fresh database path under `/dev/shm` to the same disk-backed command below. [Raw tmpfs samples](speed-memory-native.log)

## Generated code size

| Corpus | Compiled functions | Tier 1 function bytes, baseline → changed | Whole .text bytes, baseline → changed |
| --- | ---: | ---: | ---: |
| SQLite 3.53.2 | 2,668 | 833,240 → 827,742 | 853,336 → 847,944 |
| Lua 5.4.8, 34 units | 1,103 | 189,351 → 187,689 | 197,568 → 195,859 |

The compiler recorded zero fallbacks for SQLite and one for Lua in both builds. The Zen 5 instruction harness measured one retired macro-op and approximately 0.1675 cycles per independent accumulator-immediate test in all three measured widths. [Baseline sizes](sizes-before.tsv) · [Changed sizes](sizes-after.tsv) · [Instruction measurements](zen5.log)

## Reproduction

Build both compiler revisions with `BUSTER_DEBUG_INFO=0 ./build.sh --config Release`. From a clean scratch directory, run the script below with LLVM 23.1.4 on PATH, the two Release compilers, the repository's pinned SQLite amalgamation directory and the pinned upstream `speedtest1.c`. The script verifies the two input hashes, globalizes the private decoder symbol for the standalone driver and links all executables statically. [Build and verification script](build-workloads.sh) · [SQLite speedtest source](https://github.com/sqlite/sqlite/blob/ccc132c5be20ab5c755c97a08d06b1b592fef330/test/speedtest1.c)

```bash
bash "$EVIDENCE/build-workloads.sh" "$BASE_COMPILER" "$CANDIDATE_COMPILER" "$SQLITE" "$SPEEDTEST1"
lock="$HOME/buster-fast-bench/exclusive.sh"
"$lock" taskset -c 2 "$BASE_COMPILER" time-runs --build before ./base --build after ./changed \
    --copies 2 --warmups 2 --runs 11 --list short --list mixed --list long --list nine
"$lock" taskset -c 2 "$BASE_COMPILER" time-runs --build before ./speed-base --build after ./speed-changed \
    --copies 2 --warmups 2 --runs 11 --list --shrink-memory --reprepare --stats --journal wal \
    --size 5 --heap 40000000 64 --testset mix1 bit-test-mix.db
```

Set the lock's owner, title and session or PR link on the benchmark host. For sizes, run each compiler's `measure-tier1-programs --sizes-only --check-code-size=lua` with the same SQLite directory, Lua 5.4.8 sources and LLVM 23.1.4 Clang.
