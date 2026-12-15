# Wavefront Zero-Copy Segmented PP Expansion & Compact Template Bytecode Engine (#5101) — 9700X Measurements

- **Host:** `benchpress` (AMD Ryzen 7 9700X, CPU 2, SMT sibling CPU 10 offline, pinned under `exclusive.sh`; `host_snapshot.txt`)
- **Toolchain:** staged `clang` 23.1.4 (`-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror`)
- **Baseline:** `origin/main` at `932f87e40`
- **Verification:**
  - `wf_gates` **9/9 PASS** (`37.10s`, `final_wf_gates.txt`): `--test`, preamble pool fixtures (3 orders + single), value fixtures 6/6 including new 10-part C17 PP bytecode template torture suite `pp_tmpl.c` x 65 tile targets, `ctest` 220/220, `sqlite` sys0+cli14, `lua` 33u x 3 link orders x 5 scripts, `musl` 1,336u, `rad` 5/5 + raddbg-assets + 8/8 official tests, and ASan+UBSan+`BUSTER_WF_CHECK_LABELS=1` clean across all 6 corpora.
  - Bit-identical `.o` vs `origin/main` across all 7 targets (`final_bitid.txt`): `sqlite3.c`, `sqlite3.c --wf-pipe`, `shell.c`, `raddbg_main.c`, `raddbg_main.c --wf-pipe`, `radbin_main.c`, and `lnk.c`.
  - `./build.sh --config Release`, `./build.sh check-call-graph --config Release` (`17 TUs, 10340 functions, 57005 calls, 0 cycles, 5 allowed, 0 split variables`), and `./build/compiler test-call-graph` (`38 cases, 0 failed`, `final_build_cg.txt`).

## 3-Placement Paired Cold `buster-wf-cc` (`wf_bench`)

All 7 corpora across all 3 code placements (`p0`, `p1040`, `p2096` via `tools/wavefront/wf_pad.c`, verified shifted in `final_nm.txt`), interleaved round-by-round in fresh processes (`final_paired_7corpora.txt`; all raw per-round samples in `final_paired_raw.txt`):

| Corpus | Rounds | `p0` ratio (Q1..Q3) | `p1040` ratio (Q1..Q3) | `p2096` ratio (Q1..Q3) | 3-pl Median (`base -> head`) | Mean Ratio Delta |
| --- | ---: | --- | --- | --- | --- | ---: |
| `radbin_main.c` | 11 | `0.9231` (`0.9167..0.9270`) | `0.9312` (`0.9201..0.9344`) | `0.9148` (`0.9091..0.9311`) | `12.599 ms -> 11.625 ms` (`0.814 -> 0.883 GB/s`) | **-7.70%** |
| `lua_batch` (33u) | 11 | `0.9421` (`0.9388..0.9499`) | `0.9451` (`0.9435..0.9591`) | `0.9425` (`0.9380..0.9510`) | `9.933 ms -> 9.409 ms` | **-5.68%** |
| `raddbg_main.c` | 7 | `0.9462` (`0.9447..0.9491`) | `0.9542` (`0.9502..0.9567`) | `0.9450` (`0.9399..0.9490`) | `38.469 ms -> 36.690 ms` (`0.923 -> 0.968 GB/s`) | **-5.15%** |
| `lnk.c` | 11 | `0.9455` (`0.9384..0.9517`) | `0.9574` (`0.9483..0.9618`) | `0.9461` (`0.9350..0.9517`) | `15.050 ms -> 14.240 ms` (`0.742 -> 0.784 GB/s`) | **-5.03%** |
| `shell.c` | 15 | `0.9641` (`0.9545..0.9854`) | `0.9692` (`0.9574..0.9895`) | `0.9589` (`0.9539..0.9870`) | `3.591 ms -> 3.492 ms` | **-3.59%** |
| `sqlite3.c` | 25 | `0.9818` (`0.9716..0.9898`) | `0.9856` (`0.9741..0.9961`) | `0.9787` (`0.9740..0.9901`) | `9.314 ms -> 9.152 ms` (`1.021 -> 1.039 GB/s`) | **-1.80%** |
| `musl_batch` (1336u) | 7 | `1.0005` (`0.9957..1.0041`) | `0.9934` (`0.9901..1.0000`) | `0.9953` (`0.9864..1.0032`) | `28.603 ms -> 28.519 ms` | **-0.36%** |

## Hardware Counters & Stage Breakdown (`final_hw_counters.txt`, `final_perf_stages.txt`, `final_census.txt`)

