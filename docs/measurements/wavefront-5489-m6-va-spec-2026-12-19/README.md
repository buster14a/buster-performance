# Wavefront #5489 — Locked GO Mechanism M6 Verification (2026-12-19)

Raw measurement, gate, parity, section-size, and 4-PMC hardware-counter receipts for
implementing locked `GO` mechanism **M6** from census
[wavefront-5489-pp-bucket-d-census-2026-12-18](../wavefront-5489-pp-bucket-d-census-2026-12-18/README.md)
(`95368fea8`) on `buster14a/buster#5489`.

## Provenance

- **Host:** `benchpress` — AMD Ryzen 7 9700X, Linux `6.18.50-2-lts`, `taskset -c 2`, SMT sibling `cpu10` offline (`online=0`), governor `performance`, `THROTTLE=0`, per-command `~/buster-fast-bench/exclusive.sh` lock holds.
- **Compiler:** Pinned CI Clang `23.1.4` (`7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`), `-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror`, linked statically as `buster-wf-cc` (`-static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start`) with `tools/wavefront/wf_pad.c` (`WF_PAD_BYTES={0,1040,2096}`).
- **Base commit (`origin/main`):** `8750b16e449257b0c5149062126446fc64707897`
- **Head commit (`issue5489_locked_go_mechanism_m6`):** `a73e68c1025ad77ba139e75da3f3f8a4237973e5`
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
| `.text.wf_warm_fe` | 230,323 | 232,003 | +1,680 |
| `.text.unlikely.` | 348,639 | 357,281 | +8,642 |

- `nm -u head_wf_cc.o` vs `tools/wavefront/wf_cc_glibc.allow`: **0 unexpected symbols (PASS)**
- `single_return check`: **0 functions break the rule**
- `style check tools/ci/style-allowed.txt`: **0 failures, 0 entries the allowlist could lower**
- `dco audit`: **1 signed, 0 missing, 0 findings**

## Correctness, Parity, and `wf_gates`

- **Exact `.o` SHA-256 parity across all 7 corpora:** **`1,374 / 1,374` bit-identical (`fail=0`)** (`sqlite3` 1, `shell` 1, `lua` 33, `musl` 1,336, `radbin` 1, `lnk` 1, `raddbg` 1; runtime delta = `0.00%`, `<= 2%` gate satisfied identically).
- **Full `wf_gates` (9/9 PASS, tree-built `buster-ld`):**
  - `build`: PASS (`34.43s`)
  - `self`: PASS (`12.11s`, including new `pp_va_spec` and `pp_cm3_wrappers` value fixtures at all 65 tile targets vs Clang)
  - `tile`: PASS (`0.19s`)
  - `ctest`: PASS (`0.34s`, `220/220` single==batch, link+run==expected)
  - `sqlite`: PASS (`1.29s`, sys0 + cli14 byte-equal vs clang `-O0`)
  - `lua`: PASS (`0.48s`, 33 units × 3 link orders × 5 scripts byte-equal)
  - `musl`: PASS (`0.11s`, `1,336/1,336` compiled, batch==single + run set PASS)
  - `rad`: PASS (`6.11s`, 5/5 unity builds + `raddbg-assets` + 8/8 official RAD tests byte-equal)
  - `san`: PASS (`0.56s`, ASan + UBSan + `BUSTER_WF_CHECK_LABELS`)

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
| **`musl` (1,336)** | `24.855 -> 24.209 ms` (**0.9740**, `-2.60%`) | `24.750 -> 24.322 ms` (**0.9827**, `-1.73%`) | `24.806 -> 24.319 ms` (**0.9804**, `-1.96%`) | **0.9804 (-1.96%)** |
| **`radbin`** | `9.049 -> 8.983 ms` (**0.9927**, `-0.73%`) | `9.012 -> 8.981 ms` (**0.9965**, `-0.35%`) | `9.041 -> 9.001 ms` (**0.9955**, `-0.45%`) | **0.9955 (-0.45%)** |
| **`lnk`** | `11.532 -> 11.499 ms` (**0.9971**, `-0.29%`) | `11.530 -> 11.501 ms` (**0.9975**, `-0.25%`) | `11.538 -> 11.531 ms` (**0.9994**, `-0.06%`) | **0.9975 (-0.25%)** |
| **`raddbg`** | `33.450 -> 33.362 ms` (**0.9974**, `-0.26%`) | `33.396 -> 33.322 ms` (**0.9978**, `-0.22%`) | `33.483 -> 33.423 ms` (**0.9982**, `-0.18%`) | **0.9978 (-0.22%)** |
| `shell` | `3.187 -> 3.189 ms` (`1.0005`, `+0.05%`) | `3.186 -> 3.193 ms` (`1.0022`, `+0.22%`) | `3.197 -> 3.192 ms` (`0.9985`, `-0.15%`) | `1.0005 (+0.05%)` |
| `lua` (33) | `7.715 -> 7.733 ms` (`1.0024`, `+0.24%`) | `7.715 -> 7.715 ms` (`1.0000`, `+0.00%`) | `7.748 -> 7.752 ms` (`1.0006`, `+0.06%`) | `1.0006 (+0.06%)` |
| `sqlite3` | `8.416 -> 8.423 ms` (`1.0008`, `+0.08%`) | `8.397 -> 8.426 ms` (`1.0034`, `+0.34%`) | `8.413 -> 8.442 ms` (`1.0034`, `+0.34%`) | `1.0034 (+0.34%)` |

