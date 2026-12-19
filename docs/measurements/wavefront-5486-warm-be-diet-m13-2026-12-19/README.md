# Wavefront #5486 Qualification: `.text.wf_warm_be` Diet, `M#13` Cached SysV ABI Plan & Top-3 `FUNC_BODY` Cold-Escape Splits

- **Issue:** `buster14a/buster#5486` (Part of `#4961`, Roadmap `#5219`, `#5491` handoff `M#13` + `0 B`-`hot_be` cleanups)
- **Contract:** `0C` — strictly single-threaded, cold fresh process, full C17 conformance, **`1,374/1,374` bit-for-bit identical `.o` outputs**, runtime-quality gate (`<= 2%`) trivially `0.00%` by identity.
- **Host / Toolchain (`provenance.txt`):** `benchpress` (AMD Ryzen 7 9700X, Zen 5), Linux `6.18.50-2-lts`, CPU 2 pinned, SMT sibling `cpu10=0`, `governor=performance`, CI Clang `23.1.4` (`7a941dfb2877`), baseline `origin/main` @ `f94fda5da`, candidate `l5d`.
- **Gate Hygiene:** `100.00%` `perf stat` running share (`<= 4` HW PMCs per pass), `PERF_RECORD_THROTTLE=0` across all 4 Zen 5 LBR captures, `GLIBC_ALLOWLIST_CLEAN` (`nm -u wf_cc.o`), `single_return` (0 violations), `style` (0 failures), and all **9/9 `wf_gates`** (`build`, `self`, `tile`, `ctest` 220/220, `sqlite` sys0+cli14, `lua` 33u x 3 link orders x 5 scripts, `musl` 1,336u + run set, `rad` 5/5 unity + 8/8 official tests, `san` ASan+UBSan + label check) PASS.

## 1. Code-Size Budget (`readelf -SW wf_cc.o`, CI Clang 23.1.4)

| Section / Symbol | Baseline (`f94fda5da`) | Candidate (`l5d`) | Delta | `#5486` Gate |
| --- | ---: | ---: | ---: | --- |
| `.text.wf_hot_be` | `10,455 B` | **`10,458 B`** | `+3 B` | `<= 10,500 B` **PASS** |
| `.text.wf_warm_be` | `27,795 B` | **`17,865 B`** | **`-9,930 B` (`-35.7%`)** | `<= 18,000 B` **PASS** |
| **`.text.wf_hot_be + .text.wf_warm_be`** | **`38,250 B`** (`37.4 KiB`) | **`28,323 B`** (`27.7 KiB`) | **`-9,927 B` (`-26.0%`)** | **`<= 28,672 B` (`28.0 KiB`) PASS (`+349 B` margin)** |
| `wf_eval_call_reg_warm` | `7,940 B` | **`1,781 B`** | **`-6,159 B` (`-77.6%`)** | `<= 1,800 B` **PASS** |
| `wf_emit_call_full_cold` | `5,356 B` | **`3,941 B`** | **`-1,415 B` (`-26.4%`)** | Compacted |
| `.text.wf_hot_enc` | `3,509 B` | `3,509 B` | `+0 B` | Unchanged |
| `.text.wf_hot_fe` | `18,906 B` | `18,906 B` | `+0 B` | Unchanged |

## 2. 9700X Paired Cold 3-Placement Qualification (`25 pairs × 3 placements`, `#5266`, `minRun = 100.0%`)

Ratios `< 1.0000` are faster (`l5d / base`). Every PMC pass used `<= 4` HW counters with `minRun = 100.0%`.

