# Wavefront `#5272` (Phase 1) + `#5273` (Ideas 1 & 2): 9700X Gates, Parity, 3-Placement Paired A/B, and Perf Profile

Measurement record for implementing `buster14a/buster#5272` (Phase 1: Sub-parts 1 & 3 — word-level `is_macro_bits` overlap check + `bs->min_id <= sid_hwm` and contiguous-run AVX-512 bulk macro replay) and `buster14a/buster#5273` (Ideas 1 & 2 — baked `must_not_be_macro` bitmask and baked `k0`/`k2` presence-only bitmask + compact `k1` tail on both `seg >= 1` and `seg == 0`) together (Part of `#4961`).

## Provenance

- **Host:** `benchpress` (AMD Ryzen 7 9700X, Linux `6.18.50-2-lts`, `cpu2_gov=performance`, `cpu10_online=0` (no SMT sibling), `perf_paranoid=-1`, `perf 7.2.9-1`)
- **Compiler:** pinned Clang `23.1.4` (`7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`), `-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror`
- **Base commit:** `39565dab4e7ad6aeedde81eedf2b4eaaf259dc3d` (`origin/main`)
- **Candidate commit:** `52ce73417754d0568f6014a3730681bee1af3472` (`wf-5272-5273-hdr-bitmask-replay`)
- **Locking & hygiene:** Every build, gate, parity check, paired benchmark, and `perf` run held `~/buster-fast-bench/exclusive.sh` per command; all `.meta` receipts record `0.0%` competing CPU during measurements.
- **Script:** `scripts/run_5272_5273_benchpress.sh`

## Policy, Gates, and Byte-Identity Parity

- **Policy checks (`raw/policy_checks.txt`):**
  - `single_return check`: `0 functions break the rule`
  - `style self-test`: `18 of 18 samples pass`
  - `style check tools/ci/style-allowed.txt`: `0 failures, 0 entries the allowlist could lower`
  - `dco audit` (non-shallow clone): `1 signed, 0 missing, 0 trailer findings`
- **`build.sh` & call graph (`raw/build_sh_release.txt`, `raw/check_call_graph.txt`):**
  - `./build.sh --config Release`: PASS
  - `./build.sh check-call-graph --config Release`: `10 translation units, 6153 functions, 37205 calls between them, 0 cycles, 14 allowed, 0 split variables`
- **Wavefront gates (`raw/gate_*.txt`, `raw/preamble_san_check.txt`):**
  - All `9/9` `wf_gates` PASS (`build`, `self`, `tile`, `ctest`, `sqlite`, `lua`, `musl`, `rad`, `san`), including `-MD` depfiles, `Lua` 33u x 3 orders, and `musl` 1,336u.
  - Standalone `BUSTER_WF_CHECK_LABELS=1 tests/wavefront/preamble/check.sh` under `buster-wf-san` (ASan + UBSan): PASS (`preamble fixtures: 0 of 33`, `batch macro isolation fixtures: 0 of 8`, `hdr5272/5273 bitmask replay/validation fixtures: 0 of 45 comparisons differ from alone`).
- **SHA-256 `.o` byte-identity (`raw/{base,cand}_objects.sha256`, `raw/{base,cand}_shuf_objects.sha256`):**
  - Given order across all 7 canonical corpora (`sqlite3`, `shell`, `Lua 33`, `musl 1,336`, `radbin`, `lnk`, `raddbg`): **`1,374 / 1,374`** exact SHA-256 matches.
  - Shuffled batch order (`Lua 33` seed `527201`, `musl 1,336` seed `527301`): **`1,369 / 1,369`** exact matches both vs `base` shuffled AND vs `base` given order.
- **Symbol & disassembly audit (`raw/nm_u_*.txt`, `raw/nm_placements.txt`, `raw/disasm_cand_*.txt`):**
  - `nm -u` diff vs `base`: empty (identical 15 libc imports).
  - Hot-FE sub-page offsets (`wf_lex_tile` `0xcc0`/`0x340`, `wf_intern_tile` `0x000`/`0x262`, `wf_lex_tile_core` `0x280`/`0xf4f`): identical across all 6 placement binaries (`base` and `cand`).
  - Code size reductions on Clang 23.1.4 `-march=znver5`: `wf_hdr_seg_ok_cold` `0xac1` (2,753 B) -> `0x2f1` (753 B, **3.66x smaller**); `wf_hdr_try_match_cold` `0x1017` (4,119 B) -> `0x6e4` (1,764 B, **2.34x smaller**); `wf_hdr_replay_seg_cold` `0x3c11` (15,377 B) -> `0x36e4` (14,052 B, **-1,325 B**). Zero `vpgather`/`vpscatter` instructions.

