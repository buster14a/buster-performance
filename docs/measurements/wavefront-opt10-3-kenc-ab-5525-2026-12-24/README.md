# Wavefront Opt-10.3 (#5525): K-Enc (Arm 3) Integration, Coupled Relaxation + Zen 5 Alignment, and Wide-Encoder Deletion — 9700X A/B Record

Companion record to the three-arm Bake-Off B4 (`Opt-10.2`) record in [`../wavefront-opt10-b4-bakeoff-5525-2026-12-24/`](../wavefront-opt10-b4-bakeoff-5525-2026-12-24/).

## Configuration & Provenance

- **Issue:** [buster14a/buster#5525](https://github.com/buster14a/buster/issues/5525) (Opt-10.3)
- **Host:** `benchpress` — AMD Ryzen 7 9700X 8-Core Processor (Zen 5), pinned to CPU 2 (SMT sibling offline), all holds under `exclusive.sh`
- **Compiler:** Pinned CI Clang 23.1.4 (`efdd1dbd089b...`), Zen 5 host flags (`BUSTER_HOST_ARCH=znver5`, never `-march=znver5`)
- **Revisions:**
  - Base (`origin/main`): `12ccc1079642f85d799730f3b30eb884a431c912`
  - Head (`antigravity/5525-b4-encoder`): `95fbe4e6a12ec63428e359b1284640c0edabf460`
- **Hardware counter discipline:** Strictly 4 hardware events per `perf stat` pass (`cycles:u,instructions:u,branches:u,branch-misses:u`); **`0` multiplexed rows** (`min_pct >= 99.9%` across every row in `ab_kenc_isolated.tsv` and `ab_runtime.tsv`).

## 1. End-to-End Compile-Time 1% Gate (`wf_bench --sweep`, `buster-wf-opt -O2`)

`buster-wf-opt -O2`, head `95fbe4e6a` over its base `12ccc1079` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `11ac5c336270061f`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9900 | 0.9886 | 0.9853 | 0.9907 | 0.9850 | 0.9826 | 0.9808 | 0.9883 | **0.9864** | 0.9907 | 1.0016 | 0.54% |
| shell | 0.9391 | 0.9396 | 0.9352 | 0.9402 | 0.9344 | 0.9344 | 0.9297 | 0.9383 | **0.9363** | 0.9402 | 1.0045 | 1.08% |

**Within the 1% gate: the slowest placement reads `0.9907`** (every single cell across all 8 placements × 2 corpora is faster than `origin/main`).

### Bottom-Up Zen 5 Silicon Accounting (`p0`, cold single-process `buster-wf-opt -O2`)

| Corpus | Arm | `cycles:u` | `insns:u` | `bmiss:u` | `cycles:k` | `page-faults` | Wall (ms) |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `shell.c` | base (`12ccc1079`) | 60.28 M | 129.06 M | 830,013 | 9.22 M | 487 | 12.79 |
| `shell.c` | head (`95fbe4e6a`) | 60.45 M | 129.42 M | 842,400 | 5.02 M | 478 | 11.98 |
| `shell.c` | delta | +0.17 M (+0.3%) | +0.36 M (+0.3%) | +12.4k | **-4.20 M (-45.6%)** | **-9** | **-0.81 ms (-6.3%)** |
| `sqlite3.c` | base (`12ccc1079`) | 209.71 M | 422.33 M | 3,059,286 | 12.56 M | 933 | 40.55 |
| `sqlite3.c` | head (`95fbe4e6a`) | 211.46 M | 423.39 M | 3,109,093 | 9.04 M | 927 | 40.15 |
| `sqlite3.c` | delta | +1.75 M (+0.8%) | +1.05 M (+0.25%) | +49.8k | **-3.52 M (-28.0%)** | **-6** | **-0.40 ms (-1.0%)** |

Key design causes:
1. Compact initial `WfOptEncWork` (`BUSTER_WF_OPT_CG_ENC_INIT = 8192` -> `~481 KiB`, fitting inside one 2 MiB THP and Zen 5's `1 MiB` L2) with lazy 4× growth eliminates 6–9 cold 2 MiB THP faults per fresh process (`-3.52 M` to `-4.20 M` kernel cycles).
2. `wf_ke_collect_aligns` is `noinline`, skipped on all acyclic functions (`BUSTER_WF_IR_FN_ACYCLIC`), and reuses B2's precomputed `rpo_num` / `loop_depth` + stack scratch.
3. Scalar ISA gate in `wf_opt_enc_lanes` is guarded by `(k_vex | k_0f3a | op >= WF_MACH_TZCNT)` -> 0.00% taken on baseline x86-64; alignment fast paths in `wf_opt_enc_relax`/`pack`/`places` are zero-overhead when `align_pad_bytes == 0`; `wf_opt_enc_align_le` is branchless `cmov`; `label_off` is skipped when `emit.table_count == 0`.

## 2. `-O0` `wf_cc.o` Byte-for-Byte Identity (`o0_identity.txt`)

- `base` (`12ccc1079`) SHA-256: `49c97f07a255ee7f195ec516147d731adba41feab2d94161721a4448e4748dd8`
- `head` (`95fbe4e6a`) SHA-256: `49c97f07a255ee7f195ec516147d731adba41feab2d94161721a4448e4748dd8`
- Result: **`+0 B` byte-for-byte identical** (`.text` `0x01662f`, `.text.wf_hot_enc` at `0x063000`, size `0x000c6d`).

## 3. Isolated K-Enc A/B (`ab_kenc_isolated.tsv`, `0` multiplexed rows)

Paired 5-round difference (`iters_hi - iters_lo`) on CPU 2 (`wf_opt_enc_test`):

| Workload | Ops | Arm | `cycles:u` / iter | `cyc/op` | `insns/op` | `bmiss/iter` | `IPC` | Emitted `.text` |
| --- | ---: | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `vectors` (EVEX/VEX) | 60,480 | base | 0.730 M | 12.07 | 32.74 | 701 | 2.71 | 457,603 B |
| `vectors` (EVEX/VEX) | 60,480 | head | **0.687 M (-5.9%)** | **11.36** | **31.62** | **505** | **2.78** | 457,603 B |
| `sqlite3.wfir` (73 jobs) | 170,948 | base | 1.528 M | 8.94 | 31.02 | 1,357 | 3.47 | 647,666 B |
| `sqlite3.wfir` (73 jobs) | 170,948 | head | 1.689 M | 9.88 | 35.28 | **420 (-69%)** | **3.57** | **647,574 B (-92 B)** |
| `raddbg.wfir` (133 jobs) | 543,861 | base | 4.706 M | 8.65 | 27.46 | 8,257 | 3.17 | 2,632,910 B |
| `raddbg.wfir` (133 jobs) | 543,861 | head | 5.108 M | 9.39 | 31.46 | 10,459 | **3.35** | 2,632,910 B |

(Eliminating `w->plain` full-stream blanking/copy sped up mixed EVEX/VEX encoding by `-5.9%`; `#5239` short shift-by-1 / `xchg %rax` forms shrank `sqlite3.wfir` `.text` by `-92 B` and eliminated 1 long branch.)

## 4. Runtime Quality A/B & Emitted `.text` Sizes (`ab_runtime.tsv`, `0` multiplexed rows)

All generated binaries compiled with `buster-wf-opt -O2` (`base` vs `head`), verified byte-identical stdout across every benchmark and Lua test script (`arithmetic`, `calls`, `closures`, `strings`, `tables`), timed interleaved (`base, head, head, base` × 5 rounds = 10 samples/arm) on CPU 2:

| Workload | `base` `cycles:u` (`IPC`, `bmiss`) | `head` `cycles:u` (`IPC`, `bmiss`) | Ratio (`head/base`) | Output check |
| --- | ---: | ---: | ---: | --- |
| Lua 5.4.8 (`sieve 40k × 25`, 33u) | 120.37 M (`6.31`, 131,454) | 119.96 M (`6.33`, 122,722) | **0.9966** (-0.34%, -6.6% bm) | MATCH (5/5 scripts + sieve) |
| `#6228` tight loop (`hot_sum`, 122M iters) | 246.16 M (`4.99`, 33,372) | 246.15 M (`4.99`, 33,372) | **1.0000** (`shrq %r8` -1 B) | MATCH |
| SQLite 3 (`25k rows + join + group`, 1 link order) | 108.77 M (`3.92`, 243,866) | 110.22 M (`3.89`, 250,531) | 1.0134 (single layout) | MATCH |

Emitted `.text` sizes (`buster-wf-opt -O2`, canonical Zen 5 loop alignment + `#5239` short forms):
- `sqlite3.o`: `876,823 B -> 880,663 B` (`+3,840 B`, `+0.44%`)
- `shell.o`: `245,663 B -> 246,415 B` (`+752 B`, `+0.31%`)
- `lua/lvm.o`: `34,600 B -> 34,664 B` (`+64 B`, `+0.18%`); Lua 33u total: `218,708 B -> 219,972 B` (`+1,264 B`, `+0.58%`)
- `loop6228.o`: `327 B -> 327 B` (`+0 B`, loop already inside 64B line so conditional padding emitted 0 NOPs)

## 5. Gate Summary on Final Commit `95fbe4e6a` (9700X)

- `wf_gates --only opt` (`18.79 s`): PASS (`[SELF-TEST K-Enc] PASS`, 252 vector ops × 32 feature sets, 24,025 native B2 functions over 2,573,428 inputs, SQLite/Lua/RAD B1+B2+enc, c-testsuite 220/220).
- `wf_gates --only san` (`27.93 s`): PASS (ASan+UBSan+LSan clean across all suites and corpora).
- `wf_gates --only self,tile,ctest,sqlite,lua,musl,rad,skip,objcheck` (`31.89 s`): PASS (172/172 value fixtures, 1,792 objects / 14,743 `-O2` functions verified by `wf_objcheck`, `0` diffs against `expected.tsv`).
- `./build.sh --config Release` + `check-call-graph`: PASS (`0` cycles, `0` split variables).
- Local `single_return check`: `0` violations; `style check tools/ci/style-allowed.txt`: `0` failures, `0` entries allowlist could lower.

## Files in This Record

- `README.md` — This summary.
- `manifest`, `machine`, `raw/p*-{sqlite3,shell}.raw` — Official `wf_bench --sweep` (`11ac5c336270061f`) manifest and all 16 raw sample files.
- `o0_identity.txt` — SHA-256 and `readelf -S` receipt proving `-O0` `wf_cc.o` byte-for-byte identity (`+0 B`).
- `ab_kenc_isolated.tsv` — Raw 4-event `perf stat` rows for isolated K-Enc A/B (`0` multiplexed rows).
- `ab_runtime.tsv` — Raw 4-event `perf stat` rows for SQLite 3, Lua 5.4.8, and `#6228` runtime quality A/B (`0` multiplexed rows).