- **`raddbg_main.c` cold `buster-wf-cc-p0` (`--perf-reps 3`) & `--perf-stages 3`:**
  - Cold wall: `38.985 ms -> 36.788 ms` (`0.911 -> 0.965 GB/s`, `-5.64%`); page faults `4,484 -> 4,246` (`-238`), RSS `69,372 KB -> 68,448 KB` (`-924 KB`).
  - Cold user cycles: `183.72 M -> 172.17 M` (`-11.55 M`, `-6.29%`); kernel cycles `29.94 M -> 28.90 M` (`-1.04 M`); instructions `585.86 M -> 539.61 M` (**`-46.25 M`**, `-7.89%`); branch misses `1,503.3 K -> 1,466.6 K` (`-36.7 K`).
  - `--perf-stages 3` uninstrumented: `32.205 ms (172.777 M cyc) -> 29.907 ms (160.026 M cyc)` (**`-7.14%` wall / `-7.38%` cyc**).
  - `PP` stage: **`32.732 M -> 23.403 M` cycles (`-9.33 M`, `-28.50%`)**, `117.936 M -> 74.044 M` insns (**`-37.22%`**), `20.708 M -> 13.130 M` branches (`-36.6%`), `273.20 K -> 245.91 K` bmiss (`-27.3 K`), `51.194 M -> 31.685 M` L1D loads (`-38.1%`), `958.60 K -> 804.46 K` L1D misses (`-16.1%`), `3.499 M -> 2.358 M` Op-Cache misses (`-32.6%`), `55.409 M -> 34.509 M` backend stalls (`-37.7%`).
  - `LEX` stage also improved `27.351 M -> 26.400 M` (`-3.48%`, `-2.95 M` insns) via AVX-512 whitespace-run skipping in macro body parsing and eliminating eager `>2048 B` macro parsing during define/replay.
  - Census Prosser fallbacks (`slow_prosser`): **`2,204 -> 348`** (**`-84.2%`**).
- **`sqlite3.c` cold `buster-wf-cc-p0` (`--perf-reps 5`) & `--perf-stages 5`:**
  - Cold wall: `9.236 ms -> 9.051 ms` (`1.029 -> 1.050 GB/s`); user cycles `46.77 M -> 45.66 M` (`-1.11 M`, `-2.37%`); instructions `106.78 M -> 104.47 M` (`-2.31 M`, `-2.16%`); branch misses `715.5 K -> 708.4 K` (`-7.1 K`).
  - `--perf-stages 5` uninstrumented: `8.692 ms (45.804 M cyc) -> 8.321 ms (44.607 M cyc)` (**`-4.27%` wall / `-2.61%` cyc**).
  - `PP` stage: **`6.147 M -> 5.366 M` cycles (`-0.78 M`, `-12.71%`)**, `12.689 M -> 10.602 M` insns (**`-16.45%`**), `2.212 M -> 1.689 M` branches (`-23.6%`), `78.44 K -> 77.36 K` bmiss, `212.89 K -> 149.53 K` L1D misses (**`-29.8%`**), `0.831 M -> 0.646 M` Op-Cache misses (`-22.3%`), `9.487 M -> 6.107 M` backend stalls (**`-35.6%`**).
  - Census Prosser fallbacks (`slow_prosser`): **`191 -> 2`** (**`-99.0%`**).

## Code Size (`final_nm.txt`, Production Static `buster-wf-cc-p0`)

- **Total `wf_pp_*` `.text`:** `141,335 B -> 129,428 B` (**`-11,907 B` / `-8.4%`**).
- **Hot expander `wf_pp_expand_raw_to_tile`:** **`2,492 B`** (`0x9bc`, `< 6 KB` budget), **0** `__stack_chk_fail` stack canaries, **0** regular-ABI callees (all 12 call sites are `preserve_most` / `preserve_all`).
- **Deleted / collapsed monolithic base functions:**
  - `wf_pp_phase2_slow_stop_cold`: `12,975 B -> 1,007 B` (`-92.2%`)
  - `wf_pp_expand_stream_cold`: `14,937 B -> 7,473 B` (`-50.0%`)
  - Deleted entirely: `wf_pp_expand_tile_slow_cold` (`12,759 B`), `wf_pp_try_flatten_func_cold` (`9,400 B`), `wf_pp_exec_paste_template_cold` (`6,568 B`), `wf_pp_expand_tile_phase2_cold` (`4,893 B`), `wf_pp_exec_paste_template_stream_cold` (`4,036 B`), `wf_pp_classify_plain_body_cold` (`2,745 B`), `wf_pp_try_cache_flat_obj_cold` (`2,574 B`), `wf_pp_classify_func_d2_cold` (`1,710 B`).
- **New compact bytecode + streaming functions:** `wf_pp_exec_mac_soa` (`7,031 B`), `wf_pp_compile_tmpl_cold` (`6,810 B`), `wf_pp_compile_tmpl_complex_cold` (`17,594 B`, cold one-time compiler), `wf_pp_expand_xlist_soa_cold` (`4,211 B`), `wf_pp_exec_paste_bc_cold` (`2,521 B`), `wf_pp_tag7_burst_cold` (`2,133 B`), `wf_pp_exec_xlist1_cold` (`1,542 B`), `wf_pp_tag8_patch_fast` (`831 B`), `wf_pp_expand_tile` (`546 B`).

