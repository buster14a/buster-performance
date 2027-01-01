# Trial #7195 Live Pad-0 Zen 5 Hardware Counters (`live-20270101T004243Z`)

> **STATUS: PAD-0 COUNTS COMPLETE; EIGHT-PLACEMENT TIMING SWEEPS STILL PENDING.**
> **SCOPE: COUNTS ONLY (ZERO TIMING SWEEPS IN THIS DATASET). ONE PLACEMENT (`pad 0`) ONLY — NO SPEED QUALIFICATION.**
> Matched paired-round bootstrap 95% CIs (`seed=20261231`, `B=10000`) describe resampling uncertainty **conditional on the 4 fixed non-reflink binary copies at this single placement (`pad 0`) only**; they do **NOT** bound layout, BPU, or cache-alignment variation across the 8 placements, nor do they qualify any arm as a speedup.
> **Contrast direction convention:** Every contrast `arm` vs `base` reports **`arm - base`** for differences (`+` means `arm` is higher than `base`, `-` means `arm` is lower than `base`) and **`(arm / base) - 1`** for percentages (`ratMed` = ratio of medians; `medRat` = median of same-round ratios). `cycles_total = cycles:u + cycles:k` is summed per sample BEFORE taking medians; `cycles:u` and `cycles:k` are reported separately.
> **Trial D (`D1v2`) is DIAGNOSTIC-ONLY** (its hot set grew from `24,145 B` to **`27,668 B`**: `+3,523 B` growth, **`+3,092 B` above the `24,576 B` / `24 KiB` gate limit**; unwaived FAIL, never shippable).
> **Series A `A1` (real unmodified forced capture) and `A2` (reflagged + fresh `wf_layout`, preserving real forced capture)** vs **`A1b`..`A6_dup`** (disposable non-SPMD capture-off / `buster-cc`) emit **DIFFERENT object bytes**; cross-group contrasts (`A1b vs A1`, `A1 vs A6`) are explicitly unqualified (`DIAGNOSTIC_NON_IDENTICAL_OBJ`).
> **Series `C-tiny` & `C-ctest220`:** Program-start counts; `C-ctest220` includes `wf_c_launch_timed` launcher overhead **RAW** (zero subtraction). No `-g` extrapolation; no steps 2..6.

## 0. Provenance, Host State, Lock Ledger & Measurement Clarifications