## Cold 3×4-PMC `perf stat -j -r 9` (`<= 4` PMCs/pass, `100.00%` on 42/42 JSONs, `THROTTLE=0`, `pad=0`)

| Corpus | `cycles:u` Δ | `%` | `instructions:u` Δ | `bmiss:u` Δ | `L1I miss:u` Δ | `L2DC` (`0x64/0x08`) Δ | `OC_MISS:u` Δ | `cycles:k` Δ |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| **`musl` (1,336)** | **`-2,542,053`** | **`-2.27%`** | **`-7,042,401`** | **`-41,182`** | **`-131,480`** | **`-18,053`** | **`-249,665`** | **`-435,729`** |
| **`raddbg`** | **`-646,925`** | **`-0.41%`** | **`-1,725,122`** | **`-2,941`** | **`-35,440`** | **`-1,186`** | **`-94,315`** | **`-35,596`** |
| **`radbin`** | **`-308,187`** | **`-0.74%`** | **`-1,536,279`** | **`-173`** | **`-48,457`** | `+175` | **`-49,968`** | `+48,003` |
| **`lnk`** | **`-124,901`** | **`-0.23%`** | **`-1,281,536`** | `+667` | **`-32,618`** | `+222` | `+28,745` | **`-9,268`** |
| **`shell`** | **`-107,531`** | **`-0.70%`** | **`-34,497`** | `+1,120` | **`-17,816`** | `+58` | `+5,532` | `+18,132` |
| **`sqlite3`** | **`-52,945`** | **`-0.12%`** | `+1,002` (`+0.001%`) | `+2,524` | **`-26,728`** | `+978` | **`-18,187`** | **`-5,700`** |
| **`lua` (33)** | `+5,225` (`+0.01%`) | `+0.01%` | **`-108,588`** (`-0.12%`) | `+1,693` | **`-16,812`** | `+440` | `+37,151` | **`-79,161`** |

## Contents

- `commits.txt` — exact `base` and `head` commit SHAs
- `logs/` — `host_provenance.txt`, `readelf_{base,head}_wf_cc.txt`, `section_diff.txt`, `nm_{base,head}_p{0,1040,2096}.txt`, `head_wf_cc_undef.txt`, `wf_bench_selftest.txt`, `throttle_check.txt`, `single_return.txt`, `style.txt`, `dco_audit.txt`, `git_diff_stat.txt`, `pp_diff_hunks.txt`
- `parity/` — `parity_1374.txt`, `sha256_{base,head}_{lua,musl}.txt`, `census_<corpus>_{base,head}.{txt,json}`
- `gates/` — `gate_{build,self,tile,ctest,sqlite,lua,musl,rad,san}.log`
- `raw/` — `pair_<corpus>_p{0,1040,2096}.{txt,raw}`
- `perf/` — `perf_<corpus>_{base,head}_p0_pass{1,2,3}.json`
- `scripts/` — exact scripts run on `benchpress`
- `SHA256SUMS` — SHA-256 checksums of all files in this directory
