# Encoder & Relaxation Budget Investigation (#5993) — Antigravity Blind Candidate

Raw measurement evidence, dynamic instruction/traffic censuses, byte-identity receipts, and scripts for the isolated blind-competition candidate branch `agy/5993-enc-relax-budget` in `buster14a/buster`.

## Revisions & Environment

- **Pinned Base**: `1c4e6c05de1031a2c9f0b822fff075fa416a6d90` (`buster14a/buster` `main`)
- **Candidate Branch**: `agy/5993-enc-relax-budget`
- **Measured Code Commit**: `57d65860e8ff60470234f6ba17396d16c257f278` (report commit `c72f81cf085be19a45bea243969d7c7adb911d63`)
- **Host (NOT 9700X / Benchpress)**: Intel Xeon Platinum 8581C (Emerald Rapids, 4 vCPU, 2.10 GHz nominal TSC, AVX-512 full Zen 5 feature set, 48 KiB L1D / 32 KiB L1I / 2 MiB L2 per core), Ubuntu 24.04 Linux x86-64
- **Toolchain & Flags**: `clang 23.1.4`, `-O3 -march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5 -fwrapv -funsigned-char -fno-strict-aliasing -fno-stack-protector`

## Contents

- `report.md`: Self-contained engineering report (root-cause decomposition of `#5993`, 6-architecture exploration, measured host results, bottom-up Zen 5 silicon arithmetic, correctness receipts, and reproduction commands).
- `bb_prof_and_replay_part1.txt`: Exact 1-pass `-O3` basic-block dynamic instruction, load/store, memory-traffic, `RspRef`, `vpgatherdd`, and external-call census (`scripts/bb_prof.py`) across `sqlite3.wfej`, `shell.wfej`, and `lua32.wfej`, plus pinned stream replay timings (`func-reuse`, `func-init`, `func-arena-sim`, warm and cold).
- `authoritative_57d65860.txt`: Production Release `.text` size census (`nm --print-size`), standalone `src/buster/tools/dev/enc_replay.c` 5-workload warm+cold comparison (`func-arena-sim` vs `adapt-slab`, plus kernel-only `func-reuse`), and strictly interleaved fresh-process cold `buster-opt -O2` shootout (`sqlite3.c` 25 rounds, `shell.c` 25 rounds, Lua 5.4.8 all 34 units 7 rounds, with `fn#0` THP isolation and `ru_minflt`).
- `adaptive_vs_fixed_vs_base.txt`: 3-way `Base` vs `Fix1024` vs `Adapt (128..1024)` minor page fault (`ru_minflt`) and cold-timing comparison demonstrating why lazy Adaptive `B2Slab` eliminates the `+5..6` minor page fault tax on small units (`lzio.c`, `lmem.c`, Lua 34-unit total `-23.6%` med / `-34.5%` min).
- `byte_identity_receipts.tsv`: Exact SHA-256 receipts for **1,621 / 1,621** byte-identical ELF objects (`sqlite3.c` x2, `shell.c`, `34/34` Lua 5.4.8, `220/220` `c-testsuite`, `1,364/1,364` musl libc x86-64) plus SHA-256 hashes and CRC32Cs of the four omitted binary `WFEJ0001` streams.
- `scripts/`: Exact C headers (`wfej.h`, `wfej_capture.h`, `wf_stage_timer.h`) and Python drivers (`bb_prof.py`, `run_part1_prof_replay.py`, `run_final_57d65860.py`) used to collect all numbers.

## Headline Summary

- **Correctness**: 1,621 / 1,621 translation units 100% byte-identical vs `1c4e6c05` (Release + ASan/UBSan); `wf_opt_enc_test --self-test` (Release + ASan/UBSan), `wf_opt_b2_test --exec`, `single_return`, `style`, and `inventory` all pass with 0 violations.
- **Eliminated work (`sqlite3.wfej` / `lua32.wfej`)**: `memcpy@PLT` `-100%` (`1,667 -> 0` / `741 -> 0`), 64-uop `vpgatherdd` `-54.0%` / `-71.9%`, dynamic write traffic `-17.2%` / `-23.4%`, `RspRef` `-13.1%` / `-13.9%`, `b2.arena` encoder churn `-86.7%` / `-94.9%`, total `wf_opt_enc_*` `.text` `-13.4%` (`21,254 -> 18,399 B`).
- **Standalone replay (`enc_replay`, prod-equiv `func-arena-sim -> adapt-slab`)**: warm `-6.7%` SQLite / `-8.3%` Shell / `-14.1%` Lua32; cold `-18.5%` SQLite / `-23.3%` Shell / `-26.5%` Lua32 / `-28.6%` `lvm`.
- **Real cold `buster-opt -O2`**: `sqlite3.c` `EncTot` `-4.2%` (`Init+fn1..N` `-5.9%`, `EncInit` `-95.7%`); `shell.c` `Init+fn1..N` `-6.0%` (`EncInit` `-90.3%`, `minflt` `905 -> 904`); Lua 5.4.8 (34 units) `EncTot` **`-23.6%`** (`Init+fn1..N` **`-34.9%`**, `7/7` wins).
- **Zen 5 qualification**: Deferred to the owner's single 9700X selection experiment; no Benchpress runs were executed.