| Corpus | `p0` self | `p1040` self | `p2096` self | **3p GeoMean (self)** | `p0` other | `p1040` other | `p2096` other | `cyc_u` (`p0`) | `ins` (`p0`) | `bmiss` (`p0`) | `L1I` (`p0`) | `OC` (`p0`) | `FE` (`p0`) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| **`lnk`** | `0.9886` | `0.9900` | `0.9928` | **`0.9905`** (`-0.95%`, 3/3) | `0.9884` | `0.9907` | `0.9930` | **`-0.79 M`** (`-1.44%`) | `-0.66 M` | `-7.3 K` | `-65.5 K` | `-0.38 M` | `-5.0 M` |
| **`raddbg`** | `0.9884` | `0.9912` | `0.9948` | **`0.9915`** (`-0.85%`, 3/3) | `0.9901` | `0.9924` | `0.9954` | **`-2.40 M`** (`-1.53%`) | `-2.13 M` | `-17.8 K` | `-93.3 K` | `-1.05 M` | `-12.7 M` |
| **`radbin`** | `0.9906` | `0.9928` | `0.9957` | **`0.9930`** (`-0.70%`, 3/3) | `0.9890` | `0.9940` | `0.9946` | **`-0.68 M`** (`-1.63%`) | `-0.44 M` | `-5.3 K` | `-61.1 K` | `-0.18 M` | `-3.0 M` |
| **`shell`** | `0.9949` | `0.9990` | `0.9962` | **`0.9967`** (`-0.33%`, 3/3) | `0.9950` | `0.9975` | `0.9973` | **`-0.09 M`** (`-0.59%`) | `+0.16 M` | `-2.6 K` | `-24.0 K` | `+0.01 M` | `-0.6 M` |
| **`musl1336`** | `0.9946` | `0.9989` | `0.9995` | **`0.9977`** (`-0.23%`, 3/3) | `0.9959` | `1.0017` | `1.0018` | **`-0.24 M`** (`-0.22%`) | `-0.52 M` | `-8.4 K` | `-61.5 K` | `-0.81 M` | `-6.6 M` |
| **`sqlite3`** | `0.9959` | `0.9993` | `1.0006` | **`0.9986`** (`-0.14%`, 2/3) | `0.9968` | `1.0014` | `1.0023` | **`-0.28 M`** (`-0.65%`) | `+0.36 M` | `-7.5 K` | `-43.1 K` | `+0.02 M` | `-0.7 M` |
| **`lua33`** | `0.9986` | `1.0025` | `1.0054` | `1.0022` (`+0.22%`, 1/3) | `0.9966` | `1.0038` | `1.0042` | **`-0.13 M`** (`-0.33%`) | `+0.04 M` | `-3.3 K` | `-8.9 K` | `-0.10 M` | `+0.3 M` |

- **18/21** corpus × placement cells win on `after itself`; **6/7** corpora win on 3-placement geomean (`lua33` neutral `+0.22%` wall, `-0.13 M` `cyc_u` at `p0`).
- **7/7** corpora reduce `cycles:u`, `branch-misses:u`, and `L1-icache-load-misses:u` at `p0`.

## 3. Zero-Skid Zen 5 LBR Verification (`PERF_RECORD_THROTTLE=0`, `cycles:u -b`, `raddbg`)

| Target Symbol | Baseline (`base`) | Candidate (`l5d`) | Delta |
| --- | ---: | ---: | --- |
| `wf_eval_call_reg_warm` | `1.54%` | **`0.95%`** | **`-38%`** (`M#13` cached SysV ABI plan + `-77.6%` size) |
| `wf_emit_call_full_cold` | `0.81%` | **`0.59%`** | **`-27%`** (`sret` `ret_plan` cache + cold outlining) |
| `wf_lower_local_decl_loop_cold` | `0.72%` | **`< 0.30%`** (out of top 50) | **`> -58%`** (Split A `for`-init + Split B `{0}` zero-brace) |
| `wf_eval_expr` (`.text.wf_hot_be`) | `10.99%` | **`10.44%`** | **`-0.55 pp`** (lower L1I / Op-Cache contention) |

## 4. Key Ablation Lessons (Documented)

- **`M#23` (reverted):** Unconditional speculative store in `wf_emit_load_lval` inflated retired instructions by `+0.7–1.2 M` for negligible bmiss relief (`0.4–0.8 K`).
- **`M#17` (guarded with `if (widen64)`):** Unconditional speculative mop write in `wf_load_widen_warm` doubled its retired instructions on `sqlite3` (`+0.59 M` insns) due to `eng->mop_count` store-forwarding traffic when `widen64 == false`; guarding with `if (widen64)` preserved branchless widening while cutting `-0.24 M` to `-0.58 M` instructions across corpora (`raddbg` `cyc_u` dropped to `-2.40 M`..`-2.75 M`).
- **`wf_emit_incdec_warm` (`564 B`) & `wf_emit_branch_if_false` (`107 B`):** Keeping both loop-hot helpers inside `.text.wf_warm_be` (`28,323 B <= 28,672 B`) avoided two `.text.unlikely.` bounces per `for` loop and outperformed evicting `wf_emit_incdec_warm` (`27,725 B`) across all 7 corpora.

## 5. Inventory

- `provenance.txt`, `glibc_allowlist.txt`, `SHA256SUMS`
- `sections_base.txt`, `sections_l5d.txt`, `syms_hot_warm_base.txt`, `syms_hot_warm_l5d.txt`
- `parity_1374_sha256.tsv` (`1,374 / 1,374` exact SHA-256 `.o` parity receipt)
- `wf_gates_{build,self,tile,ctest,sqlite,lua,musl,rad,san}.log` (all 9 gates PASS)
- `bench/{sqlite3,shell,lnk,radbin,raddbg,lua33,musl1336}_p{0,1040,2096}.{tsv,txt}` + `_perf{A,B}_{base,l5d}.json`
- `lbr/{throttle_check.txt,{raddbg,sqlite3}_{base,l5d}_{top50,lbr_edges30}.txt,{raddbg,sqlite3}_{base,l5d}_rec.err}`
- `scripts/{bench_pair.sh,print_pmc.py}`