## 3-Placement Paired Cold A/B (`wf_bench --cpu 2 --reps 21 --pair`)

`WF_PAD_BYTES={0, 1040, 2096}`; ratios are `cand / base` (`< 1.0000` is faster). Full data in `summary/ab_paired_summary.tsv` and `raw/pair_*.{txt,raw,meta}`.

| Corpus | `p0` base/cand ms (`self`) | `p1040` base/cand ms (`self`) | `p2096` base/cand ms (`self`) | `med3` after-itself | `med3` after-other | `med3` delta |
| --- | --- | --- | --- | --- | --- | --- |
| `musl` (1,336u) | `25.338 / 24.968` (`0.9854x`) | `25.514 / 25.058` (`0.9821x`) | `25.259 / 25.101` (`0.9937x`) | **`0.9854x` (-1.46%)** | **`0.9855x` (-1.45%)** | **`-0.280 ms`** |
| `lua` (33u) | `7.826 / 7.793` (`0.9958x`) | `7.890 / 7.819` (`0.9910x`) | `7.806 / 7.849` (`1.0056x`) | **`0.9958x` (-0.42%)** | **`0.9970x` (-0.30%)** | `-0.007 ms` |
| `sqlite3` (1u) | `8.368 / 8.339` (`0.9965x`) | `8.343 / 8.342` (`0.9999x`) | `8.316 / 8.365` (`1.0059x`) | `0.9999x` | `1.0016x` | `-0.001 ms` |
| `shell` (1u) | `3.160 / 3.161` (`1.0004x`) | `3.164 / 3.158` (`0.9980x`) | `3.269 / 3.288` (`1.0057x`) | `1.0004x` | `1.0006x` | `-0.003 ms` |
| `radbin` (1u) | `8.970 / 8.983` (`1.0014x`) | `8.986 / 8.948` (`0.9958x`) | `8.957 / 8.983` (`1.0029x`) | `1.0014x` | `0.9990x` | `+0.013 ms` |
| `lnk` (1u) | `11.520 / 11.524` (`1.0004x`) | `11.523 / 11.486` (`0.9967x`) | `11.489 / 11.513` (`1.0021x`) | `1.0004x` | `0.9978x` | `-0.007 ms` |
| `raddbg` (1u) | `34.127 / 34.078` (`0.9986x`) | `34.147 / 34.004` (`0.9958x`) | `34.027 / 34.170` (`1.0042x`) | `0.9986x` | `0.9989x` | `-0.049 ms` |

## Non-Multiplexed `perf stat -j -r 5` (`100.00%` Running Share on Every Event)

Full data in `summary/perf_stat_summary.tsv` and `raw/stat{1,2}_*.json`.

| Corpus | `cycles:u` delta | `instructions:u` delta | `branches:u` delta | `branch-misses:u` delta | `L1D-load-misses:u` delta | `L2 DC miss (0x0864)` delta | `L1I-load-misses:u` delta |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `musl` (1,336u) | **`-1,581,446` (-1.41%)** | **`-6,458,902` (-2.11%)** | **`-449,631` (-0.95%)** | `-3,263` (-0.32%) | **`-94,074` (-1.17%)** | `+44,536` (+4.38%) | **`-69,360` (-4.96%)** |
| `lua` (33u) | **`-245,854` (-0.62%)** | **`-1,139,892` (-1.20%)** | **`-120,138` (-0.76%)** | `-2,852` (-0.55%) | **`-11,021` (-1.09%)** | `+1,389` (+0.58%) | `+9,880` (+2.77%) |
| `sqlite3` (1u) | `-311,672` (-0.73%) | `-954` (-0.00%) | `-159` (-0.00%) | `-3,385` (-0.53%) | n/a | n/a | n/a |

