# Wavefront Opt: unroll known-trip-count loops in `always_inline` bodies (`buster#6293`)

- **Issue:** https://github.com/buster14a/buster/issues/6293 (part of https://github.com/buster14a/buster/issues/6090)
- **PR:** https://github.com/buster14a/buster/pull/6465
- **Base commit (`buster` `main`):** `a254a9287a9ee4e8e907176024ed826fffa6877a`
- **Head commit (`agy/inline-unroll-6293`):** `c6c2631f0eba27b159a2ad283630d507805fee20`
- **Head tree SHA:** `1c7b189acf01343aabf79487b9f39dbf6d950bd2`
- **Host:** `benchpress` — AMD Ryzen 7 9700X 8-Core Processor, Linux x86-64, pinned Clang 23.1.4, `exclusive.sh` lock
- **Date:** 2026-12-25

## Summary

Specializes reducible loops with known trip counts inside `always_inline` bodies during `wf_inl_look_ahead` under strict per-loop budgets (at most 16 iterations — bottom-tested `do-while` capped at 16 header visits, top-tested loops allowing a 17th header visit only if it exits immediately — 128 kept rows, 512 raw rows enforced on every state visit across all enclosing loops including terminating final iterations, and 1,024 extra states; collapsing back to a single merged header on an unknown exit branch or budget limit), with cross-block SSA and multi-predecessor `PHI2` variable promotion and reverse post-order copy-out.

Hot-path specialization keeps non-unrolling calls on the 1-state-per-block fast path with zero jumps to `.text.wf_cold_end`: `wf_inl_look_ahead_unroll`, `wf_inl_open_spec`, `wf_inl_take_spec`, and specialized copy-out live in `.text.wf_cold_end` at full `-O3`, keeping `.text.wf_opt_b1` at 23,524 / 24,576 B (0 `vzeroupper`) and `wf_inl_open` (`14,411 B`, −201 B vs `main`) and `wf_inl_take` (with `wf_inl_end_block` and `wf_inl_write_homes_core` inlined) contiguous.

## 1. Compile-time 1% gate: 8-placement `wf_bench --sweep` (`buster-wf-opt -O2`)

Run ID `f5a21bc4ee9e8a4d` ([`sweep/manifest`](sweep/manifest), [`sweep/machine`](sweep/machine), [`sweep/table.md`](sweep/table.md), [`sweep/run.log`](sweep/run.log), 49 raw files in `sweep/raw/` including the 8-copy recheck of `lnk` at `p2640`). Qualifies exact pushed commit `c6c2631f0` over `a254a9287`. After-itself medians in the order `main`, `head`, `head`, `main`, 4 fresh copies per build, 25 rounds:

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3` | 1.0017 | 0.9987 | 1.0002 | 1.0043 | 0.9963 | 1.0038 | 1.0039 | 0.9983 | **1.0009** | 1.0043 | 0.9990 | 0.76% |
| `shell` | 1.0005 | 1.0015 | 1.0013 | 1.0012 | 0.9976 | 1.0026 | 0.9994 | 1.0006 | **1.0006** | 1.0026 | 0.9999 | 0.61% |
| `lua33` | 1.0015 | 0.9949 | 0.9971 | 0.9976 | 0.9935 | 0.9999 | 0.9981 | 0.9957 | **0.9973** | 1.0015 | 0.9996 | 0.67% |
| `raddbg` | 1.0048 | 1.0007 | 0.9987 | 1.0039 | 0.9997 | 1.0021 | 0.9997 | 1.0033 | **1.0016** | 1.0048 | 1.0006 | 0.67% |
| `radbin` | 1.0065 | 1.0047 | 0.9972 | 1.0070 | 1.0026 | 1.0038 | 0.9991 | 1.0044 | **1.0032** | 1.0070 | 1.0004 | 0.58% |
| `lnk` | 1.0089 | 1.0058 | 1.0031 | 1.0092 | 1.0036 | 1.0093 (first 1.0102) | 1.0031 | 1.0057 | **1.0061** | 1.0093 | 1.0002 | 0.68% |

8-copy recheck (`lnk` at `p2640`): ratio **`1.0093`**, `main again` `1.0005`, `main copies' spread` `0.28%`.

**Result:** PASS (`wf_bench --sweep report` exit 0) — all 48 placement × corpus cells pass the 1% gate (slowest placement: `1.0093`).

Driver binary SHA-256s (from [`sweep/manifest`](sweep/manifest)):
- `base/p0/buster-wf-cc`: `755c9f80b50e5d96c22c013e774437798f1a928a0985e1d4b00db8fd28004165`
- `head/p0/buster-wf-cc`: `44cc3c344fd2167e4ef33c067276693f22769ad5be3658fabb8f8f93fbaa5c1f`