- **Frozen `buster` source everywhere:** `f52284f6477a5f5e152c898d10e7bf29f80410f1` (tree `ee0e46f44f4734fb1315e51768bea11fe3b11a1f`). All 19 distinct Release pad-0 binaries verified against `manifests/known-arms-registry.tsv` before and after all 42 count runs (`81/81` manifest-to-registry-to-postflight checks, `0` mismatches).
- **Target hardware (`benchpress`):** AMD Ryzen 7 9700X (Zen 5, `CPUID AuthenticAMD-26-44-0`), kernel `Linux benchpress 6.18.50-2-lts #1 SMP PREEMPT_DYNAMIC Tue, 08 Sep 2026 10:48:06 +0000 x86_64 GNU/Linux`, `GNU libc 2.44` (matching `minipc`), pinned exclusively to **CPU 2** with SMT sibling **CPU 10 offline** (`cpu10/online=0`), `nmi_watchdog=1`, `SOURCE_DATE_EPOCH=1700000000`.
- **Lock discipline (`live-20270101T004243Z/locks-ledger.tsv`):** Every individual command took its own short `EXCLUSIVE_OWNER=neon-7195` `~/buster-fast-bench/exclusive.sh` hold (never a lock across a series). ALL `M` cycles of each `(series, workload, group)` executed in **ONE** `wf_count_driver` invocation over the exact same 4 fixed non-reflink `/dev/shm` inodes. Note that ledger `dur_s` wall durations **include `exclusive.sh` lock wait/settle time**.
  - Total recorded holds: **57** (`54` `rc=0`: `11` Phase 0 + `4` Canary + `38` Main/Supplemental + `1` Postflight; **`3` preserved `rc=1` failed holds** `2-A-sqlite3-1000`, `2-B-shell-1000`, `2-B-sqlite3-1000` caused by bash's built-in read-only `$GROUPS` (`1000`) colliding with `${GROUPS:-G1,G2,G3,G4}` in `benchpress-counts-invocations.sh` — immediately cancelled, renamed to `COUNT_GROUPS`, failed hold logs preserved unmodified, zero partial data written, zero duplicate successful coordinates).
  - Successful live counter hold wall times (`42` datasets, incl. lock wait): min **1 s**, max **13 s**, sum **226 s** (all well below ~2 min; zero splits).
  - `exclusive.sh` log messages across all 57 holds (2 total): `0a-attr-G1` (`settle: 0.74 s (sync 0.24 s), quiet, last window 0.00 busy CPUs`) and `3-postflight-C` (`waiting for the 9700X, held by: 2027-01-01T00:50:00+00:00 root: drop the page cache and compact memory before the nightly window` — all 42 live counter holds finished by `00:49:52Z`, 8 s before the nightly job; postflight waited cleanly and passed `rc=0` at `00:50:03Z–00:50:05Z`).
- **Clarification 1 — Exact `shell.o` `+2,720 B` (`= 85 x 32 B`) Proof (`shell-path-length-and-env-proof.txt`):**
  - Only the `25` `shell.c` preflight rows differed between `minipc` and `benchpress` (`sqlite3` sweep/plain/`-O2`, `tiny_int_x.c`, and `ctest220` were byte-identical across hosts). The raw `benchpress_preflight_gen.py` output printed an inferred `DIFFERS_HOST_HEADERS` tag (preserved raw in `preflight/benchpress-preflight-summary.txt`), which was **NOT proof of header differences**.
  - Direct controlled proof on `minipc` (`shell-path-length-and-env-proof.txt`, frozen `A6 -O0`, `A1 -O0`, `D0 -O2`, `SOURCE_DATE_EPOCH=1700000000`) proves the exact cause: `minipc` passed a `36`-byte absolute path (`<MINIPC_INPUTS>/corpus/sqlite/shell.c`, `len=36`) while `benchpress` passed a `68`-byte absolute path (`<BP_INPUTS>/corpus/sqlite/shell.c`, `len=68`, `+32` bytes). `shell.c` expands `assert(...)` into **`85` embedded `__FILE__` string literals in `.rodata`** (`85 x 32 = +2,720 B`). Compiling with an independent `+32`-byte path on `minipc` reproduced the exact `+2,720 B` `.rodata` & file growth (`626,544 -> 629,264 B`, `626,576 -> 629,296 B`, `562,816 -> 565,536 B`) with byte-identical `.text`. Compiling on `minipc` inside a private `unshare -rm` mount namespace (zero host files touched) with the exact `benchpress` path spelling reproduced **all three `benchpress` object SHA-256s bit-for-bit** (`9383feb8...`, `66613ce9...`, `b6400e25...`). Host headers introduced zero byte difference. Within every target-host command, all arms share the identical path and flags.
- **Clarification 2 — Exact `perf stat` Child Environment vs Direct Warmup (`sanity/`, `shell-path-length-and-env-proof.txt`):**
  - Direct uncounted warmup (`sanity/direct-env.log`) saw **`4` env vars / `85` bytes**: `PATH=/usr/bin:/bin`, `LC_ALL=C`, `SOURCE_DATE_EPOCH=1700000000`, `BUSTER_SWEEP_PAD_0=xxxxxxxx`.
  - Inside `perf stat -vvv --no-scale` (`sanity/perf-attr-G{1..4}.log`), `perf` lengthened `PATH` to `/usr/lib/perf:/usr/bin:/usr/bin:/bin` (`+23 B`) and added `PREFIX=/usr` (`+12 B`) and `PERF_BUILDID_DIR=.debug` (`+24 B`), yielding **`6` env vars / `144` bytes (`+2` env pointers / `+59` bytes)** on all 4 sanity groups. We do **NOT** claim warmup Process 1 and counted Process 2 have identical environments; all counted arms in Process 2 go through the identical `perf` wrapper so counted-to-counted arms remain length-matched (with duplicate-arm controls in every series).
- **Phase 0b exact `benchpress` CPU-2 token censuses (`live-20270101T004243Z/census/` — identical to `minipc`):**
  - `sqlite3` sweep `-O0` (`-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION`): **`689,270`** (`146,539` file-scope + `542,731` func-body, `2,544` funcs)
  - `sqlite3` plain `-O0` (`-O0 -w -c -I...`, NO `-D`): **`702,364`** (`152,717` + `549,647`, `2,602` funcs)
  - `shell` `-O0`: **`199,255`** (`49,676` + `149,579`, `546` funcs)
  - `sqlite3` sweep `-O2` predefs: **`690,257`** (`147,526` + `542,731`, `2,544` funcs)
  - `shell` `-O2` predefs: **`200,428`** (`50,582` + `149,846`, `548` funcs)
- **Pre/Post validation & global offline verification (`wf_count_aggregate.py --meta` across ALL `42/42` datasets):**
  - Prevalidation (`preflight/series-c-preflight.tsv`) and postvalidation (`postflight/series-c-postflight.tsv`) ran as separate holds and matched bit-for-bit (`6/6` arms `220/220`, `sum_bytes=460,808`, `agg_sha256=de8d12cdbe9ba361...`, `--keep-last` `00220.c` `35ad35d02d8c9f95...`, `majflt=0`); `/dev/shm` clean (`0` `wf_cnt_*`).
  - Verified slots: **`8,964`** (`100%` `status=COMPLETE`, `postflight_ok=1`, zero duplicate/missing `(cycle, rot, pos)`, exact orthogonal copy/arm/position balance).
  - Running retention across all counters & all `8,964` slots: **`min_pcnt = 100.0%`, `max_pcnt = 100.0%`** (zero multiplexing).
  - `G3` exact per-sample L2 hardware conservation across all 10 `G3` datasets (**`2,056/2,056`** G3 slots): **`max |l2_diff| = 0.0`** (exact `ic_miss + dc_miss == ic_dc_miss_in_l2` on every individual sample; note that per-arm medians across separate columns need not sum identically).
  - Cross-group `G4` vs `G1` `instructions:u` repeatability: max `|G4 - G1|` is `<= 2.0` instructions on all 9 single-process 4-group workloads (`0.0` on `C-tiny`) and `4.5` instructions on `C-ctest220` (`220` child processes).
  - **Note on archived raw JSONL (`raw-perf-*.jsonl`):** Each raw file contains untouched `perf stat -j --no-scale` JSON lines separated by `# slot cycle=... rot=...` marker lines (e.g. `# slot cycle=0 rot=0 round=0 pos=0 copy=0 arm=A1 perf_status=0`) written by `wf_count_driver` to bind every raw perf dump to its exact schedule coordinate.

## 1. Trial A — `buster-opt -O0` to `buster-cc` Step-by-Step Ladder (Pad 0 Only)

Measured pad-0 deltas (separating measured numbers from plausible hypotheses; NO speed qualification):
1. **Forced capture removal (`A1b` vs `A1`, `DIAGNOSTIC_NON_IDENTICAL_OBJ` — changed object bytes, current prototype, not a pure single-factor cause):** `cycles_total` drops by **`4,282,020.5`** out of the total `A1 - A6` gap **`6,949,322.5`** (**`61.6%`** of the total cycle gap, `-7.753%` relative to `A1`) on `sqlite3` sweep, and **`1,229,463.0`** out of **`2,367,788.5`** (**`51.9%`** of the total cycle gap, `-6.167%` relative to `A1`) on `shell`, with `-7.536M` (`-6.439%`) / `-1.714M` (`-4.286%`) `instructions:u` and `-157` / `-49` page faults.
2. **Build flags + fresh `wf_layout` (`A2` vs `A1` real forced-capture byte-equal; `A2b` vs `A1b` non-SPMD byte-equal):** reduces `L1I_miss` by `-18.21%` / `-18.20%` (`sqlite3`) and `-16.54%` / `-17.97%` (`shell`), `Op-Cache` misses by `-9.82%` to `-11.65%`, and `cycles_total` by `-1.813%` / `-2.322%` (`sqlite3`) and `-2.680%` / `-2.645%` (`shell`).
3. **Skipping optimizer setup at plain `-O0` (`A3` vs `A2b`, byte-equal):** reduces `instructions:u` by `-994k` (`-0.914%`, `sqlite3`) / `-332k` (`-0.873%`, `shell`), `cycles:k` by `-5.197%` / `-6.923%`, and `cycles_total` by `-0.671%` / `-1.031%`.
4. **Adding `cc` startup & static front (`A4` vs `A3`, byte-equal):** reduces page faults by `-85.0` (`sqlite3`) / `-76.0` (`shell`), `cycles:k` by `-5.571%` / `-4.901%`, and `cycles_total` by `-0.561%` / `-0.576%`, with `-0.006%` `instructions:u`.
5. **Reverse `cc`-first construction (`A4R` vs `A4`, byte-equal):** `cycles_total` is `-0.427%` (`sqlite3`) / `-0.376%` (`shell`) lower at pad 0 with `+0.001%` / `-0.020%` `instructions:u`.
6. **Data layout control (`A5` vs `A6`, byte-equal — optimizer struct fields retained, `WF_OPT` runtime code compiled out):** `instructions:u` differs by `-1,175` (`-0.001%`, `sqlite3`), `-196` (`-0.001%`, `shell`), `-1,180` (`-0.001%`, plain); `cycles_total` differs by `-0.078%`, `+0.069%`, `+0.118%`; `0.0` page-fault delta.
7. **Measured residual `A4R` vs `A5` (and `A4R` vs `A6`, byte-equal):** `A4R` executes **`+2,938,120` (`+2.804%`)** more `instructions:u` and **`+700,578` (`+1.452%`)** more `cycles_total` (`+1.373%` vs `A6`) on `sqlite3` sweep (`+2,993,807` / `+2.783%` insns and `+1.140%` `cycles_total` on plain SQLite; `+922,288` / `+2.510%` insns and `+1.548%` `cycles_total` on `shell`), with `ex_ret_ops:u` `+2.632%` (`sqlite3`) / `+2.333%` (`shell`) and small `brn_misp` delta (`-0.289%` / `+0.753%`). *Plausible hypothesis (not isolated to individual tests or functions by `A4R vs A5` alone):* compiled-in `#ifdef WF_OPT` runtime checks / codegen differences when `eng->opt == NULL`.

### 1.1 `A__sqlite3` (sweep flags, `denom = 689,270` tokens, `K=11, M=4`, `484` slots/group)

| Arm | `cycles_total` | `cycles:u` | `cycles:k` | `instructions:u` | `insns/d` | `brn_misp` | `bmiss/d` | `IPC_u` | `PF` | `L1I_miss` | `OpC_miss%` | `L2_IC_m` | `L2_DC_m` | `L2_tot_m` | `ops/insn` |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `A1` | 55,233,103.0 | 50,493,597.5 | 4,733,691.0 | 117,042,001.0 | 169.81 | 554,979.0 | 0.805 | 2.318 | 503.0 | 5,579,154.5 | 23.60% | 128,252.0 | 149,846.0 | 277,917.5 | 0.9605 |
| `A1b` | 50,951,082.5 | 47,510,918.5 | 3,418,155.5 | 109,506,132.0 | 158.87 | 531,060.0 | 0.770 | 2.305 | 346.0 | 5,182,267.0 | 23.33% | 183,621.5 | 155,133.5 | 339,631.5 | 0.9622 |
| `A2` | 54,231,500.0 | 49,743,404.0 | 4,499,618.5 | 116,023,997.0 | 168.33 | 547,360.5 | 0.794 | 2.332 | 492.0 | 4,562,936.0 | 22.54% | 109,822.0 | 151,143.0 | 261,418.5 | 0.9613 |
| `A2b` | 49,767,864.5 | 46,468,551.0 | 3,295,057.0 | 108,711,416.0 | 157.72 | 519,113.5 | 0.753 | 2.339 | 335.0 | 4,239,158.0 | 21.74% | 149,159.0 | 150,071.0 | 301,350.0 | 0.9635 |
| `A3` | 49,434,056.0 | 46,304,532.5 | 3,123,819.0 | 107,717,344.0 | 156.28 | 516,868.0 | 0.750 | 2.326 | 332.0 | 4,362,881.0 | 22.43% | 150,037.0 | 151,593.5 | 302,310.0 | 0.9640 |
| `A4` | 49,156,546.0 | 46,169,670.0 | 2,949,803.0 | 107,710,835.0 | 156.27 | 515,268.5 | 0.748 | 2.333 | 247.0 | 4,439,828.5 | 22.19% | 149,650.5 | 151,142.0 | 301,202.5 | 0.9636 |
| `A4R` | 48,946,626.0 | 45,931,526.0 | 2,983,510.5 | 107,711,500.0 | 156.27 | 514,391.5 | 0.746 | 2.345 | 247.0 | 4,215,229.5 | 21.75% | 151,698.0 | 151,119.5 | 301,425.0 | 0.9638 |
| `A5` | 48,246,047.5 | 45,302,204.0 | 2,953,034.5 | 104,773,380.0 | 152.01 | 515,880.5 | 0.748 | 2.313 | 243.0 | 4,271,571.0 | 22.03% | 145,960.0 | 146,127.0 | 291,875.0 | 0.9654 |
| `A6` | 48,283,780.5 | 45,290,561.0 | 2,981,087.0 | 104,774,555.0 | 152.01 | 514,977.0 | 0.747 | 2.313 | 243.0 | 4,193,133.5 | 22.01% | 145,861.5 | 149,572.0 | 296,001.5 | 0.9654 |
| `A6_committed` | 48,485,256.5 | 45,438,665.0 | 3,037,627.0 | 104,821,179.0 | 152.08 | 520,320.0 | 0.755 | 2.307 | 245.0 | 4,385,283.5 | 21.20% | 148,282.5 | 147,924.5 | 296,862.5 | 0.9651 |
| `A6_dup` | 48,273,102.5 | 45,319,179.0 | 2,969,181.0 | 104,774,556.0 | 152.01 | 515,241.0 | 0.748 | 2.312 | 243.0 | 4,217,485.5 | 22.00% | 146,073.5 | 149,836.5 | 295,525.0 | 0.9654 |

| Contrast (`arm` minus `base`) | Scope / Status | `cycles_total` dMed (`ratMed`, `medRat`, 95% CI) | `cycles_total` medSameRndD | `cycles:u` dMed (`ratMed`, `medRat`) | `cycles:k` dMed (`ratMed`) | `insns:u` dMed (`ratMed`) | `bmiss` dMed (`ratMed`) | `PF` dMed | `L1I_m` (`ratMed`) | `OpC_m` (`ratMed`) | `L2_m` (`ratMed`) | `ops` (`ratMed`) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `A2` vs `A1` | `real_forced_capture_layout_flags_byte_equal` | -1,001,603.0 (-1.813%, -1.845%, [-2.16%, -1.45%]) | -1,017,236.0 | -750,193.5 (-1.486%, -1.450%) | -234,072.5 (-4.945%) | -1,018,004.0 (-0.870%) | -7,618.5 (-1.373%) | -11.0 | -1,016,218 (-18.215%) | -801,845 (-9.818%) | -16,499 (-5.937%) | -887,544 (-0.789%) |
| `A1b` vs `A1` | `diag_remove_forced_capture_NON_IDENTICAL` | -4,282,020.5 (-7.753%, -7.682%, [-8.08%, -7.43%]) | -4,250,872.0 | -2,982,679.0 (-5.907%, -5.848%) | -1,315,535.5 (-27.791%) | -7,535,869.0 (-6.439%) | -23,919.0 (-4.310%) | -157.0 | -396,888 (-7.114%) | -612,787 (-7.503%) | +61,714 (+22.206%) | -7,053,200 (-6.274%) |
| `A2b` vs `A1b` | `nonspmd_layout_flags_byte_equal` | -1,183,218.0 (-2.322%, -2.168%, [-2.56%, -2.09%]) | -1,107,804.5 | -1,042,367.5 (-2.194%, -2.203%) | -123,098.5 (-3.601%) | -794,716.0 (-0.726%) | -11,946.5 (-2.250%) | -11.0 | -943,109 (-18.199%) | -800,208 (-10.593%) | -38,282 (-11.271%) | -622,607 (-0.591%) |
| `A3` vs `A2b` | `skip_opt_setup_plain_O0_byte_equal` | -333,808.5 (-0.671%, -0.778%, [-0.82%, -0.51%]) | -387,166.0 | -164,018.5 (-0.353%, -0.355%) | -171,238.0 (-5.197%) | -994,072.0 (-0.914%) | -2,245.5 (-0.433%) | -3.0 | +123,723 (+2.919%) | +193,583 (+2.866%) | +960 (+0.319%) | -908,196 (-0.867%) |
| `A4` vs `A3` | `add_cc_startup_static_front_byte_equal` | -277,510.0 (-0.561%, -0.462%, [-0.70%, -0.42%]) | -227,716.0 | -134,862.5 (-0.291%, -0.181%) | -174,016.0 (-5.571%) | -6,509.0 (-0.006%) | -1,599.5 (-0.309%) | -85.0 | +76,948 (+1.764%) | -103,136 (-1.485%) | -1,108 (-0.366%) | -49,099 (-0.047%) |
| `A4R` vs `A4` | `cc_first_vs_opt_first_byte_equal` | -209,920.0 (-0.427%, -0.495%, [-0.56%, -0.26%]) | -243,675.5 | -238,144.0 (-0.516%, -0.536%) | +33,707.5 (+1.143%) | +665.0 (+0.001%) | -877.0 (-0.170%) | +0.0 | -224,599 (-5.059%) | -179,594 (-2.624%) | +222 (+0.074%) | +21,417 (+0.021%) |
| `A4R` vs `A5` | `remaining_WF_OPT_checks_vs_fields_only_byte_equal` | +700,578.5 (+1.452%, +1.409%, [+1.30%, +1.59%]) | +678,649.0 | +629,322.0 (+1.389%, +1.441%) | +30,476.0 (+1.032%) | +2,938,120.0 (+2.804%) | -1,489.0 (-0.289%) | +4.0 | -56,342 (-1.319%) | -32,654 (-0.488%) | +9,550 (+3.272%) | +2,662,562 (+2.632%) |
| `A5` vs `A6` | `opt_struct_fields_kept_vs_removed_byte_equal` | -37,733.0 (-0.078%, +0.009%, [-0.18%, +0.06%]) | +4,462.5 | +11,643.0 (+0.026%, +0.061%) | -28,052.5 (-0.941%) | -1,175.0 (-0.001%) | +903.5 (+0.175%) | +0.0 | +78,438 (+1.871%) | -2,696 (-0.040%) | -4,126 (-1.394%) | -803 (-0.001%) |
| `A6` vs `A6_committed` | `fresh_vs_committed_layout_byte_equal` | -201,476.0 (-0.416%, -0.409%, [-0.59%, -0.28%]) | -198,606.5 | -148,104.0 (-0.326%, -0.333%) | -56,540.0 (-1.861%) | -46,624.0 (-0.044%) | -5,343.0 (-1.027%) | -2.0 | -192,150 (-4.382%) | +195,057 (+2.999%) | -861 (-0.290%) | -10,714 (-0.011%) |
| `A6_dup` vs `A6` | `identical_arm_noise_control` | -10,678.0 (-0.022%, -0.007%, [-0.14%, +0.15%]) | -3,288.5 | +28,618.0 (+0.063%, +0.061%) | -11,906.0 (-0.399%) | +1.0 (+0.000%) | +264.0 (+0.051%) | +0.0 | +24,352 (+0.581%) | -4,548 (-0.068%) | -476 (-0.161%) | +565 (+0.001%) |
| `A1b` vs `A6` | `nonspmd_total_gap_byte_equal` | +2,667,302.0 (+5.524%, +5.538%, [+5.29%, +5.77%]) | +2,675,764.5 | +2,220,357.5 (+4.902%, +4.944%) | +437,068.5 (+14.661%) | +4,731,577.0 (+4.516%) | +16,083.0 (+3.123%) | +103.0 | +989,134 (+23.589%) | +854,006 (+12.746%) | +43,630 (+14.740%) | +4,220,243 (+4.172%) |
| `A1` vs `A6` | `diag_real_total_gap_NON_IDENTICAL` | +6,949,322.5 (+14.393%, +14.307%, [+14.03%, +14.74%]) | +6,912,290.5 | +5,203,036.5 (+11.488%, +11.274%) | +1,752,604.0 (+58.791%) | +12,267,446.0 (+11.708%) | +40,002.0 (+7.768%) | +260.0 | +1,386,021 (+33.055%) | +1,466,792 (+21.892%) | -18,084 (-6.109%) | +11,273,442 (+11.145%) |
| `A4R` vs `A6` | `cc_first_with_inproc_opt_vs_fresh_cc_byte_equal` | +662,845.5 (+1.373%, +1.428%, [+1.21%, +1.54%]) | +688,942.0 | +640,965.0 (+1.415%, +1.461%) | +2,423.5 (+0.081%) | +2,936,945.0 (+2.803%) | -585.5 (-0.114%) | +4.0 | +22,096 (+0.527%) | -35,350 (-0.528%) | +5,424 (+1.832%) | +2,661,758 (+2.631%) |

### 1.2 `A__shell` (`denom = 199,255` tokens, `K=11, M=4`, `484` slots/group; Canary)

| Arm | `cycles_total` | `cycles:u` | `cycles:k` | `instructions:u` | `insns/d` | `brn_misp` | `bmiss/d` | `IPC_u` | `PF` | `L1I_miss` | `OpC_miss%` | `L2_IC_m` | `L2_DC_m` | `L2_tot_m` | `ops/insn` |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `A1` | 19,936,131.0 | 17,308,579.0 | 2,626,885.5 | 39,997,787.0 | 200.74 | 185,980.0 | 0.933 | 2.311 | 245.0 | 2,356,535.0 | 27.57% | 39,483.0 | 59,849.0 | 99,487.0 | 0.9549 |
| `A1b` | 18,706,668.0 | 16,681,098.0 | 2,019,126.0 | 38,283,610.0 | 192.13 | 181,830.5 | 0.913 | 2.295 | 196.0 | 2,255,491.0 | 27.18% | 55,992.5 | 61,615.0 | 117,347.0 | 0.9553 |
| `A2` | 19,401,821.5 | 16,945,910.0 | 2,458,094.0 | 39,700,470.0 | 199.24 | 181,918.5 | 0.913 | 2.343 | 234.0 | 1,966,701.5 | 26.05% | 33,852.0 | 57,929.0 | 91,438.0 | 0.9550 |
| `A2b` | 18,211,794.0 | 16,250,959.0 | 1,941,869.0 | 38,015,525.0 | 190.79 | 175,623.5 | 0.881 | 2.339 | 184.0 | 1,850,226.0 | 25.63% | 44,034.0 | 59,961.5 | 103,859.0 | 0.9559 |
| `A3` | 18,024,055.5 | 16,185,923.5 | 1,807,429.0 | 37,683,653.0 | 189.12 | 175,733.5 | 0.882 | 2.328 | 180.0 | 1,865,491.5 | 26.00% | 43,546.0 | 59,632.5 | 103,781.0 | 0.9556 |
| `A4` | 17,920,172.0 | 16,190,081.5 | 1,718,845.5 | 37,681,277.0 | 189.11 | 175,058.5 | 0.879 | 2.327 | 104.0 | 1,861,486.0 | 25.86% | 43,026.0 | 58,966.5 | 102,486.5 | 0.9551 |
| `A4R` | 17,852,716.0 | 16,107,919.5 | 1,723,100.5 | 37,673,856.0 | 189.07 | 175,730.5 | 0.882 | 2.339 | 103.0 | 1,846,734.5 | 25.55% | 43,465.0 | 58,925.0 | 101,904.0 | 0.9552 |
| `A5` | 17,580,490.5 | 15,872,511.5 | 1,700,921.0 | 36,751,568.0 | 184.44 | 174,416.5 | 0.875 | 2.315 | 100.0 | 1,812,312.0 | 25.76% | 41,513.0 | 58,719.5 | 100,240.5 | 0.9569 |
| `A6` | 17,568,342.5 | 15,868,169.5 | 1,702,434.0 | 36,751,764.0 | 184.45 | 174,542.5 | 0.876 | 2.316 | 100.0 | 1,789,423.0 | 25.85% | 41,994.0 | 59,027.5 | 100,311.5 | 0.9568 |
| `A6_committed` | 17,567,492.5 | 15,845,188.0 | 1,710,997.5 | 36,776,986.0 | 184.57 | 174,634.0 | 0.876 | 2.321 | 102.0 | 1,818,185.5 | 25.31% | 41,980.5 | 58,996.0 | 101,177.5 | 0.9566 |
| `A6_dup` | 17,573,539.5 | 15,857,600.0 | 1,703,149.0 | 36,751,764.0 | 184.45 | 174,653.0 | 0.877 | 2.318 | 100.0 | 1,779,304.5 | 25.86% | 41,454.0 | 58,721.5 | 100,796.0 | 0.9568 |

| Contrast (`arm` minus `base`) | Scope / Status | `cycles_total` dMed (`ratMed`, `medRat`, 95% CI) | `cycles_total` medSameRndD | `cycles:u` dMed (`ratMed`, `medRat`) | `cycles:k` dMed (`ratMed`) | `insns:u` dMed (`ratMed`) | `bmiss` dMed (`ratMed`) | `PF` dMed | `L1I_m` (`ratMed`) | `OpC_m` (`ratMed`) | `L2_m` (`ratMed`) | `ops` (`ratMed`) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `A2` vs `A1` | `real_forced_capture_layout_flags_byte_equal` | -534,309.5 (-2.680%, -2.768%, [-2.83%, -2.48%]) | -550,979.5 | -362,669.0 (-2.095%, -2.124%) | -168,791.5 (-6.426%) | -297,317.0 (-0.743%) | -4,061.5 (-2.184%) | -11.0 | -389,834 (-16.543%) | -363,138 (-11.167%) | -8,049 (-8.091%) | -280,891 (-0.735%) |
| `A1b` vs `A1` | `diag_remove_forced_capture_NON_IDENTICAL` | -1,229,463.0 (-6.167%, -6.157%, [-6.34%, -6.02%]) | -1,228,098.0 | -627,481.0 (-3.625%, -3.578%) | -607,759.5 (-23.136%) | -1,714,177.0 (-4.286%) | -4,149.5 (-2.231%) | -49.0 | -101,044 (-4.288%) | -147,203 (-4.527%) | +17,860 (+17.952%) | -1,620,509 (-4.243%) |
| `A2b` vs `A1b` | `nonspmd_layout_flags_byte_equal` | -494,874.0 (-2.645%, -2.707%, [-2.80%, -2.46%]) | -506,290.0 | -430,139.0 (-2.579%, -2.545%) | -77,257.0 (-3.826%) | -268,085.0 (-0.700%) | -6,207.0 (-3.414%) | -12.0 | -405,265 (-17.968%) | -361,792 (-11.654%) | -13,488 (-11.494%) | -233,744 (-0.639%) |
| `A3` vs `A2b` | `skip_opt_setup_plain_O0_byte_equal` | -187,738.5 (-1.031%, -1.055%, [-1.25%, -0.91%]) | -192,180.0 | -65,035.5 (-0.400%, -0.444%) | -134,440.0 (-6.923%) | -331,872.0 (-0.873%) | +110.0 (+0.063%) | -4.0 | +15,266 (+0.825%) | +40,680 (+1.483%) | -78 (-0.075%) | -330,076 (-0.908%) |
| `A4` vs `A3` | `add_cc_startup_static_front_byte_equal` | -103,883.5 (-0.576%, -0.509%, [-0.74%, -0.30%]) | -91,850.5 | +4,158.0 (+0.026%, +0.010%) | -88,583.5 (-4.901%) | -2,376.0 (-0.006%) | -675.0 (-0.384%) | -76.0 | -4,006 (-0.215%) | -25,433 (-0.914%) | -1,294 (-1.247%) | -22,480 (-0.062%) |
| `A4R` vs `A4` | `cc_first_vs_opt_first_byte_equal` | -67,456.0 (-0.376%, -0.374%, [-0.69%, -0.17%]) | -66,893.0 | -82,162.0 (-0.507%, -0.478%) | +4,255.0 (+0.248%) | -7,421.0 (-0.020%) | +672.0 (+0.384%) | -1.0 | -14,752 (-0.792%) | -52,297 (-1.896%) | -582 (-0.568%) | -662 (-0.002%) |
| `A4R` vs `A5` | `remaining_WF_OPT_checks_vs_fields_only_byte_equal` | +272,225.5 (+1.548%, +1.495%, [+1.25%, +1.78%]) | +262,614.5 | +235,408.0 (+1.483%, +1.523%) | +22,179.5 (+1.304%) | +922,288.0 (+2.510%) | +1,314.0 (+0.753%) | +3.0 | +34,422 (+1.899%) | -66 (-0.002%) | +1,664 (+1.660%) | +820,564 (+2.333%) |
| `A5` vs `A6` | `opt_struct_fields_kept_vs_removed_byte_equal` | +12,148.0 (+0.069%, -0.007%, [-0.13%, +0.29%]) | -1,317.0 | +4,342.0 (+0.027%, -0.005%) | -1,513.0 (-0.089%) | -196.0 (-0.001%) | -126.0 (-0.072%) | +0.0 | +22,889 (+1.279%) | -19,264 (-0.707%) | -71 (-0.071%) | +1,116 (+0.003%) |
| `A6` vs `A6_committed` | `fresh_vs_committed_layout_byte_equal` | +850.0 (+0.005%, +0.020%, [-0.16%, +0.26%]) | +3,435.5 | +22,981.5 (+0.145%, +0.061%) | -8,563.5 (-0.500%) | -25,222.0 (-0.069%) | -91.5 (-0.052%) | -2.0 | -28,762 (-1.582%) | +44,000 (+1.641%) | -866 (-0.856%) | -17,030 (-0.048%) |
| `A6_dup` vs `A6` | `identical_arm_noise_control` | +5,197.0 (+0.030%, -0.037%, [-0.24%, +0.20%]) | -6,537.5 | -10,569.5 (-0.067%, -0.134%) | +715.0 (+0.042%) | +0.0 (+0.000%) | +110.5 (+0.063%) | +0.0 | -10,118 (-0.565%) | +1,434 (+0.053%) | +484 (+0.483%) | +34 (+0.000%) |
| `A1b` vs `A6` | `nonspmd_total_gap_byte_equal` | +1,138,325.5 (+6.479%, +6.500%, [+6.27%, +6.68%]) | +1,140,009.5 | +812,928.5 (+5.123%, +5.132%) | +316,692.0 (+18.602%) | +1,531,846.0 (+4.168%) | +7,288.0 (+4.175%) | +96.0 | +466,068 (+26.046%) | +379,512 (+13.927%) | +17,036 (+16.983%) | +1,408,642 (+4.006%) |
| `A1` vs `A6` | `diag_real_total_gap_NON_IDENTICAL` | +2,367,788.5 (+13.478%, +13.539%, [+13.22%, +13.69%]) | +2,378,394.0 | +1,440,409.5 (+9.077%, +9.075%) | +924,451.5 (+54.302%) | +3,246,023.0 (+8.832%) | +11,437.5 (+6.553%) | +145.0 | +567,112 (+31.692%) | +526,714 (+19.329%) | -824 (-0.822%) | +3,029,152 (+8.614%) |
| `A4R` vs `A6` | `cc_first_with_inproc_opt_vs_fresh_cc_byte_equal` | +284,373.5 (+1.619%, +1.596%, [+1.28%, +1.84%]) | +279,555.0 | +239,750.0 (+1.511%, +1.474%) | +20,666.5 (+1.214%) | +922,092.0 (+2.509%) | +1,188.0 (+0.681%) | +3.0 | +57,312 (+3.203%) | -19,330 (-0.709%) | +1,592 (+1.588%) | +821,680 (+2.337%) |

### 1.3 `A-supp-plain__sqlite3-plain` (Supplemental G1-only, explicit `-O0 -w -c -I...` NO `-D`, `denom = 702,364` tokens, `K=11, M=4`)

| Arm | `cycles_total` | `cycles:u` | `cycles:k` | `instructions:u` | `insns/d` | `brn_misp` | `bmiss/d` | `IPC_u` | `PF` |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `A1` | 57,720,606.5 | 52,227,151.0 | 5,501,326.5 | 120,131,323.0 | 171.04 | 564,469.5 | 0.804 | 2.300 | 515.0 |
| `A1b` | 53,211,033.0 | 49,146,201.5 | 4,028,078.0 | 112,436,636.0 | 160.08 | 542,144.0 | 0.772 | 2.288 | 351.0 |
| `A2` | 56,772,748.5 | 51,419,881.0 | 5,335,999.0 | 119,058,550.0 | 169.51 | 557,687.0 | 0.794 | 2.315 | 507.0 |
| `A2b` | 51,977,401.5 | 48,019,709.5 | 3,951,931.0 | 111,591,130.0 | 158.88 | 528,823.5 | 0.753 | 2.324 | 343.0 |
| `A3` | 51,434,398.0 | 47,756,421.0 | 3,701,396.5 | 110,578,729.0 | 157.44 | 528,538.5 | 0.753 | 2.315 | 340.0 |
| `A4` | 51,103,471.0 | 47,560,435.5 | 3,517,001.0 | 110,572,673.0 | 157.43 | 526,047.0 | 0.749 | 2.325 | 256.0 |
| `A4R` | 50,828,444.5 | 47,248,202.0 | 3,528,565.0 | 110,578,745.0 | 157.44 | 525,103.0 | 0.748 | 2.340 | 256.0 |
| `A5` | 50,255,307.0 | 46,750,128.0 | 3,506,202.5 | 107,584,938.0 | 153.18 | 526,777.0 | 0.750 | 2.301 | 251.0 |
| `A6` | 50,195,964.0 | 46,714,380.0 | 3,474,571.0 | 107,586,118.0 | 153.18 | 526,034.0 | 0.749 | 2.303 | 251.0 |
| `A6_committed` | 50,284,581.0 | 46,736,624.5 | 3,516,523.0 | 107,633,807.0 | 153.25 | 531,128.5 | 0.756 | 2.303 | 251.0 |
| `A6_dup` | 50,235,929.5 | 46,688,794.5 | 3,490,242.0 | 107,586,119.0 | 153.18 | 526,339.5 | 0.749 | 2.304 | 251.0 |

| Contrast (`arm` minus `base`) | Scope / Status | `cycles_total` dMed (`ratMed`, `medRat`, 95% CI) | `cycles_total` medSameRndD | `cycles:u` dMed (`ratMed`, `medRat`) | `cycles:k` dMed (`ratMed`) | `insns:u` dMed (`ratMed`) | `bmiss` dMed (`ratMed`) | `PF` dMed |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| `A2` vs `A1` | `real_forced_capture_layout_flags_byte_equal` | -947,858.0 (-1.642%, -1.596%, [-1.88%, -1.49%]) | -922,326.5 | -807,270.0 (-1.546%, -1.465%) | -165,327.5 (-3.005%) | -1,072,773.0 (-0.893%) | -6,782.5 (-1.202%) | -8.0 |
| `A1b` vs `A1` | `diag_remove_forced_capture_NON_IDENTICAL` | -4,509,573.5 (-7.813%, -7.934%, [-8.06%, -7.59%]) | -4,583,916.5 | -3,080,949.5 (-5.899%, -5.902%) | -1,473,248.5 (-26.780%) | -7,694,687.0 (-6.405%) | -22,325.5 (-3.955%) | -164.0 |
| `A2b` vs `A1b` | `nonspmd_layout_flags_byte_equal` | -1,233,631.5 (-2.318%, -2.234%, [-2.73%, -1.95%]) | -1,187,259.0 | -1,126,492.0 (-2.292%, -2.316%) | -76,147.0 (-1.890%) | -845,506.0 (-0.752%) | -13,320.5 (-2.457%) | -8.0 |
| `A3` vs `A2b` | `skip_opt_setup_plain_O0_byte_equal` | -543,003.5 (-1.045%, -0.998%, [-1.26%, -0.75%]) | -517,480.0 | -263,288.5 (-0.548%, -0.544%) | -250,534.5 (-6.340%) | -1,012,401.0 (-0.907%) | -285.0 (-0.054%) | -3.0 |
| `A4` vs `A3` | `add_cc_startup_static_front_byte_equal` | -330,927.0 (-0.643%, -0.629%, [-0.79%, -0.48%]) | -323,849.0 | -195,985.5 (-0.410%, -0.235%) | -184,395.5 (-4.982%) | -6,056.0 (-0.005%) | -2,491.5 (-0.471%) | -84.0 |
| `A4R` vs `A4` | `cc_first_vs_opt_first_byte_equal` | -275,026.5 (-0.538%, -0.582%, [-0.74%, -0.41%]) | -296,989.0 | -312,233.5 (-0.656%, -0.696%) | +11,564.0 (+0.329%) | +6,072.0 (+0.005%) | -944.0 (-0.179%) | +0.0 |
| `A4R` vs `A5` | `remaining_WF_OPT_checks_vs_fields_only_byte_equal` | +573,137.5 (+1.140%, +1.095%, [+0.70%, +1.27%]) | +550,505.0 | +498,074.0 (+1.065%, +1.176%) | +22,362.5 (+0.638%) | +2,993,807.0 (+2.783%) | -1,674.0 (-0.318%) | +5.0 |
| `A5` vs `A6` | `opt_struct_fields_kept_vs_removed_byte_equal` | +59,343.0 (+0.118%, +0.222%, [-0.03%, +0.48%]) | +110,846.0 | +35,748.0 (+0.077%, +0.100%) | +31,631.5 (+0.910%) | -1,180.0 (-0.001%) | +743.0 (+0.141%) | +0.0 |
| `A6` vs `A6_committed` | `fresh_vs_committed_layout_byte_equal` | -88,617.0 (-0.176%, -0.153%, [-0.30%, -0.02%]) | -76,685.0 | -22,244.5 (-0.048%, -0.108%) | -41,952.0 (-1.193%) | -47,689.0 (-0.044%) | -5,094.5 (-0.959%) | +0.0 |
| `A6_dup` vs `A6` | `identical_arm_noise_control` | +39,965.5 (+0.080%, +0.107%, [-0.11%, +0.25%]) | +53,629.5 | -25,585.5 (-0.055%, -0.110%) | +15,671.0 (+0.451%) | +1.0 (+0.000%) | +305.5 (+0.058%) | +0.0 |
| `A4R` vs `A6` | `cc_first_with_inproc_opt_vs_fresh_cc_byte_equal` | +632,480.5 (+1.260%, +1.189%, [+1.06%, +1.36%]) | +596,467.0 | +533,822.0 (+1.143%, +1.204%) | +53,994.0 (+1.554%) | +2,992,627.0 (+2.782%) | -931.0 (-0.177%) | +5.0 |
| `A1` vs `A6` | `diag_real_total_gap_NON_IDENTICAL` | +7,524,642.5 (+14.991%, +14.934%, [+14.82%, +15.18%]) | +7,502,462.0 | +5,512,771.0 (+11.801%, +11.809%) | +2,026,755.5 (+58.331%) | +12,545,205.0 (+11.661%) | +38,435.5 (+7.307%) | +264.0 |

## 2. Trial B — Opaque-False Guard Controls (`B1`, Primary `B2p`/`B3p`, Extended `B2`/`B3`, `B4` vs `B0`, Pad 0 Only)

- **Primary historical `scripts/proto.py` 4-helper replays (`B2p`, `B3p`)** vs **extended all-store-site controls (`B2`, `B3`)** are kept strictly distinct (extended grouped sites insert one guard per batch/table/prologue store, **NOT** per vector lane).
- **Measured `instructions:u` deltas vs `B0` (`sqlite3` sweep / `sqlite3-plain` / `shell`):**
  - `B1` (`w` walk-mode guard): `+0.499%` (`+523k`) / `+0.490%` (`+528k`) / `+0.415%` (`+153k`).
  - `B2p` (primary 4-helper `p` replay): `+0.658%` (`+689k`) / `+0.648%` (`+697k`) / `+0.586%` (`+215k`).
  - `B3p` (primary `wp` replay): `+1.027%` (`+1.077M`) / `+1.011%` (`+1.088M`) / `+0.890%` (`+327k`).
  - `B2` (extended `p`): `+0.953%` (`+998k`, `+0.293%` over `B2p`) / `+0.941%` (`+1.013M`) / `+0.862%` (`+317k`); `B3` (extended `wp`): `+1.276%` (`+1.338M`, `+0.246%` over `B3p`) / `+1.258%` (`+1.354M`) / `+1.107%` (`+407k`).
  - `B4` (`lex`/`pp` 64-byte SIMD-block `p`): `+0.334%` (`+350k`) / `+0.330%` (`+355k`) / `+0.254%` (`+94k`).
- **Duplicate-arm & copy/position uncertainty on `B__sqlite3` (NO speedup claims from pad 0!):** Identical-binary `B0_dup` vs `B0` measured **`-0.476%`** `cycles_total` (`-0.445%` `cycles:u`, `-2.681%` `L1I_miss`, `+0` `instructions:u`), with `B0`'s 4 `/dev/shm` copies spanning `0.98%` in `cycles:u` (`[45.48M, 45.85M, 45.54M, 45.92M]`) while `B0_dup` (`45.46M`) aligned closely with Series A `A6_committed` (`45.44M`). Additionally, `B1..B4` measured `-5.5k` to `-11.0k` fewer `brn_misp` than `B0` at pad 0 (*hypothesis:* single-placement BPU/layout aliasing). Consequently, apparent negative `cycles_total` deltas on `B__sqlite3` (`-0.628%` to `+0.064%`) lie within copy/position and single-placement uncertainty and are **NOT** speedups. On `B__shell` (`B0_dup = -0.049%`) and `B-supp-plain` (`B0_dup = -0.036%`), all `B1..B4` arms lie within `-0.290%` to `+0.325%` `cycles_total` at pad 0.

### 2.1 `B__sqlite3` (sweep flags, `denom = 689,270` tokens, `K=8, M=4`, `256` slots/group)

| Arm | `cycles_total` | `cycles:u` | `cycles:k` | `instructions:u` | `insns/d` | `brn_misp` | `bmiss/d` | `IPC_u` | `PF` | `L1I_miss` | `OpC_miss%` | `L2_IC_m` | `L2_DC_m` | `L2_tot_m` | `ops/insn` |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `B0` | 48,712,140.0 | 45,662,706.0 | 3,046,125.5 | 104,821,179.0 | 152.08 | 520,713.5 | 0.755 | 2.296 | 245.0 | 4,439,737.5 | 21.18% | 147,931.0 | 152,924.0 | 301,845.5 | 0.9651 |
| `B1` | 48,419,832.5 | 45,371,476.0 | 3,022,729.5 | 105,344,230.0 | 152.83 | 509,760.5 | 0.740 | 2.322 | 245.0 | 4,585,997.5 | 21.96% | 148,111.5 | 152,888.0 | 300,869.5 | 0.9653 |
| `B2p` | 48,605,103.5 | 45,582,476.0 | 3,001,386.0 | 105,510,657.0 | 153.08 | 515,170.5 | 0.747 | 2.315 | 245.0 | 4,414,768.0 | 21.48% | 150,856.0 | 152,089.5 | 302,739.0 | 0.9653 |
| `B3p` | 48,567,333.0 | 45,552,566.0 | 3,016,083.0 | 105,897,889.0 | 153.64 | 510,714.0 | 0.741 | 2.325 | 245.0 | 4,698,396.5 | 21.56% | 150,863.5 | 152,361.0 | 304,460.5 | 0.9649 |
| `B2` | 48,497,266.0 | 45,481,112.5 | 2,983,772.0 | 105,819,667.0 | 153.52 | 515,028.5 | 0.747 | 2.327 | 245.0 | 4,484,303.0 | 20.86% | 149,679.5 | 151,856.5 | 304,319.5 | 0.9648 |
| `B3` | 48,743,148.0 | 45,688,204.0 | 3,044,791.5 | 106,158,829.0 | 154.02 | 511,611.0 | 0.742 | 2.324 | 245.0 | 4,538,487.0 | 21.29% | 152,923.5 | 153,435.5 | 306,747.5 | 0.9647 |
| `B4` | 48,406,371.5 | 45,382,800.0 | 3,034,704.0 | 105,171,162.0 | 152.58 | 515,162.0 | 0.747 | 2.317 | 245.0 | 4,368,613.5 | 21.81% | 147,875.0 | 150,291.5 | 298,372.0 | 0.9649 |
| `B0_dup` | 48,480,298.0 | 45,459,590.0 | 3,007,666.5 | 104,821,179.0 | 152.08 | 520,301.0 | 0.755 | 2.306 | 245.0 | 4,320,698.5 | 21.18% | 150,877.0 | 152,028.0 | 302,441.5 | 0.9651 |

| Contrast (`arm` minus `base`) | Scope / Status | `cycles_total` dMed (`ratMed`, `medRat`, 95% CI) | `cycles_total` medSameRndD | `cycles:u` dMed (`ratMed`, `medRat`) | `cycles:k` dMed (`ratMed`) | `insns:u` dMed (`ratMed`) | `bmiss` dMed (`ratMed`) | `PF` dMed | `L1I_m` (`ratMed`) | `OpC_m` (`ratMed`) | `L2_m` (`ratMed`) | `ops` (`ratMed`) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `B1` vs `B0` | `walk_mode_guard_w` | -292,307.5 (-0.600%, -0.565%, [-0.94%, -0.42%]) | -275,433.5 | -291,230.0 (-0.638%, -0.568%) | -23,396.0 (-0.768%) | +523,051.0 (+0.499%) | -10,953.0 (-2.103%) | +0.0 | +146,260 (+3.294%) | +413,476 (+6.375%) | -976 (-0.323%) | +527,342 (+0.521%) |
| `B2p` vs `B0` | `primary_proto_4helper_p_replay` | -107,036.5 (-0.220%, -0.152%, [-0.61%, +0.25%]) | -74,068.0 | -80,230.0 (-0.176%, -0.195%) | -44,739.5 (-1.469%) | +689,478.0 (+0.658%) | -5,543.0 (-1.065%) | +0.0 | -24,970 (-0.562%) | +90,276 (+1.392%) | +894 (+0.296%) | +686,707 (+0.679%) |
| `B3p` vs `B0` | `primary_proto_wp_replay` | -144,807.0 (-0.297%, -0.422%, [-0.55%, -0.09%]) | -205,925.0 | -110,140.0 (-0.241%, -0.337%) | -30,042.5 (-0.986%) | +1,076,710.0 (+1.027%) | -9,999.5 (-1.920%) | +0.0 | +258,659 (+5.826%) | +313,705 (+4.837%) | +2,615 (+0.866%) | +1,015,150 (+1.003%) |
| `B2` vs `B0` | `extended_all_store_sites_p` | -214,874.0 (-0.441%, -0.431%, [-0.74%, -0.26%]) | -210,112.0 | -181,593.5 (-0.398%, -0.359%) | -62,353.5 (-2.047%) | +998,488.0 (+0.953%) | -5,685.0 (-1.092%) | +0.0 | +44,566 (+1.004%) | -29,684 (-0.458%) | +2,474 (+0.820%) | +931,464 (+0.921%) |
| `B3` vs `B0` | `extended_all_store_sites_wp` | +31,008.0 (+0.064%, +0.040%, [-0.29%, +0.46%]) | +19,422.0 | +25,498.0 (+0.056%, -0.069%) | -1,334.0 (-0.044%) | +1,337,650.0 (+1.276%) | -9,102.5 (-1.748%) | +0.0 | +98,750 (+2.224%) | +234,246 (+3.612%) | +4,902 (+1.624%) | +1,244,002 (+1.230%) |
| `B4` vs `B0` | `lex_pp_64B_block_p` | -305,768.5 (-0.628%, -0.478%, [-0.94%, -0.33%]) | -232,073.5 | -279,906.0 (-0.613%, -0.546%) | -11,421.5 (-0.375%) | +349,983.0 (+0.334%) | -5,551.5 (-1.066%) | +0.0 | -71,124 (-1.602%) | +301,548 (+4.650%) | -3,474 (-1.151%) | +320,504 (+0.317%) |
| `B0_dup` vs `B0` | `identical_arm_noise_control` | -231,842.0 (-0.476%, -0.517%, [-0.75%, -0.28%]) | -252,114.5 | -203,116.0 (-0.445%, -0.360%) | -38,459.0 (-1.263%) | +0.0 (+0.000%) | -412.5 (-0.079%) | +0.0 | -119,039 (-2.681%) | +5,215 (+0.080%) | +596 (+0.197%) | -113 (-0.000%) |
| `B2` vs `B2p` | `extended_minus_primary_p` | -107,837.5 (-0.222%, -0.165%, [-0.63%, -0.01%]) | -80,021.0 | -101,363.5 (-0.222%, -0.080%) | -17,614.0 (-0.587%) | +309,010.0 (+0.293%) | -142.0 (-0.028%) | +0.0 | +69,535 (+1.575%) | -119,960 (-1.824%) | +1,580 (+0.522%) | +244,758 (+0.240%) |
| `B3` vs `B3p` | `extended_minus_primary_wp` | +175,815.0 (+0.362%, +0.302%, [+0.16%, +0.71%]) | +146,978.0 | +135,638.0 (+0.298%, +0.290%) | +28,708.5 (+0.952%) | +260,940.0 (+0.246%) | +897.0 (+0.176%) | +0.0 | -159,910 (-3.403%) | -79,459 (-1.169%) | +2,287 (+0.751%) | +228,851 (+0.224%) |

### 2.2 `B__shell` (`denom = 199,255` tokens, `K=8, M=4`, `256` slots/group)

| Arm | `cycles_total` | `cycles:u` | `cycles:k` | `instructions:u` | `insns/d` | `brn_misp` | `bmiss/d` | `IPC_u` | `PF` | `L1I_miss` | `OpC_miss%` | `L2_IC_m` | `L2_DC_m` | `L2_tot_m` | `ops/insn` |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `B0` | 17,627,907.0 | 15,917,790.5 | 1,708,532.0 | 36,776,986.0 | 184.57 | 174,619.5 | 0.876 | 2.310 | 102.0 | 1,808,637.0 | 25.34% | 49,047.5 | 47,852.0 | 97,453.0 | 0.9567 |
| `B1` | 17,600,437.5 | 15,883,901.0 | 1,710,880.5 | 36,929,568.0 | 185.34 | 174,048.5 | 0.873 | 2.325 | 102.0 | 1,901,891.0 | 25.54% | 50,367.5 | 49,126.0 | 99,873.5 | 0.9567 |
| `B2p` | 17,651,481.0 | 15,930,637.5 | 1,721,349.0 | 36,992,362.0 | 185.65 | 174,342.5 | 0.875 | 2.322 | 102.0 | 1,853,734.5 | 25.57% | 50,387.0 | 48,410.5 | 99,049.0 | 0.9568 |
| `B3p` | 17,657,479.0 | 15,942,437.0 | 1,711,271.5 | 37,104,355.0 | 186.22 | 173,800.5 | 0.872 | 2.327 | 101.0 | 1,927,186.0 | 25.50% | 50,628.5 | 47,821.5 | 99,397.0 | 0.9564 |
| `B2` | 17,680,154.0 | 15,937,334.0 | 1,734,967.5 | 37,093,926.0 | 186.16 | 175,015.5 | 0.878 | 2.327 | 102.0 | 1,880,126.5 | 24.99% | 50,394.0 | 48,751.5 | 99,563.5 | 0.9563 |
| `B3` | 17,652,656.5 | 15,935,037.5 | 1,724,226.0 | 37,184,041.0 | 186.62 | 173,762.5 | 0.872 | 2.333 | 102.0 | 1,916,591.0 | 25.12% | 50,235.0 | 48,670.5 | 100,827.0 | 0.9562 |
| `B4` | 17,608,133.0 | 15,894,441.0 | 1,715,178.5 | 36,870,563.0 | 185.04 | 174,236.0 | 0.874 | 2.320 | 102.0 | 1,841,928.0 | 25.51% | 50,167.0 | 48,458.0 | 98,953.0 | 0.9566 |
| `B0_dup` | 17,619,307.5 | 15,907,894.5 | 1,710,914.0 | 36,776,986.0 | 184.57 | 174,404.5 | 0.875 | 2.312 | 102.0 | 1,803,903.5 | 25.30% | 49,647.0 | 48,608.0 | 99,356.5 | 0.9567 |

| Contrast (`arm` minus `base`) | Scope / Status | `cycles_total` dMed (`ratMed`, `medRat`, 95% CI) | `cycles_total` medSameRndD | `cycles:u` dMed (`ratMed`, `medRat`) | `cycles:k` dMed (`ratMed`) | `insns:u` dMed (`ratMed`) | `bmiss` dMed (`ratMed`) | `PF` dMed | `L1I_m` (`ratMed`) | `OpC_m` (`ratMed`) | `L2_m` (`ratMed`) | `ops` (`ratMed`) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `B1` vs `B0` | `walk_mode_guard_w` | -27,469.5 (-0.156%, -0.322%, [-0.49%, +0.16%]) | -56,708.0 | -33,889.5 (-0.213%, -0.353%) | +2,348.5 (+0.137%) | +152,582.0 (+0.415%) | -571.0 (-0.327%) | +0.0 | +93,254 (+5.156%) | +91,796 (+3.427%) | +2,420 (+2.484%) | +145,354 (+0.413%) |
| `B2p` vs `B0` | `primary_proto_4helper_p_replay` | +23,574.0 (+0.134%, -0.047%, [-0.21%, +0.25%]) | -8,253.0 | +12,847.0 (+0.081%, -0.080%) | +12,817.0 (+0.750%) | +215,376.0 (+0.586%) | -277.0 (-0.159%) | +0.0 | +45,098 (+2.493%) | +30,940 (+1.155%) | +1,596 (+1.638%) | +207,231 (+0.589%) |
| `B3p` vs `B0` | `primary_proto_wp_replay` | +29,572.0 (+0.168%, +0.104%, [-0.28%, +0.33%]) | +18,370.0 | +24,646.5 (+0.155%, +0.173%) | +2,739.5 (+0.160%) | +327,369.0 (+0.890%) | -819.0 (-0.469%) | -1.0 | +118,549 (+6.555%) | +100,173 (+3.740%) | +1,944 (+1.995%) | +299,884 (+0.852%) |
| `B2` vs `B0` | `extended_all_store_sites_p` | +52,247.0 (+0.296%, +0.047%, [-0.14%, +0.46%]) | +8,287.0 | +19,543.5 (+0.123%, -0.034%) | +26,435.5 (+1.547%) | +316,940.0 (+0.862%) | +396.0 (+0.227%) | +0.0 | +71,490 (+3.953%) | -3,388 (-0.126%) | +2,110 (+2.166%) | +286,582 (+0.814%) |
| `B3` vs `B0` | `extended_all_store_sites_wp` | +24,749.5 (+0.140%, -0.003%, [-0.22%, +0.26%]) | -612.0 | +17,247.0 (+0.108%, -0.052%) | +15,694.0 (+0.919%) | +407,055.0 (+1.107%) | -857.0 (-0.491%) | +0.0 | +107,954 (+5.969%) | +53,086 (+1.982%) | +3,374 (+3.462%) | +370,068 (+1.052%) |
| `B4` vs `B0` | `lex_pp_64B_block_p` | -19,774.0 (-0.112%, -0.157%, [-0.52%, +0.08%]) | -27,696.0 | -23,349.5 (-0.147%, -0.226%) | +6,646.5 (+0.389%) | +93,577.0 (+0.254%) | -383.5 (-0.220%) | +0.0 | +33,291 (+1.841%) | +59,036 (+2.204%) | +1,500 (+1.539%) | +84,421 (+0.240%) |
| `B0_dup` vs `B0` | `identical_arm_noise_control` | -8,599.5 (-0.049%, -0.061%, [-0.47%, +0.23%]) | -10,660.0 | -9,896.0 (-0.062%, -0.170%) | +2,382.0 (+0.139%) | +0.0 (+0.000%) | -215.0 (-0.123%) | +0.0 | -4,734 (-0.262%) | -4,556 (-0.170%) | +1,904 (+1.953%) | -1,981 (-0.006%) |
| `B2` vs `B2p` | `extended_minus_primary_p` | +28,673.0 (+0.162%, +0.153%, [-0.09%, +0.35%]) | +27,039.0 | +6,696.5 (+0.042%, +0.053%) | +13,618.5 (+0.791%) | +101,564.0 (+0.275%) | +673.0 (+0.386%) | +0.0 | +26,392 (+1.424%) | -34,328 (-1.267%) | +514 (+0.519%) | +79,350 (+0.224%) |
| `B3` vs `B3p` | `extended_minus_primary_wp` | -4,822.5 (-0.027%, -0.023%, [-0.17%, +0.13%]) | -4,075.5 | -7,399.5 (-0.046%, -0.089%) | +12,954.5 (+0.757%) | +79,686.0 (+0.215%) | -38.0 (-0.022%) | +1.0 | -10,595 (-0.550%) | -47,088 (-1.695%) | +1,430 (+1.439%) | +70,184 (+0.198%) |

### 2.3 `B-supp-plain__sqlite3-plain` (Supplemental G1-only, explicit `-O0 -w -c -I...` NO `-D`, `denom = 702,364` tokens, `K=8, M=4`)

| Arm | `cycles_total` | `cycles:u` | `cycles:k` | `instructions:u` | `insns/d` | `brn_misp` | `bmiss/d` | `IPC_u` | `PF` |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `B0` | 50,310,349.0 | 46,782,259.0 | 3,525,036.0 | 107,633,807.0 | 153.25 | 530,595.0 | 0.755 | 2.301 | 251.0 |
| `B1` | 50,164,594.5 | 46,612,330.5 | 3,526,818.0 | 108,161,690.0 | 154.00 | 520,605.0 | 0.741 | 2.320 | 251.0 |
| `B2p` | 50,474,013.5 | 46,918,784.5 | 3,505,723.0 | 108,330,790.0 | 154.24 | 526,115.5 | 0.749 | 2.309 | 253.0 |
| `B3p` | 50,297,918.5 | 46,749,098.0 | 3,536,196.0 | 108,722,075.0 | 154.79 | 521,128.5 | 0.742 | 2.326 | 253.0 |
| `B2` | 50,283,377.0 | 46,690,501.5 | 3,529,800.0 | 108,646,577.0 | 154.69 | 525,285.0 | 0.748 | 2.327 | 253.0 |
| `B3` | 50,401,796.0 | 46,850,571.0 | 3,510,625.0 | 108,988,265.0 | 155.17 | 522,410.5 | 0.744 | 2.326 | 253.0 |
| `B4` | 50,264,946.5 | 46,718,563.0 | 3,522,143.0 | 107,989,078.0 | 153.75 | 526,366.0 | 0.749 | 2.311 | 251.0 |
| `B0_dup` | 50,292,259.0 | 46,734,406.0 | 3,535,552.5 | 107,633,807.0 | 153.25 | 531,027.0 | 0.756 | 2.303 | 251.0 |

| Contrast (`arm` minus `base`) | Scope / Status | `cycles_total` dMed (`ratMed`, `medRat`, 95% CI) | `cycles_total` medSameRndD | `cycles:u` dMed (`ratMed`, `medRat`) | `cycles:k` dMed (`ratMed`) | `insns:u` dMed (`ratMed`) | `bmiss` dMed (`ratMed`) | `PF` dMed |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| `B1` vs `B0` | `walk_mode_guard_w` | -145,754.5 (-0.290%, -0.252%, [-0.49%, -0.09%]) | -126,788.5 | -169,928.5 (-0.363%, -0.313%) | +1,782.0 (+0.051%) | +527,883.0 (+0.490%) | -9,990.0 (-1.883%) | +0.0 |
| `B2p` vs `B0` | `primary_proto_4helper_p_replay` | +163,664.5 (+0.325%, +0.202%, [-0.06%, +0.60%]) | +101,310.5 | +136,525.5 (+0.292%, +0.242%) | -19,313.0 (-0.548%) | +696,983.0 (+0.648%) | -4,479.5 (-0.844%) | +2.0 |
| `B3p` vs `B0` | `primary_proto_wp_replay` | -12,430.5 (-0.025%, -0.103%, [-0.21%, +0.11%]) | -51,628.5 | -33,161.0 (-0.071%, -0.082%) | +11,160.0 (+0.317%) | +1,088,268.0 (+1.011%) | -9,466.5 (-1.784%) | +2.0 |
| `B2` vs `B0` | `extended_all_store_sites_p` | -26,972.0 (-0.054%, -0.229%, [-0.38%, +0.08%]) | -115,455.0 | -91,757.5 (-0.196%, -0.223%) | +4,764.0 (+0.135%) | +1,012,770.0 (+0.941%) | -5,310.0 (-1.001%) | +2.0 |
| `B3` vs `B0` | `extended_all_store_sites_wp` | +91,447.0 (+0.182%, +0.161%, [-0.03%, +0.44%]) | +81,026.5 | +68,312.0 (+0.146%, +0.173%) | -14,411.0 (-0.409%) | +1,354,458.0 (+1.258%) | -8,184.5 (-1.543%) | +2.0 |
| `B4` vs `B0` | `lex_pp_64B_block_p` | -45,402.5 (-0.090%, -0.016%, [-0.30%, +0.07%]) | -8,149.5 | -63,696.0 (-0.136%, -0.195%) | -2,893.0 (-0.082%) | +355,271.0 (+0.330%) | -4,229.0 (-0.797%) | +0.0 |
| `B0_dup` vs `B0` | `identical_arm_noise_control` | -18,090.0 (-0.036%, -0.062%, [-0.30%, +0.14%]) | -31,022.0 | -47,853.0 (-0.102%, -0.057%) | +10,516.5 (+0.298%) | +0.0 (+0.000%) | +432.0 (+0.081%) | +0.0 |

## 3. Trial C — Program-Start, Subcommand Dispatch (`C1v2`) & Linked-In `buster-ld` (`C2v2`, Pad 0 Only)

- Uses the reviewed **v2** zero-copy driver (`argc-1, argv+1`, no `stack_argv[256]`; `out_state=new`; plain default flags, NO `-O`). Program-start counts; `C-ctest220` includes `wf_c_launch_timed` launcher overhead **raw** (no subtraction).
- **`C-tiny` (`int x;`, `1` process, ~84% kernel cycles):** `C0_A4R` vs `A6_fresh`: `+48` insns (`+0.665%`), `+0.0` PF, `-0.136%` `cycles_total`; `C1v2` vs `C0_A4R` (`"cc"` dispatch): `+26` insns (`+0.358%`), `+0.0` PF, `-0.539%` `cycles_total`; `C2v2` vs `C1v2` (`buster-ld` linked in): `+1` insn (`+0.014%`), `+0.0` PF, `-0.012%` `cycles_total`; `C2v2` vs `A6_fresh`: `+75` insns (`+1.040%`), `+0.0` PF, `-0.687%` `cycles_total` (`C2_dup` vs `C2v2` = `+0.480%`, max user-cycle copy spread `12.33%` on `A6_committed`).
- **`C-ctest220` (`220` real C units via `wf_c_launch_timed` raw, ~62% kernel cycles):** `C0_A4R` vs `A6_fresh`: `+691,058` insns (`+0.757%`, `+3,141`/file), `+381.5` PF (`+1.73`/file), `+0.417%` `cycles:u`, `+1.209%` `cycles:k`, `+0.884%` `cycles_total`; `C1v2` vs `C0_A4R`: `+6,543` insns (`+0.007%`, `+29.7`/file), `+2.0` PF, `-0.141%` `cycles:u`, `-0.372%` `cycles_total`; `C2v2` vs `C1v2`: `+286` insns (`+0.000%`, `+1.3`/file), `+65.0` PF (`+0.30`/file), `+9,268` `brn_misp` (`+3.675%`), `+118.6k` `Op-Cache` misses (`+1.548%`), `+1.285%` `cycles:u`, `+1.070%` `cycles:k`, `+0.883%` `cycles_total` (*hypothesis:* single-placement code/BPU alignment shift plus larger ELF image page faults, to be separated by multi-pad sweeps); `C2v2` vs `A6_fresh`: `+697,886` insns (`+0.765%`), `+448.5` PF (`+2.04`/file), `+1.564%` `cycles:u`, `+1.411%` `cycles:k`, `+1.396%` `cycles_total` (`C2_dup` vs `C2v2` = `-0.063%` `cycles_total`, `-0.410%` `cycles:u`, `+5` insns).

### 3.1 `C-tiny__tiny` (`denom = 1` process, `K=6, M=4`, `144` slots/group)

| Arm | `cycles_total` | `cycles:u` | `cycles:k` | `instructions:u` | `insns/d` | `brn_misp` | `bmiss/d` | `IPC_u` | `PF` | `L1I_miss` | `OpC_miss%` | `L2_IC_m` | `L2_DC_m` | `L2_tot_m` | `ops/insn` |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `A6_committed` | 231,544.0 | 36,121.0 | 194,686.0 | 7,217.0 | 7217.00 | 174.5 | 174.500 | 0.200 | 41.0 | 7,453.0 | 80.75% | 1,043.5 | 313.5 | 1,356.0 | 2.6988 |
| `A6_fresh` | 232,544.0 | 36,564.0 | 195,699.5 | 7,213.0 | 7213.00 | 137.0 | 137.000 | 0.197 | 42.0 | 7,327.0 | 82.17% | 1,024.0 | 316.0 | 1,355.5 | 2.6988 |
| `C0_A4R` | 232,227.0 | 35,735.5 | 196,705.5 | 7,261.0 | 7261.00 | 133.0 | 133.000 | 0.203 | 42.0 | 6,747.5 | 79.76% | 1,054.5 | 311.0 | 1,373.5 | 2.6860 |
| `C1v2` | 230,976.0 | 34,786.5 | 195,879.0 | 7,287.0 | 7287.00 | 141.5 | 141.500 | 0.209 | 42.0 | 6,304.5 | 80.45% | 1,074.0 | 319.0 | 1,378.5 | 2.6783 |
| `C2v2` | 230,947.5 | 35,118.5 | 196,061.0 | 7,288.0 | 7288.00 | 145.0 | 145.000 | 0.208 | 42.0 | 6,464.0 | 80.72% | 1,072.0 | 314.0 | 1,375.5 | 2.6805 |
| `C2_dup` | 232,056.5 | 35,197.5 | 196,765.5 | 7,288.0 | 7288.00 | 144.0 | 144.000 | 0.207 | 42.0 | 7,056.5 | 80.28% | 1,058.0 | 307.0 | 1,374.5 | 2.6804 |

| Contrast (`arm` minus `base`) | Scope / Status | `cycles_total` dMed (`ratMed`, `medRat`, 95% CI) | `cycles_total` medSameRndD | `cycles:u` dMed (`ratMed`, `medRat`) | `cycles:k` dMed (`ratMed`) | `insns:u` dMed (`ratMed`) | `bmiss` dMed (`ratMed`) | `PF` dMed | `L1I_m` (`ratMed`) | `OpC_m` (`ratMed`) | `L2_m` (`ratMed`) | `ops` (`ratMed`) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `A6_committed` vs `A6_fresh` | `committed_vs_fresh_cc` | -1,000.0 (-0.430%, -0.640%, [-1.22%, +1.63%]) | -1,474.5 | -443.0 (-1.212%, +0.981%) | -1,013.5 (-0.518%) | +4.0 (+0.055%) | +37.5 (+27.372%) | -1.0 | +126 (+1.720%) | +363 (+7.126%) | +0 (+0.037%) | +10 (+0.054%) |
| `C0_A4R` vs `A6_fresh` | `inproc_opt_cc_first_vs_fresh_cc` | -317.0 (-0.136%, -0.122%, [-0.91%, +1.05%]) | -282.5 | -828.5 (-2.266%, -2.193%) | +1,006.0 (+0.514%) | +48.0 (+0.665%) | -4.0 (-2.920%) | +0.0 | -580 (-7.909%) | -137 (-2.689%) | +18 (+1.328%) | +36 (+0.188%) |
| `C1v2` vs `C0_A4R` | `pure_cc_subcmd_dispatch_no_stack_copy` | -1,251.0 (-0.539%, -0.775%, [-1.51%, +0.37%]) | -1,790.5 | -949.0 (-2.656%, -3.009%) | -826.5 (-0.420%) | +26.0 (+0.358%) | +8.5 (+6.391%) | +0.0 | -443 (-6.565%) | +130 (+2.623%) | +5 (+0.364%) | +14 (+0.072%) |
| `C2v2` vs `C1v2` | `pure_buster_ld_linked_in` | -28.5 (-0.012%, +0.340%, [-0.50%, +0.59%]) | +772.0 | +332.0 (+0.954%, +1.714%) | +182.0 (+0.093%) | +1.0 (+0.014%) | +3.5 (+2.473%) | +0.0 | +160 (+2.530%) | +56 (+1.091%) | -3 (-0.218%) | +18 (+0.095%) |
| `C2v2` vs `C0_A4R` | `dispatch_plus_ld_linked_in` | -1,279.5 (-0.551%, +0.279%, [-1.54%, +0.33%]) | +643.5 | -617.0 (-1.727%, -0.695%) | -644.5 (-0.328%) | +27.0 (+0.372%) | +12.0 (+9.023%) | +0.0 | -284 (-4.202%) | +186 (+3.742%) | +2 (+0.146%) | +32 (+0.167%) |
| `C2v2` vs `A6_fresh` | `full_unified_cc_ld_opt_vs_fresh_cc` | -1,596.5 (-0.687%, -0.443%, [-1.17%, +0.20%]) | -1,020.5 | -1,445.5 (-3.953%, -2.636%) | +361.5 (+0.185%) | +75.0 (+1.040%) | +8.0 (+5.839%) | +0.0 | -863 (-11.778%) | +48 (+0.952%) | +20 (+1.475%) | +69 (+0.354%) |
| `C2_dup` vs `C2v2` | `identical_arm_noise_control` | +1,109.0 (+0.480%, +0.439%, [-0.66%, +1.18%]) | +1,005.0 | +79.0 (+0.225%, -1.672%) | +704.5 (+0.359%) | +0.0 (+0.000%) | -1.0 (-0.690%) | +0.0 | +592 (+9.166%) | -74 (-1.429%) | -1 (-0.073%) | -0 (-0.003%) |

### 3.2 `C-ctest220__ctest220` (`denom = 220` processes incl. launcher raw, `K=6, M=4`, `144` slots/group)

| Arm | `cycles_total` | `cycles:u` | `cycles:k` | `instructions:u` | `insns/d` | `brn_misp` | `bmiss/d` | `IPC_u` | `PF` | `L1I_miss` | `OpC_miss%` | `L2_IC_m` | `L2_DC_m` | `L2_tot_m` | `ops/insn` |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `A6_committed` | 115,500,716.5 | 43,719,683.0 | 71,711,234.5 | 91,332,408.5 | 415147.31 | 251,130.5 | 1141.502 | 2.089 | 11185.0 | 6,787,667.5 | 38.13% | 488,017.0 | 277,101.0 | 766,901.5 | 0.9840 |
| `A6_fresh` | 115,869,879.5 | 43,934,396.5 | 71,975,923.5 | 91,266,094.5 | 414845.88 | 259,710.0 | 1180.500 | 2.077 | 11191.5 | 6,491,903.5 | 38.05% | 483,097.5 | 275,131.5 | 757,952.5 | 0.9845 |
| `C0_A4R` | 116,893,887.0 | 44,117,488.5 | 72,846,298.0 | 91,957,152.5 | 417987.06 | 253,696.5 | 1153.166 | 2.084 | 11573.0 | 6,933,883.0 | 37.70% | 476,270.0 | 277,042.0 | 758,380.5 | 0.9848 |
| `C1v2` | 116,459,116.0 | 44,055,140.5 | 72,218,679.5 | 91,963,695.5 | 418016.80 | 252,178.5 | 1146.266 | 2.087 | 11575.0 | 6,855,951.5 | 37.68% | 482,265.0 | 282,214.0 | 766,314.5 | 0.9849 |
| `C2v2` | 117,487,195.0 | 44,621,403.0 | 72,991,626.5 | 91,963,981.0 | 418018.10 | 261,447.0 | 1188.395 | 2.061 | 11640.0 | 6,909,718.0 | 37.51% | 485,167.5 | 281,671.0 | 771,731.0 | 0.9851 |
| `C2_dup` | 117,412,983.5 | 44,438,655.0 | 72,900,304.5 | 91,963,986.0 | 418018.12 | 260,784.5 | 1185.384 | 2.069 | 11640.5 | 6,896,381.0 | 37.66% | 487,263.5 | 279,404.5 | 767,356.5 | 0.9851 |

| Contrast (`arm` minus `base`) | Scope / Status | `cycles_total` dMed (`ratMed`, `medRat`, 95% CI) | `cycles_total` medSameRndD | `cycles:u` dMed (`ratMed`, `medRat`) | `cycles:k` dMed (`ratMed`) | `insns:u` dMed (`ratMed`) | `bmiss` dMed (`ratMed`) | `PF` dMed | `L1I_m` (`ratMed`) | `OpC_m` (`ratMed`) | `L2_m` (`ratMed`) | `ops` (`ratMed`) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `A6_committed` vs `A6_fresh` | `committed_vs_fresh_cc` | -369,163.0 (-0.319%, -0.352%, [-1.73%, +1.06%]) | -409,032.0 | -214,713.5 (-0.489%, -0.281%) | -264,689.0 (-0.368%) | +66,314.0 (+0.073%) | -8,579.5 (-3.303%) | -6.5 | +295,764 (+4.556%) | +34,324 (+0.441%) | +8,949 (+1.181%) | +16,868 (+0.019%) |
| `C0_A4R` vs `A6_fresh` | `inproc_opt_cc_first_vs_fresh_cc` | +1,024,007.5 (+0.884%, +1.215%, [-0.62%, +2.21%]) | +1,393,380.0 | +183,092.0 (+0.417%, +0.479%) | +870,374.5 (+1.209%) | +691,058.0 (+0.757%) | -6,013.5 (-2.315%) | +381.5 | +441,980 (+6.808%) | -90,493 (-1.162%) | +428 (+0.056%) | +709,484 (+0.790%) |
| `C1v2` vs `C0_A4R` | `pure_cc_subcmd_dispatch_no_stack_copy` | -434,771.0 (-0.372%, -0.695%, [-1.77%, +0.38%]) | -808,975.0 | -62,348.0 (-0.141%, -0.209%) | -627,618.5 (-0.862%) | +6,543.0 (+0.007%) | -1,518.0 (-0.598%) | +2.0 | -77,932 (-1.124%) | -37,425 (-0.486%) | +7,934 (+1.046%) | +11,307 (+0.012%) |
| `C2v2` vs `C1v2` | `pure_buster_ld_linked_in` | +1,028,079.0 (+0.883%, +1.062%, [+0.29%, +1.95%]) | +1,227,382.5 | +566,262.5 (+1.285%, +1.195%) | +772,947.0 (+1.070%) | +285.5 (+0.000%) | +9,268.5 (+3.675%) | +65.0 | +53,766 (+0.784%) | +118,585 (+1.548%) | +5,416 (+0.707%) | +21,574 (+0.024%) |
| `C2v2` vs `C0_A4R` | `dispatch_plus_ld_linked_in` | +593,308.0 (+0.508%, +0.302%, [-0.75%, +1.68%]) | +353,640.5 | +503,914.5 (+1.142%, +0.971%) | +145,328.5 (+0.200%) | +6,828.5 (+0.007%) | +7,750.5 (+3.055%) | +67.0 | -24,165 (-0.349%) | +81,160 (+1.054%) | +13,350 (+1.760%) | +32,882 (+0.036%) |
| `C2v2` vs `A6_fresh` | `full_unified_cc_ld_opt_vs_fresh_cc` | +1,617,315.5 (+1.396%, +1.494%, [+0.13%, +2.73%]) | +1,729,840.0 | +687,006.5 (+1.564%, +1.331%) | +1,015,703.0 (+1.411%) | +697,886.5 (+0.765%) | +1,737.0 (+0.669%) | +448.5 | +417,814 (+6.436%) | -9,333 (-0.120%) | +13,778 (+1.818%) | +742,366 (+0.826%) |
| `C2_dup` vs `C2v2` | `identical_arm_noise_control` | -74,211.5 (-0.063%, -0.574%, [-1.26%, +0.82%]) | -674,743.5 | -182,748.0 (-0.410%, -0.260%) | -91,322.0 (-0.125%) | +5.0 (+0.000%) | -662.5 (-0.253%) | +0.5 | -13,337 (-0.193%) | +37,225 (+0.479%) | -4,374 (-0.567%) | -1,366 (-0.002%) |

## 4. Trial D — Single Shared Statement Walk (`D1v2` vs `D0`, **DIAGNOSTIC ONLY**, Pad 0 Only)

> **DIAGNOSTIC ONLY (UNWAIVED HOT-BUDGET FAILURE):** `D1v2`'s counted B1 hot set grew from `24,145 B` (`D0`) to **`27,668 B`** (**`+3,523 B` growth; `+3,092 B` above the `24,576 B` / `24 KiB` limit**). It is **NOT** a shippable candidate. Both `-O0` (real unmodified forced capture preserved) and `-O2` compare byte-equal against `D0` at their respective optimization levels.

- **Measured pad-0 deltas (`D1v2` minus `D0`):**
  - `instructions:u`: `+0.587%` (`+1.18`/tok, `D-O0 shell`), `+0.812%` (`+1.38`/tok, `D-O0 sqlite3`), `+0.187%` (`+1.03`/tok, `D-O2 shell`), `+0.212%` (`+1.14`/tok, `D-O2 sqlite3`); `ex_ret_ops:u`: `+0.610%`, `+0.858%`, `+0.195%`, `+0.221%`.
  - `brn_misp`: `-0.086%` (`D-O0 shell`), `+0.045%` (`D-O0 sqlite3`), `-0.305%` (`D-O2 shell`), `-0.136%` (`D-O2 sqlite3`).
  - Frontend counters: `L1I_miss` `+0.747%` (`D-O0 shell`), `+2.643%` (`D-O0 sqlite3`), `+1.853%` (`D-O2 shell`), `+1.776%` (`D-O2 sqlite3`, with `Op-Cache miss` `+1.927%` and `L2_tot_m` `+1.867%`).
  - `cycles_total` at pad 0: `+0.358%` (`D-O0 shell`), `+0.009%` (`D-O0 sqlite3`), `-0.210%` (`D-O2 shell`), `-0.054%` (`D-O2 sqlite3`), vs `D0_dup` vs `D0` noise `-0.284%`, `-0.184%`, `-0.074%`, `-0.198%` (not a speedup claim).

### 4.1 `D-O0__sqlite3` (sweep `-O0`, `denom = 689,270` tokens, `K=3, M=8`, `72` slots/group)

| Arm | `cycles_total` | `cycles:u` | `cycles:k` | `instructions:u` | `insns/d` | `brn_misp` | `bmiss/d` | `IPC_u` | `PF` | `L1I_miss` | `OpC_miss%` | `L2_IC_m` | `L2_DC_m` | `L2_tot_m` | `ops/insn` |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `D0` | 54,553,746.0 | 50,141,609.5 | 4,396,179.5 | 117,042,001.0 | 169.81 | 554,685.5 | 0.805 | 2.334 | 503.0 | 5,568,401.0 | 23.56% | 129,689.0 | 153,264.5 | 282,832.0 | 0.9605 |
| `D1v2` | 54,558,565.5 | 50,187,832.5 | 4,342,170.5 | 117,991,997.5 | 171.18 | 554,937.0 | 0.805 | 2.351 | 503.0 | 5,715,572.5 | 23.55% | 129,656.5 | 153,637.0 | 281,308.5 | 0.9610 |
| `D0_dup` | 54,453,102.0 | 50,117,779.0 | 4,319,257.0 | 117,042,002.5 | 169.81 | 554,790.5 | 0.805 | 2.335 | 503.0 | 5,586,175.5 | 23.55% | 126,898.0 | 154,006.5 | 281,284.0 | 0.9606 |

| Contrast (`arm` minus `base`) | Scope / Status | `cycles_total` dMed (`ratMed`, `medRat`, 95% CI) | `cycles_total` medSameRndD | `cycles:u` dMed (`ratMed`, `medRat`) | `cycles:k` dMed (`ratMed`) | `insns:u` dMed (`ratMed`) | `bmiss` dMed (`ratMed`) | `PF` dMed | `L1I_m` (`ratMed`) | `OpC_m` (`ratMed`) | `L2_m` (`ratMed`) | `ops` (`ratMed`) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `D1v2` vs `D0` | `diag_shared_stmt_walk_O0_over_24KiB` | +4,819.5 (+0.009%, +0.069%, [-0.23%, +0.23%]) | +37,811.0 | +46,223.0 (+0.092%, +0.090%) | -54,009.0 (-1.229%) | +949,996.5 (+0.812%) | +251.5 (+0.045%) | +0.0 | +147,172 (+2.643%) | +42,007 (+0.515%) | -1,524 (-0.539%) | +964,652 (+0.858%) |
| `D0_dup` vs `D0` | `identical_arm_noise_control` | -100,644.0 (-0.184%, -0.075%, [-0.35%, +0.49%]) | -41,258.0 | -23,830.5 (-0.048%, +0.103%) | -76,922.5 (-1.750%) | +1.5 (+0.000%) | +105.0 (+0.019%) | +0.0 | +17,774 (+0.319%) | -9,564 (-0.117%) | -1,548 (-0.547%) | +2,128 (+0.002%) |

### 4.2 `D-O0__shell` (`-O0`, `denom = 199,255` tokens, `K=3, M=8`, `72` slots/group)

| Arm | `cycles_total` | `cycles:u` | `cycles:k` | `instructions:u` | `insns/d` | `brn_misp` | `bmiss/d` | `IPC_u` | `PF` | `L1I_miss` | `OpC_miss%` | `L2_IC_m` | `L2_DC_m` | `L2_tot_m` | `ops/insn` |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `D0` | 19,761,535.5 | 17,311,346.0 | 2,457,023.0 | 39,997,786.0 | 200.74 | 186,184.0 | 0.934 | 2.310 | 245.0 | 2,358,152.0 | 27.54% | 40,300.0 | 60,727.0 | 100,739.5 | 0.9549 |
| `D1v2` | 19,832,366.0 | 17,365,666.5 | 2,439,357.0 | 40,232,633.0 | 201.92 | 186,024.0 | 0.934 | 2.317 | 245.0 | 2,375,765.5 | 27.24% | 41,352.0 | 59,422.0 | 100,494.0 | 0.9551 |
| `D0_dup` | 19,705,367.5 | 17,270,822.5 | 2,443,602.0 | 39,997,786.0 | 200.74 | 186,305.5 | 0.935 | 2.316 | 244.5 | 2,354,350.5 | 27.52% | 40,537.5 | 60,272.5 | 101,271.5 | 0.9549 |

| Contrast (`arm` minus `base`) | Scope / Status | `cycles_total` dMed (`ratMed`, `medRat`, 95% CI) | `cycles_total` medSameRndD | `cycles:u` dMed (`ratMed`, `medRat`) | `cycles:k` dMed (`ratMed`) | `insns:u` dMed (`ratMed`) | `bmiss` dMed (`ratMed`) | `PF` dMed | `L1I_m` (`ratMed`) | `OpC_m` (`ratMed`) | `L2_m` (`ratMed`) | `ops` (`ratMed`) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `D1v2` vs `D0` | `diag_shared_stmt_walk_O0_over_24KiB` | +70,830.5 (+0.358%, +0.328%, [+0.01%, +0.87%]) | +64,703.0 | +54,320.5 (+0.314%, +0.485%) | -17,666.0 (-0.719%) | +234,847.0 (+0.587%) | -160.0 (-0.086%) | +0.0 | +17,614 (+0.747%) | -23,158 (-0.712%) | -246 (-0.244%) | +232,986 (+0.610%) |
| `D0_dup` vs `D0` | `identical_arm_noise_control` | -56,168.0 (-0.284%, -0.219%, [-0.51%, +0.03%]) | -43,141.5 | -40,523.5 (-0.234%, -0.111%) | -13,421.0 (-0.546%) | +0.0 (+0.000%) | +121.5 (+0.065%) | -0.5 | -3,802 (-0.161%) | -4,996 (-0.154%) | +532 (+0.528%) | +221 (+0.001%) |

### 4.3 `D-O2__sqlite3` (sweep `-O2`, `denom = 690,257` tokens, `K=3, M=8`, `72` slots/group)

| Arm | `cycles_total` | `cycles:u` | `cycles:k` | `instructions:u` | `insns/d` | `brn_misp` | `bmiss/d` | `IPC_u` | `PF` | `L1I_miss` | `OpC_miss%` | `L2_IC_m` | `L2_DC_m` | `L2_tot_m` | `ops/insn` |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `D0` | 189,190,921.0 | 180,367,565.5 | 8,809,153.0 | 371,723,693.0 | 538.53 | 2,386,365.5 | 3.457 | 2.061 | 755.0 | 23,493,552.0 | 26.60% | 430,147.0 | 506,727.5 | 938,280.0 | 0.9484 |
| `D1v2` | 189,088,482.0 | 180,304,087.5 | 8,803,329.0 | 372,513,288.0 | 539.67 | 2,383,123.0 | 3.453 | 2.066 | 756.0 | 23,910,725.5 | 27.12% | 457,382.0 | 518,517.0 | 955,796.5 | 0.9485 |
| `D0_dup` | 188,816,849.0 | 180,081,497.0 | 8,747,166.5 | 371,723,693.0 | 538.53 | 2,384,699.0 | 3.455 | 2.064 | 755.0 | 23,457,962.5 | 26.62% | 428,358.5 | 506,960.5 | 942,807.0 | 0.9484 |

| Contrast (`arm` minus `base`) | Scope / Status | `cycles_total` dMed (`ratMed`, `medRat`, 95% CI) | `cycles_total` medSameRndD | `cycles:u` dMed (`ratMed`, `medRat`) | `cycles:k` dMed (`ratMed`) | `insns:u` dMed (`ratMed`) | `bmiss` dMed (`ratMed`) | `PF` dMed | `L1I_m` (`ratMed`) | `OpC_m` (`ratMed`) | `L2_m` (`ratMed`) | `ops` (`ratMed`) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `D1v2` vs `D0` | `diag_shared_stmt_walk_O2_over_24KiB` | -102,439.0 (-0.054%, -0.063%, [-0.15%, +0.07%]) | -118,897.5 | -63,478.0 (-0.035%, -0.035%) | -5,824.0 (-0.066%) | +789,595.0 (+0.212%) | -3,242.5 (-0.136%) | +1.0 | +417,174 (+1.776%) | +675,380 (+1.927%) | +17,516 (+1.867%) | +780,000 (+0.221%) |
| `D0_dup` vs `D0` | `identical_arm_noise_control` | -374,072.0 (-0.198%, -0.230%, [-0.44%, -0.04%]) | -435,516.5 | -286,068.5 (-0.159%, -0.228%) | -61,986.5 (-0.704%) | +0.0 (+0.000%) | -1,666.5 (-0.070%) | +0.0 | -35,590 (-0.151%) | +52,236 (+0.149%) | +4,527 (+0.482%) | +1,090 (+0.000%) |

### 4.4 `D-O2__shell` (`-O2`, `denom = 200,428` tokens, `K=3, M=8`, `72` slots/group)

| Arm | `cycles_total` | `cycles:u` | `cycles:k` | `instructions:u` | `insns/d` | `brn_misp` | `bmiss/d` | `IPC_u` | `PF` | `L1I_miss` | `OpC_miss%` | `L2_IC_m` | `L2_DC_m` | `L2_tot_m` | `ops/insn` |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `D0` | 53,964,232.0 | 49,503,899.0 | 4,376,941.0 | 110,696,676.0 | 552.30 | 605,339.5 | 3.020 | 2.236 | 443.0 | 6,862,836.0 | 26.85% | 166,555.0 | 146,807.5 | 311,572.5 | 0.9452 |
| `D1v2` | 53,850,732.0 | 49,421,093.5 | 4,384,430.0 | 110,903,245.5 | 553.33 | 603,494.5 | 3.011 | 2.244 | 444.0 | 6,990,015.0 | 27.09% | 164,136.5 | 147,769.5 | 308,910.0 | 0.9453 |
| `D0_dup` | 53,924,329.0 | 49,498,171.0 | 4,374,189.5 | 110,696,677.0 | 552.30 | 605,173.5 | 3.019 | 2.236 | 442.0 | 6,871,782.5 | 26.86% | 157,306.5 | 146,643.5 | 308,581.0 | 0.9453 |

| Contrast (`arm` minus `base`) | Scope / Status | `cycles_total` dMed (`ratMed`, `medRat`, 95% CI) | `cycles_total` medSameRndD | `cycles:u` dMed (`ratMed`, `medRat`) | `cycles:k` dMed (`ratMed`) | `insns:u` dMed (`ratMed`) | `bmiss` dMed (`ratMed`) | `PF` dMed | `L1I_m` (`ratMed`) | `OpC_m` (`ratMed`) | `L2_m` (`ratMed`) | `ops` (`ratMed`) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `D1v2` vs `D0` | `diag_shared_stmt_walk_O2_over_24KiB` | -113,500.0 (-0.210%, -0.230%, [-0.42%, -0.02%]) | -123,837.0 | -82,805.5 (-0.167%, -0.262%) | +7,489.0 (+0.171%) | +206,569.5 (+0.187%) | -1,845.0 (-0.305%) | +1.0 | +127,179 (+1.853%) | +75,039 (+0.775%) | -2,662 (-0.855%) | +204,055 (+0.195%) |
| `D0_dup` vs `D0` | `identical_arm_noise_control` | -39,903.0 (-0.074%, -0.143%, [-0.43%, +0.11%]) | -76,853.0 | -5,728.0 (-0.012%, -0.099%) | -2,751.5 (-0.063%) | +1.0 (+0.000%) | -166.0 (-0.027%) | -1.0 | +8,946 (+0.130%) | +5,546 (+0.057%) | -2,992 (-0.960%) | +974 (+0.001%) |

## 5. Noise Controls, Copy/Position Spreads, Cross-Series Repeatability & `#7187` Reference Audit

### 5.1 Duplicate-Arm, Copy-Spread & Position-Spread Summary (`G1` `cycles_total` & `cycles:u`)

Copy spread (`max/min - 1` across the 4 fixed non-reflink copies) and position spread (`max/min - 1` across the `K` positions in a round) quantify observed dispersion within each single pad-0 run; `dup vs base` measures identical-binary noise across independent 4-copy inode draws.

| Dataset | Max Copy Spread (`cycles_total`) | Max Pos Spread (`cycles_total`) | Max Copy Spread (`cycles:u`) | Identical-Arm Noise Control (`dup` minus `base`) |
|---|---:|---:|---:|---|
| `A__shell` | 0.72% (`A6`) | 1.19% (`A4`) | 0.73% (`A4R`) | `A6_dup` vs `A6`: `cyc_tot` +0.030%, `cyc_u` -0.067%, `insns` +0 |
| `A__sqlite3` | 0.69% (`A1`) | 2.34% (`A1`) | 0.74% (`A1b`) | `A6_dup` vs `A6`: `cyc_tot` -0.022%, `cyc_u` +0.063%, `insns` +1 |
| `A-supp-plain__sqlite3-plain` | 1.92% (`A5`) | 2.08% (`A1`) | 1.98% (`A5`) | `A6_dup` vs `A6`: `cyc_tot` +0.080%, `cyc_u` -0.055%, `insns` +1 |
| `B__shell` | 0.75% (`B0_dup`) | 1.25% (`B4`) | 0.88% (`B0_dup`) | `B0_dup` vs `B0`: `cyc_tot` -0.049%, `cyc_u` -0.062%, `insns` +0 |
| `B__sqlite3` | 1.37% (`B2p`) | 1.02% (`B2p`) | 1.06% (`B2p`) | `B0_dup` vs `B0`: `cyc_tot` -0.476%, `cyc_u` -0.445%, `insns` +0 |
| `B-supp-plain__sqlite3-plain` | 1.04% (`B3`) | 0.60% (`B2`) | 1.14% (`B3`) | `B0_dup` vs `B0`: `cyc_tot` -0.036%, `cyc_u` -0.102%, `insns` +0 |
| `C-tiny__tiny` | 2.51% (`C2_dup`) | 4.78% (`A6_committed`) | 12.33% (`A6_committed`) | `C2_dup` vs `C2v2`: `cyc_tot` +0.480%, `cyc_u` +0.225%, `insns` +0 |
| `C-ctest220__ctest220` | 4.27% (`C2v2`) | 3.41% (`C1v2`) | 1.23% (`A6_committed`) | `C2_dup` vs `C2v2`: `cyc_tot` -0.063%, `cyc_u` -0.410%, `insns` +5 |
| `D-O0__shell` | 1.21% (`D1v2`) | 0.57% (`D1v2`) | 1.45% (`D1v2`) | `D0_dup` vs `D0`: `cyc_tot` -0.284%, `cyc_u` -0.234%, `insns` +0 |
| `D-O0__sqlite3` | 3.22% (`D0_dup`) | 0.41% (`D1v2`) | 3.49% (`D0_dup`) | `D0_dup` vs `D0`: `cyc_tot` -0.184%, `cyc_u` -0.048%, `insns` +2 |
| `D-O2__shell` | 0.61% (`D0_dup`) | 0.13% (`D0`) | 0.67% (`D0`) | `D0_dup` vs `D0`: `cyc_tot` -0.074%, `cyc_u` -0.012%, `insns` +1 |
| `D-O2__sqlite3` | 0.46% (`D0_dup`) | 0.22% (`D0_dup`) | 0.45% (`D0_dup`) | `D0_dup` vs `D0`: `cyc_tot` -0.198%, `cyc_u` -0.159%, `insns` +0 |

### 5.2 Cross-Series Identical-Binary Repeatability (Separate Holds & Independent 4-Copy Inode Draws)

| Binary / Comparison (`Series 2` minus `Series 1`) | `instructions:u` (`S1` vs `S2`) | `cycles:u` delta | `cycles_total` delta |
|---|---:|---:|---:|
| `A__shell:A1` vs `D-O0__shell:D0` | 39,997,787 vs 39,997,786 (`-1`) | +0.016% | -0.876% |
| `A__sqlite3:A1` vs `D-O0__sqlite3:D0` | 117,042,001 vs 117,042,001 (`+0`) | -0.697% | -1.230% |
| `A__shell:A6_committed` vs `B__shell:B0` | 36,776,986 vs 36,776,986 (`+0`) | +0.458% | +0.344% |
| `A__sqlite3:A6_committed` vs `B__sqlite3:B0` | 104,821,179 vs 104,821,179 (`+0`) | +0.493% | +0.468% |
| `A-supp-plain__sqlite3-plain:A6_committed` vs `B-supp-plain__sqlite3-plain:B0` | 107,633,807 vs 107,633,807 (`+0`) | +0.098% | +0.051% |

### 5.3 `#7187` Historical Reference Separation & Live Plain vs Sweep SQLite Comparison

Two **SEPARATE** prior records feed `#7187` and must **NOT** be conflated:
- **`buster-performance@a2850f7761` (`one-executable-review-2026-12-31`, December 31):** reported a rounded **`104.107M`** instruction count for `buster-cc` on `sqlite3.c`; its `scripts/run-2.sh` is explicitly marked **reconstructed** (plain `-w -c sqlite3.c -o out.o` without `-D`, and without explicit `-O0` or `-I...`). The exact original command and token denominator behind `104.107M` are not proven historically.
- **`wavefront-4961-strict-10x-2026-12-26/tables/metrics.tsv` (December 26, frozen `buster` `1ddb37edc7`):** a **SEPARATE** record that supplied `#7187`'s `689,270` (`sqlite3` sweep flags) and `199,255` (`shell`) token denominators.
- Dividing `2026-12-31`'s `104.107M` by `2026-12-26`'s `689,270` sweep denominator yields `151.04 insns/tok`, whereas dividing by the verified `702,364` plain denominator yields `148.22 insns/tok` (`+1.900%` token count difference). Our live supplemental plain runs use explicit **`-O0 -w -c -I...`** (which also differs from bare default `buster-cc -w -c` in the reconstructed script) and are kept strictly separate from sweep-flag runs (`-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION`):

| Mode / Provenance | Arm | Verified Tokens | `instructions:u` | `insns/tok` | `brn_misp` (`bmiss/tok`) | `IPC_u` | `cycles:u` | `cycles:k` | `cycles_total` |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Dec 31 `one-executable-review-2026-12-31@a2850f7761` (rounded; `run-2.sh` reconstructed; denominator borrowed from Dec 26 `1ddb37edc7`) | historical `buster-cc` | `702,364` (plain) vs `689,270` (sweep) | `~104,107,000` (rounded) | `148.22` (plain) / `151.04` (sweep) | — | — | — | — | — |
| Live supplemental plain (`-O0 -w -c -I...`, NO `-D`) | `A6_committed` | `702,364` | `107,633,807` | `153.25` | `531,128` (`0.756`) | `2.303` | `46,736,624` | `3,516,523` | `50,284,581` |
| Live supplemental plain (fresh layout) | `A6` | `702,364` | `107,586,118` | `153.18` | `526,034` (`0.749`) | `2.303` | `46,714,380` | `3,474,571` | `50,195,964` |
| Live supplemental plain (Series B repeat) | `B0` | `702,364` | `107,633,807` | `153.25` | `530,595` (`0.755`) | `2.301` | `46,782,259` | `3,525,036` | `50,310,349` |
| Live sweep (`-O0 -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I...`) | `A6_committed` | `689,270` | `104,821,179` | `152.08` | `520,320` (`0.755`) | `2.307` | `45,438,665` | `3,037,627` | `48,485,256` |
| Live sweep (fresh layout) | `A6` | `689,270` | `104,774,555` | `152.01` | `514,977` (`0.747`) | `2.313` | `45,290,561` | `2,981,087` | `48,283,780` |
| Live sweep (Series B repeat) | `B0` | `689,270` | `104,821,179` | `152.08` | `520,714` (`0.755`) | `2.296` | `45,662,706` | `3,046,126` | `48,712,140` |

## 6. File Map & Archived Raw Evidence (`counts-live/`)

- `INDEX.md` — this verified summary (all numbers generated directly from `master-summary.json` and raw logs).
- `shell-path-length-and-env-proof.txt` — controlled `minipc` proof of the `shell.o` `+2,720 B` (`= 85 x 32 B`) `__FILE__` path-length/spelling identity (including bit-for-bit `unshare -rm` reproduction of all 3 `benchpress` hashes) and exact `+2` pointers / `+59 B` `perf` child env diff.
- `live-20270101T004243Z/locks-ledger.tsv` & `locks/*.log` — all 57 hold records (54 `rc=0`, 3 preserved `rc=1` `$GROUPS=1000` failures; paths redacted to `<STAGE>`/`<INPUTS>` in published copy).
- `live-20270101T004243Z/sanity/` — Phase 0a `perf stat -vvv --no-scale` logs (`G1`–`G4`) + `direct-env.log`.
- `live-20270101T004243Z/census/` — Phase 0b 5 CPU-2 pinned `benchpress` token censuses.
- `live-20270101T004243Z/preflight/` & `postflight/` — Phase 0c independent `benchpress` preflight & Phase 3 mandatory postflight (`series-c-{preflight,postflight}.{tsv,log}`, `benchpress-preflight-{summary.txt,identity.tsv}`, `staged-files-post-sha256.txt`).
- `live-20270101T004243Z/manifests/` — `known-arms-registry.tsv`, `ctest220-benchpress-pinned.list`, and all 12 verified `series-*.manifest` files.
- `live-20270101T004243Z/{A,A-supp-plain,B,B-supp-plain,C-tiny,C-ctest220,D-O0,D-O2}/` — all 42 untouched `raw-slots-*.tsv` and sanitized `run-meta-*.txt` files on `main`; all 42 untouched `raw-perf-*.jsonl` files (containing `# slot cycle=... rot=...` markers + raw `perf stat -j --no-scale` JSON) archived in `../ARCHIVED.tsv` via `.github/scripts/archive.sh` for fast session clones with permanent Git history retrieval.
- `live-20270101T004243Z/aggregates/agg-*.txt` — all 42 full unrounded `wf_count_aggregate.py` reports on `main` (`aggregates/master-summary.json`, `1.52 MB`, archived in `../ARCHIVED.tsv` via `.github/scripts/archive.sh`).
- `analyze_live_counts.py`, `build_index.py`, `sha256sums.txt` — offline verifier/aggregator, report builder, and complete SHA-256 manifest.
