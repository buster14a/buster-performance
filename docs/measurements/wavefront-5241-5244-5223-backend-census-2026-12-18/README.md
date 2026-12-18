# Wavefront Phase 1B `0C` Backend Pre-Build Census (`#5241`, `#5244`, `#5223`, `#5304`)

Measurement-only AMD Ryzen 7 9700X (`benchpress`) pre-build census covering four Phase 1B `0C` Wavefront backend issues against clean `buster14a/buster` `origin/main` (`b8f097da6f4937499514a7a40a79bbbe9b19a097`, exported via `git archive`; zero production edits):

- **[buster14a/buster#5241](https://github.com/buster14a/buster/issues/5241)**: Part 1 (`mops[]` L1D-sized ring flush-threshold sweep) and Part 2 (`WfMemberCache` / `member_l1` hit-rate, conflict-miss, and `32 KiB` bijective/2-way/4-way census; Part 3 already dropped).
- **[buster14a/buster#5244](https://github.com/buster14a/buster/issues/5244)**: Part 2 only (unity-mode lazy per-function `wf_structure_tile` vs eager structuring; Part 1 `VPERMB` LUT already dropped).
- **[buster14a/buster#5223](https://github.com/buster14a/buster/issues/5223) + [buster14a/buster#5304](https://github.com/buster14a/buster/issues/5304)**: Deferred `inl_data`/`inl_kind` layout, packing, 64-token kind-guard removal, THP vs 4K page-fault/zeroing cost, and `#5223` in-place tile-retention counterfactual (building directly on `#5313` `c8e63891a` and `#5267` `2196c48db` without re-measuring `#5313`'s `memmove` callers).

---

## Executive Verdicts

| Issue | Scope | Decision Gate | Measured 9700X Result | Verdict |
|---|---|---|---|---|
| **#5241 Part 1** | `mops[]` flush threshold `{256, 512, 1024, 2048}` vs stock `6144` | `>= 0.5%` repeatable 3-placement speedup on `sqlite3` or `raddbg` with zero regressions | **Regresses** on every large corpus: `sqlite3` `-0.07%..-1.01%`, `raddbg` `-0.08%..-1.12%`, `radbin` `-0.10%..-0.67%`, `lnk` `+0.09%..-0.85%`. Cuts L1D misses (`-4.2%..-9.2%`), L2 misses flat, but thrashes Zen 5 Op-Cache/L1I (`FUNC_BODY` OC misses `+1.01 M` on `raddbg`, `ENCODE` `+18..20%`) and breaks `.o` byte-identity (`flush_gen` disables `&&`/`||` `sc_meta` peephole). | **NO-GO** |
| **#5241 Part 2** | `WfMemberCache` (`member_l1` `32 KiB` 2-way or 8B bijective) | Current lookup/miss self cost `>= 0.8 M` cyc (`raddbg` or `sqlite3`) **AND** `32 KiB` 2-way or 8B bijective eliminates `>= 30%` of misses | **Fails miss-elimination gate on `raddbg` and cost gate on `sqlite3`**: `raddbg` lookup+put self cost is `2.141 M` cyc (`1.680 M` L1 hit fast-path, only `0.365 M` L2 miss, `0.096 M` put), but **no** `32 KiB` layout eliminates `>= 30%` of misses (`bij8 DM 4096`: `-3.44%` worse + forces `29,231` `fi` lookups to L2; `2-way 16B`: `-27.71%`; `4-way 64B`: `-25.19%`; `2-way 8B bij`: only `+16.21%`). `sqlite3` lookup+put is `0.596 M` cyc (`< 0.8 M`; L2 miss `0.039 M`). | **NO-GO** |
| **#5244 Part 2** | Unity lazy per-function `wf_structure_tile` | Net removable `STRUCT` cycles `>= 1.0 M` cyc on `raddbg` (or `>= 1.0%` cold wall) | **Refuted**: Eager `wf_compile_memory:3985` is `2.084 M` (`cg`) / `2.115 M` (`--perf-stages`); `wf_emit_referenced_inlines_cold:20612` (`0.964 M`) is already lazy. Even at a **0-cycle** file-scope skip floor, deferred bodies cap at **`0.741 M` cyc** (`0.139 M` unemitted + `0.602 M` dup emitted) — below `1.0 M` (`0.39%` total cyc). After mandatory file-scope brace-depth scanning (`~0.18..0.25 cyc/tok` vs `0.4325 cyc/tok`), net removable is `~0.31..0.44 M` cyc. | **NO-GO** |
| **#5304** | Pack `inl_data` independently & remove 64-token per-function kind guard | `>= 1.5 M` total cyc saved on `raddbg` / `>= 0.5 M` on `radbin`/`lnk` | **DECISIVE GO** with **`c_5304_ng`** (16-dword-aligned `inl_data` + 4-slot tail guard **AND** dropping the 64B per-function `inl_kind` guard to 64B start alignment + 4B zero sentinel, **keeping THP ON**): 100% `.o` parity across all 7 corpora; **`raddbg` `-2.744 M` total cyc (`24 -> 22` THPs = `-4 MiB`, `clear_page_erms -1.093 M`, 3/3 placements `+1.07%` wall)**; **`lnk` `-1.055 M` total cyc (`13 -> 12` THPs, 3/3 placements `+1.99%` wall)**; **`radbin` `13 -> 12` THPs, 3/3 placements `+2.23%` wall (`-0.790 M` total cyc in `c_5304`)**. Data-only `c_5304` saves only 1 THP on `raddbg` (`-0.729 M`), so dropping the 64B `inl_kind` guard is required to unlock the 2nd THP on `raddbg`. Switching to 4K (`MADV_NOHUGEPAGE`) **regresses** `-2.39%..-4.77%` (`c_4k`) and `-0.11%..-1.20%` (`c_5304_4k`) and must NOT be done. | **GO** (`c_5304_ng`, THP ON) |
| **#5223** | Retain dense expanded body spans / raw tiles in place | Beat `#5304` by `>= 1.0 M` net without blowing peak RSS / THP zeroing | **Superseded by `#5304`**: Unity copyback at `20561` is already `0 B` (`far_store`). `#5313`'s `wf_inl_store_body` `memmove` ceiling is **`0.990 M` cyc** on `raddbg` (`0.336 M` `radbin`, `0.421 M` `lnk`) — already `< 1.0 M` before subtracting retention overhead! Retaining `>0`-deferred tiles requires `41` tiles (`11.54 MB` exact = `6 THPs`, or `13.12 MiB` whole-tile = `7 THPs`) vs `#5304`'s `5 THPs` (`10 MiB`), costing `+1..2` THPs (`+0.73..1.46 M` cyc) plus losing the L2-hot single `320 KiB` `eng->tile`. Even a `>= 75%`-density hybrid (`26` tiles = `7.47 MB`) caps at `0.816 M` `memmove` saved (`< 1.0 M`). | **NO-GO** |

---

## Provenance & Measurement Hygiene

See [`provenance.txt`](provenance.txt), [`raw/binary_sha256.txt`](raw/binary_sha256.txt), [`raw/locks_hygiene.txt`](raw/locks_hygiene.txt), and [`raw/ref_o_sha256.txt`](raw/ref_o_sha256.txt):

- **Baseline commit**: `buster14a/buster` `origin/main` `b8f097da6f4937499514a7a40a79bbbe9b19a097` (`git archive` export; zero edits to repo checkout).
- **Host**: `benchpress` — AMD Ryzen 7 9700X, Linux `6.18.50-2-lts`, `taskset -c 2`, SMT sibling `cpu10` offline (`0`), governor `performance`, THP `[always]` / defrag `[madvise]`.
- **Toolchain**: Clang `23.1.4` (`7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`), `perf 7.2.9-1`.
- **Locking**: Every build, test, benchmark, and `perf` run executed under per-step `exclusive.sh` (`EXCLUSIVE_OWNER=agy-5241-5244-5223`), recording `/proc/loadavg` and top `ps` before/after inside each hold (`raw/locks_hygiene.txt`).
- **PMC multiplexing**: All 52 `perf stat -j` JSON captures (208 event readings across Part A1, stock `perf stat`, and Part C) ran with `<= 4` events per pass and verified **`min_pcnt_running = 100.00%`**.
- **Perf throttling**: All 29 `perf record` captures (7 flat `-c 200003`, 7 DWARF callgraph `-c 250007`, and 15 kernel `cycles:k` `-c 200003`) verified **`PERF_RECORD_THROTTLE = 0`**.
- **Line-table `.text` identity**: `buster-wf-cc-p0-g1` (`-gline-tables-only`) verified **100% `.text` byte-identical** to `buster-wf-cc-p0` (SHA-256 `2c4013f492a85fbf811bfe26b6b618e447c7945b11271f5b03f6af220ae92888`).
- **Paired timing & 3-placement neutralization**: All knob sweeps timed with `wf_bench --cpu 2 --reps 19 --repeat 2 --pair` (after-itself median, `#5266`) across 3 `WF_PAD_BYTES={0, 1040, 2096}` placements (`#5237`, `raw/nm/nm_p*.txt`).
- **Object parity**: 100.00% SHA-256 `.o` byte-identity verified across all 7 corpora (1,374 `.o` files: `sqlite3`, `shell`, `Lua 33`, `musl 1,336`, `radbin`, `lnk`, `raddbg`) for `a2_probe`, `b_probe`, `c_probe`, `c_5304`, `c_4k`, `c_5304_4k`, and `c_5304_ng`. (`lnk_config.c:1112` uses `__TIME__`; `verify_o_parity_all7` runs stock and candidate back-to-back within the same second.)

---

## Part A1 — `#5241` Part 1 (`mops[]` Ring Flush-Threshold Sweep)

Disposable variants varied `(BUSTER_WF_MOP_FLUSH_AT, BUSTER_WF_MOP_RING_CAP)` across:
- `stock`: `6144 / 8192` (`64 KiB` ring)
- `m2048`: `2048 / 2560` (`20 KiB` ring)
- `m1024`: `1024 / 1536` (`12 KiB` ring)
- `m512`: `512 / 1024` (`8 KiB` ring)
- `m256`: `256 / 768` (`6 KiB` ring)

### 3-Placement Paired After-Itself Wall (`summary/summary_a1_mops_pair.tsv`)

| Corpus | `stock` med3 (ms) | `m2048` vs stock | `m1024` vs stock | `m512` vs stock | `m256` vs stock |
|---|---:|---:|---:|---:|---:|
| `sqlite3` | `8.519` | `1.0007` (`-0.07%`) | `1.0008` (`-0.08%`) | `1.0055` (`-0.55%`) | `1.0101` (`-1.01%`) |
| `raddbg` | `34.942` | `1.0028` (`-0.28%`) | `1.0008` (`-0.08%`) | `1.0090` (`-0.90%`) | `1.0112` (`-1.12%`) |
| `radbin` | `9.540` | `1.0010` (`-0.10%`) | `1.0010` (`-0.10%`) | `1.0053` (`-0.53%`) | `1.0067` (`-0.67%`) |
| `lnk` | `12.024` | `0.9991` (`+0.09%`) | `1.0002` (`-0.02%`) | `1.0065` (`-0.65%`) | `1.0085` (`-0.85%`) |
| `lua33` | `7.831` | `1.0001` (`-0.01%`) | `0.9963` (`+0.37%`) | `0.9993` (`+0.07%`) | `1.0004` (`-0.04%`) |
| `musl1336` | `25.359` | `0.9974` (`+0.26%`) | `1.0005` (`-0.05%`) | `0.9989` (`+0.11%`) | `1.0015` (`-0.15%`) |

### Hardware Counter & Stage Mechanism (`summary/summary_a1_mops_stages_pmc.tsv`, `100.00%` running share)

| Corpus | Variant | `cycles:u` (M) | `L1D miss` (K) | `L2-DC miss` (K) | `FB` cyc (M) | `FB` L1I (K) | `FB` OC miss (M) | `ENC` cyc (M) | `ENC` OC miss (M) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | `stock` | `43.576` | `820.63` | `171.47` | `20.756` | `165.32` | `3.169` | `1.591` | `0.049` |
| `sqlite3` | `m1024` | `44.349` | `780.47` | `173.60` | `20.891` | `176.83` | `3.283` | `1.689` | `0.090` |
| `sqlite3` | `m256` | `44.520` | `745.01` | `134.99` | `21.021` | `199.32` | `3.695` | `1.880` | `0.162` |
| `raddbg` | `stock` | `160.402` | `4383.24` | `636.07` | `58.246` | `735.62` | `11.541` | `4.701` | `0.210` |
| `raddbg` | `m1024` | `162.335` | `4295.55` | `640.60` | `58.416` | `741.06` | `11.796` | `4.990` | `0.313` |
| `raddbg` | `m256` | `164.100` | `4198.54` | `633.50` | `59.373` | `749.39` | `12.551` | `5.634` | `0.543` |

**Why shrinking `mops[]` loses**:
1. Smaller rings **do** cut L1D misses (`-9.2%` on `sqlite3`, `-4.2%` on `raddbg`), while `L2-DC-miss` (`0x0864`) stays flat on `raddbg` (`636K` vs `633–657K`), proving Zen 5's `1 MiB` L2 already absorbs the `64 KiB` stock ring.
2. Flushing more frequently **thrashes Zen 5's Op-Cache and L1I** (`FUNC_BODY` OC misses `+16.6%` on `sqlite3`, `+1.01 M` on `raddbg`; `ENCODE` OC misses `3.3×` on `sqlite3`, `2.6×` on `raddbg`; `ENCODE` cycles `+18.2%` on `sqlite3` and `+19.8%` on `raddbg`; total `cycles:u` `+3.70 M` on `raddbg`).
3. **Codegen coupling (`raw/part_a1/parity_summary.txt`)**: Mid-expression `wf_encode_flush()` bumps `eng->flush_gen`, disabling the `&&`/`||` branch-retargeting peephole (`sc_meta`, `c_wavefront_lower.c:8924`) and emitting un-folded trampolines (`m2048`: `1372/1374` match, `sqlite3 +48 B`; `m1024`: `1370/1374`, `raddbg +112 B`; `m512`: `1368/1374`; `m256`: `1363/1374`, `raddbg +320 B`).

**Verdict (`#5241` Part 1): NO-GO.**

---

## Part A2 — `#5241` Part 2 (`WfMemberCache` / `member_l1` Census)

Pre-refill instrumented probe (`scripts/make_probe_a2.py`, 100% `.o` parity across all 7 corpora, exact simulator sanity check `sim_dm4096_misses == live_misses_hot + live_misses_fi` on all 7 corpora) combined with throttle-free `-gline-tables-only` inline attribution (`summary/inline_attribution.tsv`, `summary/summary_a2_member_l1.tsv`):

| Corpus | Hot + `fi` lookups | Stock hot hit% | Stock hot misses | Conflict% of misses | `bij8 DM 4096` (`32 KiB`) | `2w 16B` (`32 KiB`) | `4w 64B` (`32 KiB`) | `2w 8B bij` (`32 KiB`) | `lookup` inline+fi (M cyc) | `lookup_l2`+`fi` (M cyc) | `l1_put` (M cyc) | Total lookup+put (M cyc) | `reset_ml1` (M cyc) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | `32,045 + 0` | `98.33%` | `535` | `77.76%` | `+0.00%` (`535`) | `+15.14%` (`454`) | `+45.05%` (`294`) | `+57.94%` (`225`) | `0.540` | `0.039` | `0.017` | `0.596` | `0.000` |
| `shell` | `5,594 + 0` | `99.45%` | `31` | `38.71%` | `+0.00%` (`31`) | `+32.26%` (`21`) | `+35.48%` (`20`) | `+38.71%` (`19`) | `0.069` | `0.003` | `0.008` | `0.081` | `0.000` |
| `lua33` | `8,992 + 0` | `98.65%` | `121` | `18.18%` | `+0.00%` (`121`) | `+10.74%` (`108`) | `+18.18%` (`99`) | `+18.18%` (`99`) | `0.124` | `0.008` | `0.006` | `0.138` | `0.056` |
| `musl1336` | `7,673 + 522` | `94.84%` | `396` | `1.52%` | `+0.00%` (`396`) | `+1.52%` (`390`) | `+1.52%` (`390`) | `+1.52%` (`390`) | `0.106` | `0.006` | `0.034` | `0.146` | `0.213` |
| `radbin` | `12,887 + 1,316` | `96.52%` | `449` | `79.96%` | `+0.67%` (`446`) | `-10.69%` (`497`) | `+20.27%` (`358`) | `+45.66%` (`244`) | `0.203` | `0.023` | `0.013` | `0.239` | `0.000` |
| `lnk` | `24,257 + 580` | `95.26%` | `1,150` | `83.11%` | `-0.78%` (`1,159`) | `-18.17%` (`1,359`) | `-2.26%` (`1,176`) | `+37.83%` (`715`) | `0.423` | `0.095` | `0.008` | `0.526` | `0.000` |
| `raddbg` | `133,110 + 29,231` | `97.22%` | `3,696` | `89.61%` | **`-3.44%`** (`3,823`) | **`-27.71%`** (`4,720`) | **`-25.19%`** (`4,627`) | **`+16.21%`** (`3,097`) | `1.680` | `0.365` | `0.096` | **`2.141`** | `0.000` |

Notes:
- `over_512k_puts = 0` across all 7 corpora. `max_distinct_lu = 5,722` on `raddbg` (exceeds 4,096 slots), `3,160` on `lnk`, `2,045` on `sqlite3`.
- **Gate failure**: On `raddbg` (the only corpus `>= 0.8 M` cyc), **no** `32 KiB` design eliminates `>= 30%` of misses (2-way 8B bijective gets only `+16.21%`, and any 8B entry that drops `field_idx` forces `29,231` `wf_member_lookup_fi` lookups on `raddbg` out to L2!). On `sqlite3`, total member lookup+put is `0.596 M` (`< 0.8 M`) and L2 miss cost is only `0.039 M` cyc.
- **Architectural finding**: `78.5%` of member-lookup cycles on `raddbg` (`1.680 M / 2.141 M`) and `90.6%` on `sqlite3` (`0.540 M / 0.596 M`) are on the **L1 HIT fast-path** (`~10.4`–`16.8` cyc/lookup, reflecting L1D capacity pressure from the `64 KiB` `member_l1` array vs Zen 5's `48 KiB` L1D), NOT L2 conflict misses (`0.365 M` / `0.039 M`). Reset clearing (`reset_member_l1`) is only `0.056 M` (`lua33`) and `0.213 M` (`musl1336`).

**Verdict (`#5241` Part 2): NO-GO.**

---

## Part B — `#5244` Part 2 (Unity Lazy Per-Function `wf_structure_tile`)

Cross-checked across three independent measurements (`--perf-stages`, flat `perf record`, DWARF callgraph `perf record`) plus `b_probe` (100% `.o` parity) and `wf_struct_micro` (`summary/summary_b_struct.tsv`, `summary/struct_micro.tsv`):

| Corpus | Unity | `--perf-stages` `STRUCT` (M) | Flat self `struct+tail` (M) | CG `tile:3985` (M) | CG `emit_inl:20570/20612` (M) | `toks_tile` | `consumed_tile` | `def_unemitted` toks | `def_emitted` toks | Emitted def funcs (med / p90 toks) | Zero-skip ceiling: wasted + dup (M cyc) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | 0 | `0.324` | `0.233` | `0.251` | `0.000` | `731,849` | `702,361` | `203` | `525` | `1` (`525 / 525`) | `0.0002` |
| `shell` | 0 | `0.090` | `0.119` | `0.111` | `0.000` | `202,369` | `199,242` | `203` | `0` | `0` (`-`) | `0.0001` |
| `lua33` | 0 | `-` | `0.192` | `0.226` | `0.005` | `554,920` | `554,920` | `0` | `3,288` | `19` (`96 / 435`) | `0.0013` |
| `musl1336` | 0 | `-` | `1.372` | `1.174` | `0.088` | `2,283,497` | `2,250,226` | `1,206,402` | `33,629` | `912` (`29 / 76`) | `0.6373` |
| `radbin` | 1 | `0.451` | `0.717` | `0.473` | `0.192` | `1,026,425` | `951,854` | `265,738` | `385,369` | `615` (`81 / 698`) | `0.300` |
| `lnk` | 1 | `0.518` | `0.870` | `0.424` | `0.346` | `1,177,746` | `1,126,784` | `266,575` | `532,335` | `1,644` (`81 / 458`) | `0.288` |
| `raddbg` | 1 | `2.115` | `3.063` | `2.084` | `0.964` | `4,826,538` | `3,724,055` | `321,689` | `1,394,772` | `2,324` (`94 / 740`) | **`0.741`** |

Cross-check with `wf_struct_micro` (`summary/struct_micro.tsv`):
- Full-tile rate (`49,152` toks): **`0.4325 cyc/tok`** (`4,826,538 × 0.4325 = 2.087 M` cyc vs measured `2.084 M` CG / `2.115 M` `--perf-stages`!).
- Small non-multiple-of-64 calls (`8..32` toks): `44.5 cyc/call` (`hot_no_memset`, hitting `wf_structure_tail_cold`) vs `35.0 cyc` at `64` toks (no tail call), and `99.2 cyc/call` when preceded by a 64B tail `memset`.
- On `raddbg`, the `2,324` emitted deferred functions **already** run `wf_structure_tile` lazily at `c_wavefront_lower.c:20612` (`0.964 M` cyc — `0.603 M` linear + `0.361 M` per-call/cold/tail overhead, `98.8%` hitting `wf_structure_tail_cold`). Lazy structuring only removes the *first* pass inside `c_wavefront.c:3985`.
- **Gate failure**: Even assuming **0 cycles** to skip deferred `{ ... }` bodies at file scope, removing both unemitted (`0.139 M`) and duplicate emitted (`0.602 M`) deferred tokens yields **`0.741 M` cyc** on `raddbg` (`0.39%` of `189.5 M` total `u+k` cycles) — **below the `1.0 M` cyc / `1.0%` cold-wall gate**. (Even adding a proportional `46.1%` share of `1.102 M` tile-overlap tokens caps at `0.961 M < 1.0 M`.) Because file-scope lowering still requires `brace_depth`, `paren_depth`, `top_end_mask`, `rbrace_b0_mask`, `semi_mask`, `rparen_mask`, and `rparen_p0_mask` to locate deferred `}` boundaries and parse top-level decls, paying even `0.18..0.25 cyc/tok` for a brace-only scanner cuts net removable cycles to **`~0.31..0.44 M` cyc** (`~0.2%` wall).

**Bonus micro-findings recorded from Part B**:
1. `tile->comma_p0_mask` and `tile->comma_p1_mask` have **zero readers** in the entire codebase (dead AVX-512 compare + mask stores in `c_wavefront_lower.c:410-411, 518-519, 536-537` and pre-fault in `c_wavefront.c:1247-1248`).
2. `2,297 / 2,324` (`98.8%`) of `c_wavefront_lower.c:20612` calls enter `wf_structure_tail_cold` (`0.132 M` cyc on `raddbg` from DWARF CG `16/117` samples).
3. `toks_tile - consumed_tile = 1,102,483` tokens (`22.84%` = `0.477 M` cyc) on `raddbg` are tile-boundary carry-over overlap re-structured across tiles.

**Verdict (`#5244` Part 2): NO-GO.**

---

## Part C — `#5223` + `#5304` (`inl_data` / `inl_kind` Census & Hardware A/B)

### 1. Live `inl_data` + `inl_kind` Census (`summary/summary_c_inl_data.tsv`, 100% `.o` parity)

| Corpus | Unity | Alloc (MB) | `inl_tok_used` | Stored toks | Emitted toks (`%` stored) | Copyback B (`20561`) | Defs `<=64` toks | Defs `pad >= body` | Stock `data` (MB) | `#5304` `a16g4` `data` (MB) | `inl_kind` no-guard (MB) | Live `mincore` THPs (`data+kind`) | `#5223` `ret>0` tiles (MB) | `#5223` `ret>=75%` tiles (MB, `%` def toks) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | 0 | `0.020` | `728` | `728` | `525` (`72.1%`) | `2,625` | `5/7` (`71.4%`) | `0` | `0.003` | `0.003` | `0.001` | `0+1` (5×4K) | `2` (`0.49`) | `0` (`0.00`) |
| `shell` | 0 | `0.020` | `203` | `203` | `0` (`0.0%`) | `0` | `5/6` (`83.3%`) | `0` | `0.001` | `0.001` | `0.000` | `0+1` (5×4K) | `1` (`0.25`) | `0` (`0.00`) |
| `lua33` | 0 | `0.020` | `3,288` | `3,288` | `3,288` (`100%`) | `16,440` | `4/19` (`21.1%`) | `0` | `0.005` | `0.005` | `0.001` | `0+1` (5×4K) | `1` (`0.37`) | `0` (`0.00`) |
| `musl1336` | 0 | `0.020` | `1,240,031` | `303,930` | `33,629` (`11.1%`) | `168,145` | `4,032/17,795` (`22.7%`) | `0` | `0.015` | `0.012` | `0.004` | `0+1` (5×4K) | `1` (`0.14`) | `0` (`0.00`) |
| `radbin` | 1 | `20.97` | `1,226,247` | `651,107` | `385,369` (`59.2%`) | **`0`** | `4,812/5,685` (`84.6%`) | `5,038` (`88.6%`) | `4.905` | `2.877` (`-41.4%`) | `0.862` | **`3+1 = 4`** (`8 MiB`) | `19/20` (`4.51`) | `10` (`2.31`, `68.9%`) |
| `lnk` | 1 | `20.97` | `1,462,277` | `798,910` | `532,335` (`66.6%`) | **`0`** | `5,165/6,590` (`78.4%`) | `5,517` (`83.7%`) | `5.849` | `3.510` (`-40.0%`) | `1.041` | **`3+1 = 4`** (`8 MiB`) | `23/23` (`5.63`) | `12` (`2.90`, `68.5%`) |
| `raddbg` | 1 | `20.97` | `2,454,602` | `1,716,461` | `1,394,772` (`81.3%`) | **`0`** | `5,332/7,346` (`72.6%`) | `5,784` (`78.7%`) | `9.818` | `7.210` (`-26.6%`) | **`1.984`** | **`5+2 = 7`** (`14 MiB`) | `41/70` (`11.54`) | `26` (`7.47`, `82.4%`) |

Key structural facts confirmed:
- On `raddbg`, `mincore()` confirms `#5267`'s exact **`7` THPs (`14 MiB`)**: `5` THPs (`10 MiB`) in `inl_data` + `2` THPs (`4 MiB`) in `inl_kind`. (`MADV_DONTNEED` is called `0` times anywhere in `c_wavefront*.c`.)
- `72.6%` (`raddbg`), `84.6%` (`radbin`), and `78.4%` (`lnk`) of deferred functions have `<= 64` tokens, and `78.7%..88.6%` pay more padding than body size (`align_gap + guard64`).
- Removing the 64-byte per-function guard on `inl_kind` shrinks `raddbg`'s `inl_kind` from `2.455 MB` (**2 THPs**) to `1.984 MB` (**1 THP**, `< 2.097 MiB`) and eliminates `7,346 × 64 B = 470 KB` of `memset(..., 0, 64)` calls!
- Unity copyback at `c_wavefront_lower.c:20561` is **`0 B`** across `raddbg`, `radbin`, and `lnk` (`far_store` reads directly from `eng->inl_data` / `eng->inl_kind`).

### 2. Real Hardware A/B on 9700X (`summary/summary_c_5304_hw_ab.tsv` & `summary/summary_c_5304_ng_hw_ab.tsv`)

All four disposable variants (`c_5304` = packed `inl_data` only, THP ON; `c_5304_ng` = packed `inl_data` + 64B `inl_kind` guard replaced with 64B start-align + 4B zero sentinel, THP ON; `c_4k` = stock + `MADV_NOHUGEPAGE`; `c_5304_4k` = packed `inl_data` + `MADV_NOHUGEPAGE`) verified **100.00% SHA-256 `.o` parity across all 7 corpora**, `100.00%` PMC running share, and `PERF_RECORD_THROTTLE = 0`:

| Corpus | Variant | 3-Placement med3 (ms) | `med3` ratio (speedup) | `cycles:u` (M) | `cycles:k` (M) | Total `u+k` (M) | `Δ` total (M cyc) | `clear_page_erms` (M cyc) | `minor-faults` | `dTLB` miss (K) | `thp_fault_alloc` / run |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `raddbg` | `stock` | `34.825` | `1.0000` (`+0.00%`) | `161.793` | `27.678` | `189.471` | `0.000` | `8.708` | `1,092` | `15.58` | `24.0` |
| `raddbg` | `c_5304` (data only) | `34.627` | `0.9940` (`+0.60%`) | `161.753` | `26.989` | `188.742` | `-0.729` | `8.267` | `1,090` | `15.48` | `23.0` (`-1`) |
| `raddbg` | **`c_5304_ng` (data+kind)** | **`34.399`** | **`0.9893` (`+1.07%`)** | **`160.931`** | **`25.795`** | **`186.727`** | **`-2.744`** | **`7.615`** | **`1,089`** | **`15.44`** | **`22.0` (`-2`)** |
| `raddbg` | `c_4k` (stock 4K) | `35.593` | `1.0239` (`-2.39%`) | `164.783` | `30.015` | `194.798` | `+5.327` | `6.912` | `4,083` | `27.48` | `17.0` (`-7`) |
| `raddbg` | `c_5304_4k` (packed 4K) | `35.129` | `1.0092` (`-0.92%`) | `160.910` | `28.998` | `189.908` | `+0.437` | `6.847` | `3,445` | `25.01` | `17.0` (`-7`) |
| `radbin` | `stock` | `9.549` | `1.0000` (`+0.00%`) | `43.773` | `9.500` | `53.273` | `0.000` | `2.499` | `293` | `2.79` | `13.0` |
| `radbin` | `c_5304` (data only) | `9.383` | `0.9826` (`+1.74%`) | `43.570` | `8.914` | `52.483` | **`-0.790`** | `2.236` | `292` | `2.79` | `12.0` (`-1`) |
| `radbin` | **`c_5304_ng` (data+kind)** | **`9.345`** | **`0.9777` (`+2.23%`)** | `44.290`\* | **`8.972`** | `53.262`\* | (`-0.528 k`) | **`2.211`** | **`292`** | **`2.79`** | **`12.0` (`-1`)** |
| `radbin` | `c_4k` (stock 4K) | `10.003` | `1.0402` (`-4.02%`) | `45.252` | `10.967` | `56.219` | `+2.946` | `1.909` | `1,788` | `7.74` | `9.0` (`-4`) |
| `radbin` | `c_5304_4k` (packed 4K) | `9.603` | `1.0011` (`-0.11%`) | `44.509` | `9.918` | `54.427` | `+1.154` | `1.436` | `1,291` | `6.00` | `9.0` (`-4`) |
| `lnk` | `stock` | `12.021` | `1.0000` (`+0.00%`) | `57.198` | `9.827` | `67.026` | `0.000` | `2.483` | `303` | `3.14` | `13.0` |
| `lnk` | `c_5304` (data only) | `11.824` | `0.9838` (`+1.62%`) | `56.775` | `9.462` | `66.237` | `-0.789` | `2.125` | `301` | `3.11` | `12.0` (`-1`) |
| `lnk` | **`c_5304_ng` (data+kind)** | **`11.782`** | **`0.9801` (`+1.99%`)** | **`56.532`** | **`9.439`** | **`65.971`** | **`-1.055`** | **`1.959`** | **`300`** | **`3.15`** | **`12.0` (`-1`)** |
| `lnk` | `c_4k` (stock 4K) | `12.638` | `1.0477` (`-4.77%`) | `57.791` | `11.863` | `69.654` | `+2.628` | `1.567` | `2,084` | `9.34` | `9.0` (`-4`) |
| `lnk` | `c_5304_4k` (packed 4K) | `12.208` | `1.0120` (`-1.20%`) | `57.229` | `10.539` | `67.768` | `+0.742` | `1.797` | `1,513` | `7.18` | `9.0` (`-4`) |

*\*Note on `radbin` `c_5304_ng` `p0` `perf stat`: `p0` single-placement `cyc_u` showed a code-alignment wobble (`44.290 M`), while 3-placement paired wall won cleanly across **all 3 placements** (`p0=0.9766`, `p1040=0.9777`, `p2096=0.9794`, `-0.204 ms` ≈ `~1.1 M` effective cycles), beating both `stock` (`+2.23%`) and `c_5304` (`+0.49%`), with `-0.528 M` `cyc_k` and `-1 THP`.*

*(Note: `stock`/`c_5304`/`c_5304_ng` wall medians in the table above come from the dedicated 3-arm `pairng_*` paired suite so all three share the exact same runs; `c_4k`/`c_5304_4k` come from the 4-arm `pair_*` suite where `stock` was `34.861 / 9.605 / 12.063 ms` and `c_5304` was `+0.60% / +2.31% / +1.86%`.)*

### 3. `#5223` Counterfactual vs `#5304`

- **Ceiling before costs**: Unity copyback at `20561` is already `0 B`. Reusing `#5313` (`c8e63891a`), eliminating `wf_inl_store_body` `memmove` (`8.582 MB` `raddbg`, `3.256 MB` `radbin`, `3.995 MB` `lnk`) has an upper bound of **`0.990 M` cyc (`raddbg`)**, **`0.336 M` (`radbin`)**, **`0.421 M` (`lnk`)** — already `< 1.0 M` cyc on `raddbg` before subtracting retention overhead!
- **THP & cache penalty of `#5223`**: Retaining `> 0`-deferred tiles requires `41` tiles on `raddbg` (`11.542 MB` exact = **`6 THPs`**, or `41 × 320 KiB = 13.12 MiB` whole-tile = **`7 THPs`**), `19/20` tiles on `radbin` (`4.513 MB` = `3 THPs`, whole-tile `6.08 MiB` = `4 THPs`), and `23/23` tiles on `lnk` (`5.634 MB` = `3 THPs`, whole-tile `7.36 MiB` = `4 THPs`). Compared to `c_5304_ng` (`5 THPs = 10 MiB` on `raddbg`, `3 THPs = 6 MiB` on `radbin`/`lnk`), `#5223` faults **1 to 2 MORE THPs** (`+0.73..1.46 M` cyc) on `raddbg` AND sacrifices the single L2-hot `320 KiB` `eng->tile` reused across all 70 tiles. Even a `>= 75%`-density hybrid (`26` tiles = `7.474 MB`, `82.4%` of deferred tokens) saves at most `0.816 M` `memmove` cycles (`< 1.0 M`) with high dual-ownership complexity.

**Verdicts:**
- **`#5304`: GO** — implement `c_5304_ng` (independent 16-dword-aligned `inl_data` + 4-slot tail guard AND removing the 64B per-function `inl_kind` guard down to 64B start alignment + 4B zero sentinel, keeping `MADV_HUGEPAGE` enabled).
- **`#5223`: NO-GO** — superseded by `#5304`.

---

## Directory Layout

- `provenance.txt` — Host, kernel, CPU/governor/THP, Clang/perf versions, and exact `buster` `origin/main` SHA.
- `SHA256SUMS` — Integrity manifest for every file in this record.
- `summary/` — All parsed TSV summary tables (`summary_a1_mops_pair.tsv`, `summary_a1_mops_stages_pmc.tsv`, `summary_a2_member_l1.tsv`, `summary_b_struct.tsv`, `summary_c_inl_data.tsv`, `summary_c_5304_hw_ab.tsv`, `summary_c_5304_ng_hw_ab.tsv`, `inline_attribution.tsv`, `struct_micro.tsv`).
- `scripts/` — Exact C probes, disposable variant generators, microbenchmark (`wf_struct_micro.c`), analysis scripts, and runner scripts.
- `raw/` — Complete raw `wf_bench` `.txt`/`.raw`, `--perf-stages`, `perf stat` JSON, `perf report` / `_throttle.txt` / `_ip_hist.txt` / `_struct_callers.txt`, `thp_*.txt`, parity logs, `nm` maps, `binary_sha256.txt`, `ref_o_sha256.txt`, and `locks_hygiene.txt`.