## Honest Scope vs `#5101` Issue Targets & `#5181`

- Compared to the partial `#5181` PR (`sqlite3 -0.24%`, `raddbg -0.83%`, `raddbg` PP `+1.5%`), this implementation delivers **7.5x larger cold speedup on `sqlite3.c` (`-1.80%`)** and **6.2x larger cold speedup on `raddbg_main.c` (`-5.15%`, PP `-28.50%`)**, while beating baseline on all 7 corpora across all 3 placements.
- The aspirational cycle targets in `#5101` (`sqlite3` PP `<= 2.5–3.0 M`, `raddbg` PP `<= 15–18 M`) remain below the measured hardware floor of the current SoA tile pipeline: on `sqlite3.c`, PP still streams 681 K tokens into a 245 KB output tile (~53 K write-allocate RFO cache lines), takes 77.4 K branch misses on dense macro-tag/token boundaries, and performs 758 lazy macro parses + 583 one-time template compiles (`~0.8 M` cycles); on `raddbg_main.c`, PP expands 2.88 M tokens with 1,955 lazy parses and 1,588 template compiles.

## Refuted Directions Measured on 9700X

1. **Sub-tile caps `< 49,152` (`512`, `1024`, `2048`, `16384`):** Smaller sub-tiles thrashed Zen 5's Op-Cache and L1I across `LEX -> INTERN -> PP` transitions (`OC_MISS 7.84 M -> 6.42 M` on `sqlite3.c`). A single 49,152-token raw pass (`alt -> tile`, zero `detach_tail`) beat `2048` and `16384` across `sqlite3.c`, `raddbg_main.c`, and `shell.c`.
2. **`if (n <= 16u)` branch around literal-run copy in `wf_pp_expand_raw_to_tile`:** Macro-bearing 64-token windows split roughly 50/50 around 16 tokens (`+10.3 K` bmiss on `sqlite3.c`, `+17.5 K` on `raddbg_main.c`). Unconditional 32-token AVX-512 copy + rare `n > 32u` loop won cleanly.
3. **512-entry `mac_l1` cache / 2-hop `macro_of_ident -> mac_fast` lookup / 8-way `if/else if` tag chain:** Direct 1-load `mac_fast_id[mac_id]` hoisted before the literal-run copy + `switch (tag)` jump table + `do { ... } while (m_left != 0u)` post-loop tail copy beat all three.
4. **Blind `cm = 8` streaming for all `>64`-tok `WF_MAC_OBJECT`s:** Regressed `raddbg_main.c` (`+3.5 M` insns) by losing `cm = 5` flat caching on reusable objects; selectively routing only X-list `WF_MAC_OBJECT`s (`tok_count > 32u` starting with `X(`) into hoisted `wf_pp_expand_xlist_soa_cold` turned it into a `-2.0 M` cycle / `-7.9 M` insn win.
5. **O(`ident_count`) `memset(mac_fast_id, 0, ...)` on preamble restore & scatter loop on warm reset:** Regressed `musl_batch` (1,336 small units) by `+2.81%` (`~86 MB` of redundant `memset` across ~900 restores). Incremental `mac_fast_id` sync on `WF_PT_MAC_FAST`/`WF_PT_MAC_OF_IDENT` restore + `WfPredefSnap.mac_fast_id` `memcpy` + `< 4 KB` root-file in-place gating swung `musl_batch` by `-3.17%` to `-0.36%`.

## Files

- `host_snapshot.txt`: `benchpress` OS, kernel, clang 23.1.4 version, CPU/SMT topology snapshot
- `final_wf_gates.txt`: 9/9 `wf_gates` PASS transcript (`37.10s`)
- `final_build_cg.txt`: `./build.sh --config Release`, `check-call-graph`, `test-call-graph` PASS log
- `final_bitid.txt`: bit-identical `.o` verification across all 7 targets
- `final_nm.txt`: `nm -S` breakdown (`base` vs `head`), placement address verification, zero-canary/ABI call check
- `final_paired_7corpora.txt`: 3-placement paired cold `wf_bench` summary across all 7 corpora
- `final_paired_raw.txt`: full per-round raw samples for all 7 corpora x 3 placements
- `final_perf_stages.txt`: non-multiplexed `--perf-stages` (`base` vs `head`) on `sqlite3.c` and `raddbg_main.c`
- `final_hw_counters.txt`: `wf_bench --perf-reps` cold HW counters (`base` vs `head`) on `sqlite3.c` and `raddbg_main.c`
- `final_census.txt`: `--census` macro-stop comparison (`base` vs `head`) on `sqlite3.c` and `raddbg_main.c`
