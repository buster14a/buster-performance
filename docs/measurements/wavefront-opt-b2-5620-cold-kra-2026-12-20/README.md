# Wavefront Opt-2.3b Cold K-RA Outlining — 9700X Measurement Record (#5620 / PR #5656)

## Host, Toolchain & Methodology

- **Host:** `benchpress` (AMD Ryzen 7 9700X, Zen 5), pinned to `taskset -c 2` (`scaling_governor=performance`), acquired per-workload via `~/buster-fast-bench/exclusive.sh` (settle quiet `< 0.05` busy CPUs; host `ps` + `/proc/loadavg` verified quiet before and after every hold).
- **Toolchain:** Benchpress staged Clang `23.1.4` (`7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`), `-std=c17 -O3 -march=znver5 -fno-strict-aliasing -DNDEBUG`.
- **Commits compared:**
  - `base`: `buster14a/buster@68d9cc9df` (identical wavefront sources to `origin/main` `b5e6e668a`).
  - `cold`: `buster14a/buster@7346a412d` (initial PR #5656 commit — `__attribute__((noinline, cold))` on all outlined helpers).
  - `outline`: `buster14a/buster@fc36a5852` (final PR #5656 commit — splits truly cold `<0.1%`-cycle helpers with `BUSTER_B2_COLD` from rare-by-fn/call-count yet warm-in-cycles helpers using `BUSTER_B2_OUTLINE` / `BUSTER_B2_OUTLINE_PMOST` via `section(".text.unlikely.")` to preserve full `-O3` + 16B loop alignment, plus lean 10-arg `wf_b2_soa_evict_gpr`).
- **Design:** 3 code placements (`0 / 512 / 1024 B` `.text` padding), interleaved round-robin order (`5` rounds steady, `11` rounds single-shot `sqlite3_cold1`).
- **PMU discipline (0% multiplexing):**
  - Core run (`run_wl.py`): 4 events (`cycles:u,instructions:u,branch-misses:u,L1-icache-load-misses:u`) asserting `>= 99.9%` enabled on every invocation (zero multiplexing).
  - Op-Cache run (`run_oc.py`): 2 events (`r02aa:u,r01aa:u`) asserting `>= 99.9%` enabled on every invocation (zero multiplexing).
  - Internal wall time: `wf_opt_b2_test` `CLOCK_MONOTONIC` kernel-loop average (`avg=...ms`, excludes `WFIRBIN1` file load/SoA build).
  - Isolated `K-RA = (all - match) / iters`; pure `All B2 = (all - load) / iters`. Medians are taken per placement, then median across the 3 placements (all 3 per-placement `%` deltas are reported alongside).

## Frozen Inputs & Bit-Identical `WFMOP1` Parity

All three arms (`base`, `cold`, `outline`/`fc36a5852`) passed `wf_opt_b2_test --verify` (`record_certs=false` vs `true` bit-identical) and produced byte-identical `WFMOP1` dumps across every corpus and the `t0 == t1` PHI edge-ordinal self-test:

| Workload | Scope | `WFIRBIN1` SHA-256 | `WFMOP1` SHA-256 (`base == cold == outline`) |
| --- | --- | --- | --- |
| `sqlite3.wfir` | 2,544 fns, 282,115 IR insts, 42,113 BBs | `56697309f3d4a99535aeb73be5b58c5d7437f118078dc6d4f308733ec27f1b5c` | `f9ea9fa2b7ff774ce8d78defd729fea8712d069aea8dcf405b2e63736125c283` |
| `lvm.wfir` | 32 fns, 17,121 IR insts, 1,413 BBs | `a4664e732952c15b76323d20387391beea171a1d680659ad46427c3aad99f1bc` | `b21dff8549d5cb4fbe7b95b0fcd2200b3c70dec986e288c3758acbfb85167867` |
| `raddbg.wfir` | 3,359 fns, 939,445 IR insts, 87,550 BBs (`--no-verify` B1 dump due to pre-existing #5568 `str8_cstring_capped` sig mismatch; full B2 `--verify` PASS) | — | `8ab911a65d8e8aecfaf275f1be65e16ab1dc748da8675aaadebe04232eb4c4af` |
| `--self-test` | 3 synthetic `t0 == t1` PHI edge fns (`ord01`, `ord10`, `68-PHI wide`) | in-memory `WFIRBIN1` roundtrip | `789b7dd4c9f5ca19e8253f9b97182c23e2233a6e635cf52459bc8b0109722b9e` |

## K-RA Code Footprint (Clang 23.1.4 `-O3 -march=znver5`)

| Arm | Hot `.text` | `.text.unlikely.` | Total K-RA | Hot `.text` Delta |
| --- | ---: | ---: | ---: | ---: |
| `base` (`68d9cc9df`) | `23,050 B` (`22.51 KiB`) | `9,219 B` (`9.00 KiB`) | `32,269 B` | — |
| `cold` (`7346a412d`) | `12,236 B` (`11.95 KiB`) | `16,032 B` (`15.66 KiB`) | `28,268 B` | `-10,814 B` (`-46.9%`) |
| `outline` (`fc36a5852`) | `12,280 B` (`11.99 KiB`) | `17,884 B` (`17.46 KiB`) | `30,164 B` | `-10,770 B` (`-46.7%`) |

*(Object-wide K-RA symbol tally including `wf_b2_soa_ra_*`, `evict`, `emit`, `spill`, `edge`, `rmask`, `in_reg`, `alloc_non_gpr`, `resolve_*`, `color_spills`.)*

## 9700X Results Summary (3-Placement Medians, 0% Multiplexing)

### Isolated K-RA (`all - match`, per iteration)

| Workload | `base` wall / cyc | `cold` (`7346a412d`) wall / cyc | `outline` (`fc36a5852`) wall / cyc | `outline` 3-pad cyc deltas | `outline` L1I / OC |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.wfir` steady (`iters=10`) | `4.135 ms` / `22.801 M` | `4.076 ms` (`-1.43%`) / `22.500 M` (`-1.32%`) | **`4.054 ms` (`-1.96%`) / `22.371 M` (`-1.89%`)** | `[-0.07%, -2.11%, -2.05%]` (3/3) | `-9.1%` L1I, `85.79% -> 86.53%` OC |
| `sqlite3.wfir` cold1 (`iters=1`, 11r) | `4.384 ms` / `23.341 M` | `4.352 ms` (`-0.73%`) / `23.031 M` (`-1.33%`) | **`4.334 ms` (`-1.14%`) / `22.851 M` (`-2.10%`)** | `[-0.56%, -1.90%, -2.50%]` (3/3) | `-8.9%` L1I |
| `sqlite3VdbeExec` (`iters=150`, irred) | `0.372 ms` / `2.059 M` | `0.376 ms` (`+1.08%`) / `2.078 M` (`+0.92%`) | **`0.371 ms` (`-0.27%`) / `2.048 M` (`-0.50%`)** | `[-0.31%, -1.40%, -0.50%]` (3/3) | `-4.2%` L1I, `99.77% -> 99.68%` OC |
| `raddbg.wfir` steady (`iters=5`) | `12.142 ms` / `66.896 M` | `11.887 ms` (`-2.10%`) / `65.408 M` (`-2.22%`) | **`11.918 ms` (`-1.84%`) / `65.534 M` (`-2.03%`)** | `[-0.10%, -2.37%, -2.03%]` (3/3) | `-10.4%` L1I, `93.01% -> 93.42%` OC |
| `lvm.wfir` steady (`iters=100`) | `0.157 ms` / `0.867 M` | `0.156 ms` (`-0.64%`) / `0.860 M` (`-0.75%`) | **`0.155 ms` (`-1.27%`) / `0.860 M` (`-0.84%`)** | `[+0.29%, -0.94%, -0.95%]` (2/3) | `-7.8%` L1I, `94.11% -> 94.22%` OC |
| `luaV_execute` (`iters=150`) | `0.131 ms` / `0.723 M` | `0.130 ms` (`-0.76%`) / `0.720 M` (`-0.47%`) | **`0.130 ms` (`-0.76%`) / `0.721 M` (`-0.37%`)** | `[+1.20%, -0.42%, -0.62%]` (2/3) | `+3.3%` L1I (0.2K->0.3K noise floor) |

### Full B2 (`all - load`, per iteration: K-LiveDCE + K-Match + K-RA)

| Workload | `base` wall / cyc | `cold` (`7346a412d`) wall / cyc | `outline` (`fc36a5852`) wall / cyc | `outline` 3-pad cyc deltas | `outline` insn / bmiss delta |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.wfir` steady | `8.740 ms` / `48.275 M` | `8.688 ms` (`-0.59%`) / `47.972 M` (`-0.63%`) | **`8.696 ms` (`-0.50%`) / `48.019 M` (`-0.53%`)** | `[-0.05%, -0.53%, -0.99%]` (3/3) | `-493 K` insn, `-1.8 K` bmiss |
| `sqlite3.wfir` cold1 | `9.338 ms` / `50.299 M` | `9.323 ms` (`-0.16%`) / `50.116 M` (`-0.36%`) | **`9.305 ms` (`-0.35%`) / `49.990 M` (`-0.61%`)** | `[-0.52%, -0.08%, -1.11%]` (3/3) | `-493 K` insn, `-2.1 K` bmiss |
| `sqlite3VdbeExec` | `0.542 ms` / `2.995 M` | `0.546 ms` (`+0.74%`) / `3.015 M` (`+0.66%`) | **`0.540 ms` (`-0.37%`) / `2.980 M` (`-0.52%`)** | `[-0.14%, -1.03%, -0.52%]` (3/3) | `-17 K` insn, `-0.6 K` bmiss |
| `raddbg.wfir` steady | `27.013 ms` / `148.607 M` | `26.801 ms` (`-0.78%`) / `147.502 M` (`-0.74%`) | **`26.798 ms` (`-0.80%`) / `147.414 M` (`-0.80%`)** | `[-0.15%, -0.38%, -1.16%]` (3/3) | `-1.06 M` insn, `-20.3 K` bmiss |
| `lvm.wfir` steady | `0.290 ms` / `1.606 M` | `0.290 ms` (`+0.00%`) / `1.604 M` (`-0.15%`) | **`0.289 ms` (`-0.34%`) / `1.599 M` (`-0.43%`)** | `[+0.31%, -0.50%, -0.62%]` (2/3) | `-13 K` insn, `0` bmiss |
| `luaV_execute` | `0.233 ms` / `1.290 M` | `0.233 ms` (`+0.00%`) / `1.288 M` (`-0.19%`) | **`0.233 ms` (`+0.00%`) / `1.289 M` (`-0.09%`)** | `[+0.56%, -0.13%, -0.27%]` (2/3) | `-10 K` insn, `+0.2 K` bmiss |

## Takeaway

`__attribute__((cold))` on helpers that are rare by function count (`wf_b2_soa_ra_build_irred`, 1/2,544 SQLite functions) or infrequent by call count (`wf_b2_soa_ra_ensure_weights`, `wf_b2_soa_evict_gpr`, `wf_b2_soa_compute_bb_rmask`, `wf_b2_soa_ra_finish_spills`, `wf_b2_soa_ra_pack_spilled_locs`) yet execute hot inner loops triggered LLVM PGSO (`-Os` + `Align=1`), regressing `sqlite3VdbeExec` K-RA by `+0.92%` cycles (`+1.08%` wall). Moving those 9 warm-in-cycles helpers to `BUSTER_B2_OUTLINE` / `BUSTER_B2_OUTLINE_PMOST` (`section(".text.unlikely.")` without `cold`) and restoring the lean 10-arg `wf_b2_soa_evict_gpr` kept K-RA hot `.text` at `12,280 B` (`-46.7%`), turned `sqlite3VdbeExec` from `+0.92%` into `-0.50%` K-RA cycles (3/3 placements), and improved `sqlite3.wfir` K-RA to `-1.89%` steady / `-2.10%` cold1 and `raddbg.wfir` K-RA to `-2.03%` (3/3 placements).

## Files

- `sqlite3_steady.csv`, `sqlite3_cold1.csv`, `sqlite3_vdbe.csv`, `raddbg_steady.csv`, `lvm_steady.csv`, `luaV_execute.csv` — per-rep raw 0%-mux `perf stat` + `wf_opt_b2_test` wall-time CSVs.
- `oc_uops.csv` — per-placement 0%-mux `r02aa:u` / `r01aa:u` Op-Cache vs Decode uop counts.
- `run_wl.py`, `run_oc.py` — benchmark runners used on `benchpress`.
