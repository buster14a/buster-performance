# Wavefront #5489 — Locked GO Mechanism M6 Verification (2026-12-19)

Raw measurement, gate, parity, section-size, and 4-PMC hardware-counter receipts for
implementing locked `GO` mechanism **M6** from census
[wavefront-5489-pp-bucket-d-census-2026-12-18](../wavefront-5489-pp-bucket-d-census-2026-12-18/README.md)
(`95368fea8`) on `buster14a/buster#5489` (PR #5507).

## Provenance

- **Host:** `benchpress` — AMD Ryzen 7 9700X, Linux `6.18.50-2-lts`, `taskset -c 2`, SMT sibling `cpu10` offline (`online=0`), governor `performance`, `THROTTLE=0`, per-command `~/buster-fast-bench/exclusive.sh` lock holds.
- **Compiler:** Pinned CI Clang `23.1.4` (`7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`), `-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror`, linked statically as `buster-wf-cc` (`-static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start`) with `tools/wavefront/wf_pad.c` (`WF_PAD_BYTES={0,1040,2096}`).
- **Base commit (`origin/main`):** `8750b16e449257b0c5149062126446fc64707897`
- **Head commit (`issue5489_locked_go_mechanism_m6`, PR #5507):** `2edbadc05faca453eed12249fc943d95b5353e64`
- **Scope:** Strictly lower half of `src/buster/compiler/c_wavefront_pp.c` (original lines `L16066–20409`) plus C17 variadic/wrapper torture coverage in `tests/wavefront/values/pp_tmpl.c` and `tests/wavefront/values/pp_tmpl_main.c`.

## Section Sizes (`readelf -SW wf_cc.o`) and Static Checks

| Section | `base` (B) | `head` (B) | Delta (B) |
|---|---:|---:|---:|
| `.text` | 89,275 | 89,275 | **+0** |
| `.text.wf_hot_fe` | 18,906 | 18,906 | **+0** |
| `.text.wf_hot_be` | 10,455 | 10,455 | **+0** |
| `.text.wf_hot_enc` | 3,509 | 3,509 | **+0** |
| `.text.wf_warm_be` | 27,683 | 27,683 | **+0** |
| `.text.wf_cold` | 13,571 | 13,571 | **+0** |
| `.text.wf_cold_tail` | 198 | 198 | **+0** |
| `.text.wf_warm_fe` | 230,323 | 232,067 | +1,744 |
| `.text.unlikely.` | 348,639 | 356,965 | +8,326 |

- `nm -u head_wf_cc.o` vs `tools/wavefront/wf_cc_glibc.allow`: **0 unexpected symbols (PASS)**
- `build.sh check-call-graph --config Release`: **0 cycles** on `wf_cc.ll` and `wf_driver.ll` (`call_graph.c` untouched)
- `single_return check`: **0 functions break the rule**
- `style check tools/ci/style-allowed.txt`: **0 failures, 0 entries the allowlist could lower**
- `dco audit`: **2 signed, 0 missing, 0 findings**

## Correctness, Parity, and `wf_gates`

- **Exact `.o` SHA-256 parity across all 7 corpora:** **`1,374 / 1,374` bit-identical (`fail=0`)** (`sqlite3` 1, `shell` 1, `lua` 33, `musl` 1,336, `radbin` 1, `lnk` 1, `raddbg` 1; runtime delta = `0.00%`, `<= 2%` gate satisfied identically).
- **Full `wf_gates` (9/9 PASS, tree-built `buster-ld`):**
  - `build`: PASS (`34.45s`)
  - `self`: PASS (`12.17s`, including new `pp_va_spec` and `pp_cm3_wrappers` value fixtures at all 65 tile targets vs Clang)
  - `tile`: PASS (`0.19s`)
  - `ctest`: PASS (`0.34s`, `220/220` single==batch, link+run==expected)
  - `sqlite`: PASS (`1.30s`, sys0 + cli14 byte-equal vs clang `-O0`)
  - `lua`: PASS (`0.49s`, 33 units × 3 link orders × 5 scripts byte-equal)
  - `musl`: PASS (`0.10s`, `1,336/1,336` compiled, batch==single + run set PASS)
  - `rad`: PASS (`6.10s`, 5/5 unity builds + `raddbg-assets` + 8/8 official RAD tests byte-equal)
  - `san`: PASS (`0.57s`, ASan + UBSan + `BUSTER_WF_CHECK_LABELS`)

## Prosser Fallback Reduction (`buster-wf --census`)

| Corpus | `base` `slow_prosser` | `head` `slow_prosser` | Delta | Notes |
|---|---:|---:|---:|---|
| `musl` (1,336) | 515 | **0** | **-515 (-100.0%)** | `__syscall`/`syscall`/`syscall_cp`/`OFFS` (`va_spec`), `FORCE_EVAL` (self-id), `tre_bt_mem_*` (alias) |
| `raddbg` | 348 | **206** | **-142 (-40.8%)** | `lane_range`/`DumpSubset` (inert func), `stbi__errpuc`/`pf` (blue-paint), `RDIM_*` (self-id/alias) |
| `radbin` | 203 | **107** | **-96 (-47.3%)** | Same clean wrappers & aliases |
| `lnk` | 298 | **207** | **-91 (-30.5%)** | Same clean wrappers & aliases |
| `lua` (33) | 54 | **29** | **-25 (-46.3%)** | `lua_writestring*`/`readline` (`stderr`/`stdout`/`stdin`), `setobj2*` aliases |
| `shell` | 2 | **0** | **-2 (-100.0%)** | `stderr` self-identity (+38 stops upgraded `flat8 -> plain`) |
| `sqlite3` | 2 | 2 | 0 | **Bit-for-bit identical** macro plan histogram |

## 3-Placement Cold `wf_bench --pair` (`#5266` After-Itself Medians, `reps=21`, `repeat=2`)

| Corpus | `pad=0` (`base -> head`, ratio) | `pad=1040` (`base -> head`, ratio) | `pad=2096` (`base -> head`, ratio) | 3-Placement Median Ratio |
|---|---|---|---|---:|
| **`musl` (1,336)** | `24.802 -> 24.255 ms` (**0.9780**, `-2.20%`) | `24.828 -> 24.117 ms` (**0.9714**, `-2.86%`) | `24.742 -> 24.146 ms` (**0.9759**, `-2.41%`) | **0.9759 (-2.41%)** |
| **`radbin`** | `9.030 -> 8.976 ms` (**0.9940**, `-0.60%`) | `9.016 -> 8.973 ms` (**0.9951**, `-0.49%`) | `9.069 -> 8.957 ms` (**0.9878**, `-1.22%`) | **0.9940 (-0.60%)** |
| **`raddbg`** | `33.252 -> 33.098 ms` (**0.9954**, `-0.46%`) | `33.305 -> 33.244 ms` (**0.9982**, `-0.18%`) | `34.609 -> 34.368 ms` (**0.9930**, `-0.70%`) | **0.9954 (-0.46%)** |
| **`lua` (33)** | `7.708 -> 7.681 ms` (**0.9965**, `-0.35%`) | `7.702 -> 7.691 ms` (**0.9986**, `-0.14%`) | `7.747 -> 7.680 ms` (**0.9913**, `-0.87%`) | **0.9965 (-0.35%)** |
| **`lnk`** | `11.527 -> 11.488 ms` (**0.9967**, `-0.33%`) | `11.527 -> 11.508 ms` (**0.9984**, `-0.16%`) | `11.588 -> 11.488 ms` (**0.9914**, `-0.86%`) | **0.9967 (-0.33%)** |
| **`shell`** | `3.180 -> 3.187 ms` (`1.0022`, `+0.22%`) | `3.184 -> 3.184 ms` (**1.0000**, `0.00%`) | `3.201 -> 3.172 ms` (**0.9909**, `-0.91%`) | **1.0000 (0.00%)** |
| `sqlite3` | `8.392 -> 8.407 ms` (`1.0019`, `+0.19%`) | `8.398 -> 8.428 ms` (`1.0035`, `+0.35%`) | `8.431 -> 8.408 ms` (**0.9974**, `-0.26%`) | `1.0019 (+0.19%)` |

## Cold 3×4-PMC `perf stat -j -r 9` (`<= 4` PMCs/pass, `100.00%` on 42/42 JSONs, `THROTTLE=0`, `pad=0`)

| Corpus | `cycles:u` Δ | `%` | `instructions:u` Δ | `bmiss:u` Δ | `L1I miss:u` Δ | `L2DC` (`0x64/0x08`) Δ | `OC_MISS:u` Δ | `cycles:k` Δ |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| **`musl` (1,336)** | **`-3,006,967`** | **`-2.67%`** | **`-7,056,382`** | **`-46,114`** | **`-127,161`** | `+20,950` | **`-351,450`** | **`-2,839`** |
| **`raddbg`** | **`-1,164,953`** | **`-0.74%`** | **`-1,713,090`** | **`-5,623`** | **`-14,686`** | **`-3,273`** | **`-115,509`** | **`-102,687`** |
| **`radbin`** | **`-290,194`** | **`-0.70%`** | **`-1,565,633`** | **`-1,530`** | **`-4,992`** | **`-1,806`** | **`-40,503`** | **`-68,176`** |
| **`lua` (33)** | **`-141,850`** | **`-0.36%`** | **`-129,369`** | **`-4,226`** | `+10,253` | **`-919`** | `+72,739` | **`-103,516`** |
| **`shell`** | **`-124,561`** | **`-0.81%`** | **`-31,683`** | `+1,046` | `+499` | `+279` | `+37,063` | **`-1,641`** |
| **`lnk`** | **`-27,683`** | **`-0.05%`** | **`-1,298,483`** | **`-728`** | **`-2,205`** | **`-201`** | `+22,208` | **`-43,089`** |
| `sqlite3` | `+86,006` | `+0.20%` | `+701` (`+0.0007%`) | `+2,286` | `+11` | **`-993`** | `+91,966` | `+41,561` |

## Contents

- `commits.txt` — exact `base` and `head` commit SHAs
- `logs/` — `host_provenance.txt`, `readelf_{base,head}_wf_cc.txt`, `section_diff.txt`, `nm_{base,head}_p{0,1040,2096}.txt`, `head_wf_cc_undef.txt`, `wf_bench_selftest.txt`, `throttle_check.txt`, `single_return.txt`, `style.txt`, `dco_audit.txt`, `git_diff_stat.txt`, `pp_diff_hunks.txt`
- `parity/` — `parity_1374.txt`, `sha256_{base,head}_{lua,musl}.txt`, `census_<corpus>_{base,head}.{txt,json}`
- `gates/` — `gate_{build,self,tile,ctest,sqlite,lua,musl,rad,san}.log`
- `raw/` — `pair_<corpus>_p{0,1040,2096}.{txt,raw}`
- `perf/` — `perf_<corpus>_{base,head}_p0_pass{1,2,3}.json`
- `scripts/` — exact scripts run on `benchpress`
- `SHA256SUMS` — SHA-256 checksums of all files in this directory