## 2. Target runtime benchmark (`tests/wavefront/opt_bench/inline_sort.c`, 8 matched placements)

Full 8-placement table in [`inline_sort/table.md`](inline_sort/table.md) (16 raw files in `inline_sort/raw/`, `p0..p3696` via 64-byte-aligned `.text` padding object linked before `inline_sort.o`, 2 fresh copies × 15 reps, after-itself medians; all arms verified identical checksums `u64=593a354f6b41f2e6`, `rec24=e17d6dacc75f552a`).

Object and `.text` bit-identity verified directly against `sweep` `base/p0` (`a254a9287`) and `head/p0` (`c6c2631f0`) and x86-64-v3 host build:
- `inline_sort_base.o`: `WHOLE_IDENTICAL`, `TEXT_IDENTICAL` — `sha256(obj)=0979ffc665a5723124d21a2e5aaae46aec87dedf6fa2bd102215a65103ee2574`, `sha256(.text)=c069dc2eed25a489cf3192161ea04cb052a9a79480a463f969662e84efd1a139`
- `inline_sort_head.o`: `WHOLE_IDENTICAL`, `TEXT_IDENTICAL` — `sha256(obj)=46fdb04e0654611b9e7fc413235047a641e2667241cbb0766bcf8b4876a4f9f4`, `sha256(.text)=5d40a2a8e439029d2a4e5d330fc914bacad1d1e787968a856d4c8d7921803d10`

| function / workload | `base` | `head` (`c6c2631f0`) | `clang -O2` | `head / base` | `head / clang` |
| --- | ---: | ---: | ---: | ---: | ---: |
| `sort_rec` `.text` size | 3,682 B | **1,351 B** | 907 B | **−63.3%** (−2,331 B) | 1.49× |
| `sort_u64` `.text` size | 635 B | **635 B** | 526 B | **0.0%** (bit-identical) | 1.21× |
| `sort_rec24` 8-pad mean (med, range) | 70.371 ms | **64.748 ms** | 53.330 ms | **0.9202× (−8.0%)** (med 0.9188×, 0.8986×..0.9483×, faster on 8/8 pads) | **1.2141×** |
| `sort_u64` 8-pad mean (med, range) | 48.370 ms | **48.459 ms** | 41.517 ms | **1.0019×** (med 1.0001×, 0.9966×..1.0139×, 4 faster / 4 slower) | **1.1675×** |

## 3. Changed real-corpus runtime benchmark (`XXH3` from `raddebugger`, 8 matched placements)

Every real-corpus function whose `.text` changed across `sqlite3`, `shell`, `lua`, `raddbg`, `radbin`, and `lnk` is an `XXH3` function (`raddebugger/src/third_party/xxHash/xxhash.h`, where `XXH3_accumulate_512_sse2` and `XXH3_scrambleAcc_sse2` are `always_inline` 8-iteration loops). Full 8-placement table in [`xxh3/table.md`](xxh3/table.md) (harness [`xxh3/xxh3_bench.c`](xxh3/xxh3_bench.c), 32 raw files in `xxh3/raw/`, `p0..p3696`, 2 copies × 15 reps, after-itself medians; all arms verified identical 64-bit and 128-bit digests).

`.text` bit-identity verified directly against `sweep` `base/p0` (`a254a9287`) and `head/p0` (`c6c2631f0`):
- `xxh3_base.o`: `TEXT_IDENTICAL` — `sha256(.text)=3e097bdb1bc04a4958e3ff6774aaa2d2cf7d398f2a2d6b4cf3a549976d0f3ccd`
- `xxh3_head.o`: `TEXT_IDENTICAL` — `sha256(.text)=0b93430aab7369850823ec8d96af96aa415f110dcbd05d49ce01990b4591c945`

| `XXH3` workload (8-pad mean) | `base` (ms) | `head` (ms) | `clang -O2` (ms) | `head / base` (med, range) | `head / clang` |
| --- | ---: | ---: | ---: | ---: | ---: |
| `xxh3_hash64_64k` (64 KiB × 2,000) | 27.075 | **23.571** | 11.399 | **0.8867× (−11.3%)** (med 0.9190×, 0.7100×..0.9972×, 8/8 faster) | 2.0678× |
| `xxh3_hash64_4k` (4 KiB × 40,000) | 38.795 | **36.018** | 12.582 | **0.9308× (−6.9%)** (med 0.9489×, 0.8545×..0.9752×, 8/8 faster) | 2.8626× |
| `xxh3_hash128_64k` (64 KiB × 2,000) | 30.798 | **24.351** | 11.386 | **0.7951× (−20.5%)** (med 0.8104×, 0.7011×..0.8543×, 8/8 faster) | 2.1386× |
| `xxh3_stream64_4k` (4 KiB × 40,000) | 43.364 | **36.358** | 11.800 | **0.8403× (−16.0%)** (med 0.8365×, 0.7902×..0.8884×, 8/8 faster) | 3.0812× |