## Uninstrumented `perf record -e cycles:u -c 100000` (`PERF_RECORD_THROTTLE == 0`)

Self cycles scaled by `perf stat` `cycles:u` (`2x` loop on `musl`, `10x` loop on `lua`, `throttle = 0` on all 4 captures). Full data in `summary/perf_record_summary.tsv` and `raw/report_cycles_self_*.txt`.

| Corpus & Function | Base `%` (samples) | Base self cyc | Cand `%` (samples) | Cand self cyc | Delta self cyc |
| --- | --- | --- | --- | --- | --- |
| `musl` `wf_hdr_replay_seg_cold` | `4.83%` (118) | `5.42 M` | `3.90%` (94) | `4.32 M` | **`-1.11 M` (-20.4%)** |
| `musl` `wf_hdr_seg_ok_cold` | `1.68%` (41) | `1.89 M` | `0.70%` (17) | `0.78 M` | **`-1.11 M` (-58.7%)** |
| `musl` `wf_hdr_try_match_cold` | `0.82%` (20) | `0.92 M` | `0.83%` (20) | `0.92 M` | `0.00 M` |
| `musl` `wf_hdr_bake_mac_seg_cold` | `0.00%` (0) | `0.00 M` | `0.21%` (5) | `0.23 M` | `+0.23 M` |
| `musl` `wf_hdr_bake_val_seg_cold` | `0.00%` (0) | `0.00 M` | `0.21%` (5) | `0.23 M` | `+0.23 M` |
| **`musl` total target hdr funcs** | — | **`8.23 M`** | — | **`6.48 M`** | **`-1.75 M` (-21.3%)** |
| `lua` `wf_hdr_replay_seg_cold` | `3.76%` (153) | `1.48 M` | `3.89%` (158) | `1.52 M` | `+0.04 M` |
| `lua` `wf_hdr_seg_ok_cold` | `1.18%` (48) | `0.46 M` | `0.71%` (29) | `0.28 M` | **`-0.19 M` (-40.0%)** |
| `lua` `wf_hdr_try_match_cold` | `1.18%` (48) | `0.46 M` | `1.11%` (45) | `0.43 M` | `-0.03 M` |
| `lua` `wf_hdr_bake_mac_seg_cold` | `0.34%` (14) | `0.13 M` | `0.30%` (12) | `0.12 M` | `-0.02 M` |
| `lua` `wf_hdr_bake_val_seg_cold` | `0.00%` (0) | `0.00 M` | `0.42%` (17) | `0.16 M` | `+0.16 M` |
| **`lua` total target hdr funcs** | — | **`2.54 M`** | — | **`2.51 M`** | **`-0.03 M`** |

## Single-TU `--perf-stages 5` Controls (`raw/stages_*.txt`)

- `sqlite3`: `SUM_STAGES` instructions `97.451M -> 97.463M`, `PP` stage `5.004M` cycles (`10.151M` insns), L1I misses `-9.25K` (`289.82K -> 280.57K`).
- `raddbg`: `uninstrumented_ref` instructions identical (`480.950M -> 480.950M`), `SUM_STAGES` cycles `148.463M -> 147.738M` (`-0.49%`), `PP` L1I misses `-32.30K` (`146.73K -> 114.43K`).

## Files

- `summary/ab_paired_summary.tsv` — 3-placement paired cold A/B summary across all 7 corpora.
- `summary/perf_stat_summary.tsv` — non-multiplexed `perf stat -j -r 5` counter deltas (`100.00%` running share).
- `summary/perf_record_summary.tsv` — `perf record` self-cycle breakdown for header validation/bake/replay functions.
- `scripts/run_5272_5273_benchpress.sh` — self-contained verification and benchmark driver.
- `raw/` — provenance, policy & DCO audit, all 9 `wf_gates` + ASan/UBSan preamble check, `build.sh` + `check-call-graph`, `1,374`-object + `1,369`-shuffled SHA-256 lists, binary SHA-256s, placement `nm` tables, `nm -u` lists, disassembly, all 21 `wf_bench --pair` `.txt`/`.raw`/`.meta` receipts, `perf stat` JSONs, `perf record` throttle/capture/reports, and `--perf-stages` dumps.