Unrolling removes the inner 8-iteration loop branch/layout sensitivity as well: `head` stays flat across all 8 placements (`23.55–23.60 ms` on `hash64_64k`, `24.34–24.37 ms` on `hash128_64k`), whereas `base` swung `23.61–33.18 ms` and `28.49–34.73 ms` depending on placement.

## 4. Corpus `.text` sizes (`-O2`, exact `a254a9287` vs `c6c2631f0`)

| corpus | `base` `.text` | `head` `.text` | delta | changed functions |
| --- | ---: | ---: | ---: | --- |
| `inline_sort` | 5,191 B | 2,855 B | **−2,336 B (−45.00%)** | 1 (`sort_rec`: 3,682 → 1,351 B) |
| `sqlite3` | 947,749 B | 947,749 B | **+0 B (+0.00%)** | 0 (bit-identical) |
| `shell` | 258,107 B | 258,107 B | **+0 B (+0.00%)** | 0 (bit-identical) |
| `lua` (32 library TUs) | 221,505 B | 221,505 B | **+0 B (+0.00%)** | 0 (bit-identical) |
| `raddbg` | 3,520,033 B | 3,522,225 B | **+2,192 B (+0.06%)** | 3 (`XXH3_hashLong_128b_default` +369 B, `128b_withSeed` +843 B, `64b_withSeed` +980 B) |
| `radbin` | 639,401 B | 640,377 B | **+976 B (+0.15%)** | 1 (`XXH3_hashLong_64b_withSeed`: 2,053 → 3,033 B) |
| `lnk` | 1,385,835 B | 1,390,091 B | **+4,256 B (+0.31%)** | 8 (`XXH3_hashLong_{128b_withSecret,128b_withSeed,64b_default,64b_withSeed}`, `XXH_INLINE_XXH3_{128bits_digest,64bits_digest,64bits_update,64bits_withSecret}`) |

## 5. Correctness, gates, sanitizers, and v3 host parity (exact `c6c2631f0`)

- **Full `wf_gates` (`znver5`, 14/14 gates PASS on exact `c6c2631f0`):**
  - [`gates/wf_gates_opt_san.log`](gates/wf_gates_opt_san.log): `build`, `opt` (23.76 s), `san` (51.38 s — ASan + UBSan + LSan across all unit tests, corpora, arena reuse `#6142`, poisoned 1-element table growth `#6396`).
  - [`gates/wf_gates_corpora_cxx.log`](gates/wf_gates_corpora_cxx.log): `build` (B1 hot `.text.wf_opt_b1`: 23,524 / 24,576 B, 0 `vzeroupper`), `self` (52/52 `inline_sizes.c` exact pairs across `-O1`..`-O3` + 2 planted failures caught; `inline_blocks.c` full bytewise copy oracle over all lengths and all 256 `(dst, src)` alignments plus strict-limit controls across 246 builds), `tile`, `ctest` (220/220), `sqlite`, `lua`, `musl` (1,336/1,336), `rad` (5/5 + 8/8), `skip`, `objcheck` (1,834 objects), `cxx`.
  - [`gates/wf_gates_calls.log`](gates/wf_gates_calls.log): `build`, `calls` (base 1,500 + v3 600 + v4 600 signatures, 0 unexpected).
- **Host (`x86-64-v3`) parity & GitHub CI on `c6c2631f0`:** `Other hosts / Linux x86-64 AVX2 (v3-1 & v3-2)`, `Wavefront gates`, `Tests on Ubuntu 26.04`, `Clang Static Analyzer`, `Integration qualification`, `Coverage record`, `Measurement storage policy`, and `Reuse evidence` all PASS; local `v3` driver emits bit-identical `inline_sort.o` (`46fdb04e0654...`) and passes `inline_blocks.c` and all 52 pairs of `inline_sizes.c` across `-O1..-O3`.
- **Static checks:** `single_return check` (0 failures), `style check tools/ci/style-allowed.txt` (0 failures, 0 lowerable), `guide-size check` (`docs/commands/wavefront-inlining.md`: 11,963 / 60,000 B).
