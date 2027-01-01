# Trial #7195 Hardened v2 Counts Protocol, Minimal C Launcher & `minipc` Preflight Index (Step 1 of `#7187`)

**Status:** Hardened v2 `minipc` preparation, offline pre/post fault proofs, 12-manifest preflight & final `benchpress` orchestration scripts (used for the completed live Pad-0 counts in `../counts-live/INDEX.md`; timing sweeps remain pending). (Reviewed Trial D preparation published separately to `buster14a/buster-performance@83b18ea8b44f30d87fe4b755466fb75e31439769`, both workflows `success`.)
- Frozen `buster` commit: `f52284f6477a5f5e152c898d10e7bf29f80410f1` (tree `ee0e46f44f4734fb1315e51768bea11fe3b11a1f`)
- Parent worktree branch: `neon/astra-7187-7195` (clean, `0` dirty entries, `./build/dco status` opt-in active).
- All C tooling (`tools/wf_c_launch_timed.c`, `tools/wf_count_driver.c`) compiled cleanly with pinned Clang `23.1.4` (`-O2 -Wall -Wextra -Werror`) and verified **`single_return: 0 functions break the rule`**.
- **Scope:** All counts are **ONE PLACEMENT (pad 0) ONLY — NO speed qualification**. Trial D (`D1v2`, `27,668 B > 24,576 B`) is strictly **diagnostic-only, never shippable**.
- All paths below are relative to `build/evidence-7195/counts-prep/`.

## 1. Real Synchronized Zen 5 HW Brace Event Groups (`G1..G4`, `--no-scale`, Zero `0x81`)

All symbolic names and raw encodings verified verbatim from live `benchpress` `perf list --details` (`../trial-a/benchpress-config-and-perf-list.txt`; Ryzen 7 9700X, kernel `6.18.50-2-lts`, `perf 7.2.9-1`, `nmi_watchdog=1` => **5 free core HW PMCs**, CPU `2` with SMT sibling CPU `10` offline). Hardware counters in every group run inside one synchronized `{...}` brace group under **`perf stat -j --no-scale`** (never scaled silently; generic `L1-icache-load-misses` / `0x81` hardcoded-forbidden).

| Group | HW + SW | Exact `-e` Event Expression (`--no-scale`) | Strict Per-Slot Validation (`tools/wf_count_driver.c` v2) |
| --- | --- | --- | --- |
| **`G1`** | 5 HW `{group}` + 2 SW | `{cycles:u,cycles:k,instructions:u,ex_ret_brn:u,ex_ret_brn_misp:u},page-faults,minor-faults` | Every requested event seen **exactly once** (rejects duplicates incl. `cpu/cycles/u` aliases & extra rows); strict numeric termination (rejects `100oops`); `pcnt-running >= 99.5%` & `<= 100.000001%` and `event-runtime > 0` logged per counter; `cycles:u > 0`, `cycles:k > 0`, `instructions:u > 0`, `misp <= brn` |
| **`G2`** | 5 HW `{group}` | `{ic_tag_hit_miss.instruction_cache_miss:u,ic_cache_fill_l2:u,ic_cache_fill_sys:u,op_cache_hit_miss.op_cache_miss:u,op_cache_hit_miss.all_op_cache_accesses:u}` | Exact 1-to-1 event match; `pcnt-running >= 99.5%`, `event-runtime > 0`; `all_op_cache_accesses > 0`, `op_cache_miss <= all_op_cache_accesses` |
| **`G3`** | 5 HW `{group}` | `{l2_cache_req_stat.ic_access_in_l2:u,l2_cache_req_stat.ic_hit_in_l2:u,l2_cache_req_stat.dc_access_in_l2:u,l2_cache_req_stat.dc_hit_in_l2:u,l2_cache_req_stat.ic_dc_miss_in_l2:u}` | Exact 1-to-1 event match; `ic_hit <= ic_acc`, `dc_hit <= dc_acc`; **EXACT integer L2 IC+DC check `l2_diff == 0`** (NO arbitrary `+/- 50 + 1%` allowance! Any nonzero residual fails and prints signed `l2_diff`, `rt_ns`, and `pcnt`; if live silicon exhibits a real hardware residual, STOP that dataset and diagnose from evidence) |
| **`G4`** | 3 HW `{group}` | `{ex_ret_ops:u,instructions:u,cycles:u}` (`ex_ret_ops` verified at `event=0xc1`) | Exact 1-to-1 event match; `ex_ret_ops:u > 0`, `0.5 * insns <= ex_ret_ops <= 4.0 * insns` |

- **Raw metadata & partial-run preservation:** Non-event JSON metadata lines are preserved verbatim in `raw-perf-*.jsonl` (never hidden). Every output file (`raw-slots-*.tsv`, `raw-perf-*.jsonl`, `run-meta-*.txt`, `dry-run-*.txt`) opens with **`O_EXCL`** (refuses overwrite) and checks `fflush`/`ferror`/`fclose`. Even if `perf` exits nonzero, raw `perf` output is written to `raw-perf-*.jsonl` with `perf_status` and `run-meta-*.txt` records `status=INCOMPLETE_OR_FAILED`. Per-counter `pcnt-running` and `event-runtime` (ns) are recorded directly in `ev_pcnts` and `ev_rts_ns` columns alongside `min_pcnt`/`max_pcnt`/`min_rt_ns`/`max_rt_ns` so enabled/running time vs retention percentage is unambiguous.
- **First-hold hardware & `env` sanity (`plans/benchpress-counts-invocations.sh` Phase 0a):** 4 individual short `exclusive.sh` holds run `perf stat -vvv --no-scale -e <group> -- /usr/bin/env` BEFORE any real counts to archive kernel `perf_event_attr` `(type, config, exclude_kernel, exclude_user)` receipts (`docs/profiling.md:388`) and confirm `perf stat` does not perturb child `environ` between warmup and counted runs.

## 2. Verified Denominators & `#7187` Borrowed-Denominator Audit (`denominators/`, Frozen `buster-wf --census`)

Measured directly on `minipc` from frozen `buster-wf` (`f52284f6477a`, `denominators/buster-wf-frozen`) on pinned `<INPUTS>` (`SOURCE_DATE_EPOCH=1700000000`); provisional on `benchpress` until Phase 0b's `<1 s` `benchpress` census hold confirms identical glibc system headers (within-series ratios are denominator-invariant):

| Workload & Exact Flag Semantics | Provenance | `expanded_toks` | Primary Denominator | Notes & Prior-Record Comparability |
| --- | --- | ---: | --- | --- |
| **`sqlite3.c` `-O0` sweep flags** (`-O0 -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I...`, `buster-cc` & `buster-opt -O0` w/ `__SPMD_C__=1`) | Directly observed (`minipc`) | **`689,270`** | `/ 689,270` expanded toks | Exact match to Dec 26 `wavefront-4961-strict-10x-2026-12-26/tables/metrics.tsv` (`1ddb37edc7`) `689,270` (`corpora.h` sweep flags) |
| **`sqlite3.c` `-O0` plain flags** (`-O0 -w -c -I...`, NO `-D` flags — supplemental A/B G1-only) | Directly observed (`minipc`) | **`702,364`** | `/ 702,364` expanded toks | **`+13,094` (`+1.89969%`)** vs sweep flags! **Borrowed-denominator caveat in `#7187`:** Dec 31 `one-executable-review-2026-12-31@a2850f7761` (`104.107M` rounded, `run-2.sh` marked reconstructed) and Dec 26 `wavefront-4961-strict-10x-2026-12-26` (`1ddb37edc7`, `689,270` sweep denominator) are separate records: `104.107M / 689,270 = 151.04` vs `/ 702,364 = 148.22`; supplemental uses explicit `-O0 -w -c -I...`. **NEVER mix the two modes!** |
| **`shell.c` `-O0` sweep/plain flags** (`-O0 -w -c -I...`) | Directly observed (`minipc`) | **`199,255`** | `/ 199,255` expanded toks | Exact match to Dec 26 `199,255` (no `-D` flags in `corpora.h`, so no supplemental shell needed) |
| **`sqlite3.c` `-O2` sweep flags** (`buster-opt -O2` predefs: `-D__SPMD_C__=1 -U__NO_INLINE__ -D__OPTIMIZE__=1`, matching `src/buster/compiler/opt/capture.c:381-390`) | Directly observed (`minipc`, matched predefs) | **`690,257`** (`+987`) | `/ 690,257` expanded toks | Extra `987` file-scope tokens from glibc `#if !defined(__NO_INLINE__)`/`__OPTIMIZE__` headers |
| **`shell.c` `-O2` sweep flags** (`buster-opt -O2` predefs matching `capture.c:381-390`) | Directly observed (`minipc`, matched predefs) | **`200,428`** (`+1,173`) | `/ 200,428` expanded toks | Extra `1,173` tokens (`+906` file-scope, `+267` func-body, `+2` funcs) from `__OPTIMIZE__`/`!__NO_INLINE__` |
| **`tiny_int_x.c`** (`-c`, plain default NO `-O`) | Directly observed (`minipc`) | `3` (`7 B`) | **per process (`/ 1`)** | Startup / page-fault workload |
| **`ctest220`** (unbatched 220 processes, `-w -c`, plain default NO `-O`) | Directly observed (`minipc`) | `254,262` (`99,776 B`) | **per 220-file batch AND per process (`/ 220`)** | Secondary context: `/ 254,262` expanded toks |

## 3. Offline Pre-Fix Escape vs Post-Fix Rejection Proof (`probes/count-driver-prefix-escapes.txt`, `probes/count-driver-postfix-rejections.txt`)

Preserved untouched v1 driver (`faults/wf_count_driver_v1_prefix.{c,bin}`, SHA `0809f118...`) and v1 preflight script (`faults/run_minipc_preflight_v1_prefix.py`). ALL offline throwaway faults (ZERO `perf` execution):

| Fault ID | Planted Fault | Pre-Fix v1 (`0809f118...`) | Post-Fix v2 (`8d7e601d...` / `wf_count_aggregate.py` / `run_minipc_preflight.py`) |
| --- | --- | --- | --- |
| **`F1a`** | Duplicate `cycles:u` with conflicting value (`99999999`) | **ESCAPED** (`ok=1`, last value won!) | **REJECTED** (`duplicate event row 'cycles:u'`) |
| **`F1b`** | Duplicate `cycles:u` via alias `cpu/cycles/u` (`88888888`) | **ESCAPED** (`ok=1`, alias overwrote!) | **REJECTED** (`duplicate event row 'cpu/cycles/u' (canonical 'cycles:u')`) |
| **`F1c`** | Unexpected extra event row (`unexpected_extra:u`) | **ESCAPED** (`ok=1`, ignored!) | **REJECTED** (`unexpected extra event row 'unexpected_extra:u'`) |
| **`F1d`** | Invalid trailing numeric garbage (`"pcnt-running": 100oops`) | **ESCAPED** (`ok=1`, accepted!) | **REJECTED** (`invalid pcnt-running for 'ex_ret_ops:u'`) |
| **`F1e`** | Quietly wrong G3 count (`1`-event mismatch `l2_diff=-1`, synchronized equal runtime `100.00%`) | **ESCAPED** (`ok=1`, masked by `+/-50+1%`!) | **REJECTED** (`G3 L2 IC+DC exact identity mismatch ... signed_residual=-1`) |
| **`F2a`** | `--cycle-start 10` (`> M=4`) without `--cycle-count` | **ESCAPED** (`rc=0`, 32-bit underflow!) | **REJECTED** (`rc=1`, `--cycle-start 10 >= M (4)`) |
| **`F2b`** | `--cycle-start 4294967295 --cycle-count 2` | **ESCAPED** (`rc=0`, 32-bit wraparound!) | **REJECTED** (`rc=1`, `--cycle-start 4294967295 >= M (4)`) |
| **`F2c`** | Switch `copy` index on ONE single slot out of `144` | *(new offline verifier)* | **REJECTED** (`wf_count_aggregate.py`: `copy schedule violation at coord (0, 1, 3): got copy=2, expected copy=1`) |
| **`F2d`** | Drop an entire cycle (`108/144` slots) | *(new offline verifier)* | **REJECTED** (`wf_count_aggregate.py`: `missing entire cycle(s): [3]` & `108 != 144`) |
| **`F2e`/`F2f`** | Incomplete `run-meta` (`status=INCOMPLETE_OR_FAILED`) / 1 swapped arm label | *(new offline verifier)* | **REJECTED** (`wf_count_aggregate.py`: `NOT complete` / `arm schedule violation`) |
| **`F3a`** | Swap `A6_fresh` & `C0_A4R` binaries + manifest SHAs together (names unchanged, self-consistent!) | **ESCAPED** (`rc=0`, no independent registry!) | **REJECTED** at BOTH `wf_count_driver` (`rc=1`) AND `run_minipc_preflight.py` (`ValueError: possible arm swap!`) via independent `manifests/known-arms-registry.tsv` |
| **`F3b`** | Exit 0 + valid ELF64 header + identical `1024 B` size, 1 flipped payload byte (`none` & real SHA) | **ESCAPED** (`rc=0` when `none` allowed on direct arm!) | **REJECTED** (`F3b1`: `'none' is disallowed` on direct arms; `F3b2`: `preflight obj SHA mismatch ... size=1024`) + mandatory postflight full SHA check |
| **`F3c..F3f`** | `O_EXCL` overwrite same out-dir / missing `--arm-registry` / live `--skip-cpu-check` / `L1-icache-load-misses` | — | **ALL REJECTED** (`rc=1`), while honest control `P1` **PASSES** (`rc=0`) |

## 4. Aggregation Semantics (`tools/wf_count_aggregate.py`, `--self-test` PASS)

- Per-sample `cycles_total = cycles:u + cycles:k` summed FIRST, then median & IQR; `cycles:u`, `cycles:k`, `instructions:u`, `ex_ret_brn:u`, `ex_ret_brn_misp:u`, `page-faults`, `minor-faults` also medianed separately.
- Headline & noise contrasts report **BOTH difference of medians AND median of same-round differences** (plus ratios, suppressed as `n/a(denom=0)` whenever denominator is zero — verified in `--self-test`).
- Matched paired-round bootstrap 95% CI (`seed=20261231`, `B=10000`, keeping paired rounds together) explicitly states it reflects variation **conditional on the 4 fixed copies at this single placement (pad 0) only** (does NOT bound layout variation across placements).
- Duplicate-arm (`A6_dup`, `B0_dup`, `C2_dup`, `D0_dup`), copy-spread, and position-spread dispersion reported factually (**zero invented `0.2%` threshold**), with unrounded raw values alongside tables, non-identical outputs & Trial D explicitly tagged **diagnostic**, and **no speed qualification**.

## 5. Hardened 12-Manifest `minipc` Preflight & Reviewed 9700X Invocation Plan (`plans/benchpress-counts-invocations.sh`)

- **12/12 manifests verified & dry-run passed on `minipc` (`probes/all-series-preflight-and-dry-run.txt`, `matrices/all-series-preflight-identity.tsv`):**
  - 10 primary sweep-flag series/workloads (`A` `sqlite3`/`shell`, `B` `sqlite3`/`shell`, `C-tiny`, `C-ctest220`, `D-O0` `sqlite3`/`shell`, `D-O2` `sqlite3`/`shell`) + **2 supplemental G1-only plain SQLite manifests** (`A-supp-plain`, `B-supp-plain`, NO `-D` flags, `702,364` tokens, clean obj `64202104dcc4b40b...` `1,625,584 B`, real forced-capture `A1==A2` distinct).
  - `run_minipc_preflight.py` executes `wf_c_verify_ctest220.py` fresh and reads its verified 6-arm table (`matrices/series-c-preflight-outputs.tsv`: `6/6` arms `220/220` exact, real summed object bytes **`460,808 B`**, `agg_sha256=de8d12cdbe9ba361...` — zero hardcoded SHA, zero fake `0`-byte aggregates).
- **Minimal timed C launcher (`tools/wf_c_launch_timed.c`, SHA `2d8bc674...`):** Unchanged & accepted (`14/14` faults rejected, `strace` `220` `execve` / `0` launcher `.c` opens / `0` `.o` opens, `RUSAGE_SELF` `70–72` minor faults = `0.32/file` reported raw without subtraction, `--keep-last` + literal `{out}` ready for later stock `wf_bench --out-state new` timing).
- **9700X reviewed invocation plan (`plans/benchpress-counts-invocations.sh`, preview `plans/benchpress-counts-plan-dry-preview.txt`):** Updated from the earlier cycle-sliced `75`-hold dry preview (`plans/benchpress-counts-plan-dry-preview.txt`, preserved) to the final single-invocation-per-dataset orchestrator (`plans/benchpress-counts-invocations.sh`, `COUNT_GROUPS` fix, `54` successful holds: `11` Phase 0 + `4` Canary + `38` Main/Supplemental + `1` Postflight, plus `3` preserved failed `$GROUPS=1000` holds; paired with `tools/benchpress_preflight_gen.py` and parameterized `tools/wf_c_verify_ctest220.py`).

## 6. File Map (Relative Paths Inside `build/evidence-7195/counts-prep/`)

- **Hardened C & Python Tools:** `tools/wf_count_driver.c` (`wf_count_driver`, SHA `8d7e601d...`), `tools/wf_c_launch_timed.c` (`wf_c_launch_timed`, SHA `2d8bc674...`), `tools/wf_count_aggregate.py`, `tools/wf_c_verify_ctest220.py`, `tools/run_minipc_preflight.py`, `tools/test_counts_postfix_faults.py`
- **Preserved Pre-Fix v1 Fault Artifacts:** `faults/wf_count_driver_v1_prefix.{c,bin}`, `faults/run_minipc_preflight_v1_prefix.py`, `faults/test_v1_parser_escapes.{c,bin}`
- **Registry & 12 Manifests:** `manifests/known-arms-registry.tsv`, `manifests/series-{a,b,d-o0,d-o2}-{sqlite3,shell}.manifest`, `manifests/series-{a,b}-supp-plain-sqlite3-plain.manifest`, `manifests/series-c-tiny-tiny.manifest`, `manifests/series-c-ctest220-ctest220.manifest`
- **Probes, Matrices, Denominators & Plan:** `probes/count-driver-prefix-escapes.txt`, `probes/count-driver-postfix-rejections.txt`, `probes/wf-count-driver-self-test.txt`, `probes/wf-count-aggregate-self-test.txt`, `probes/wf-c-launch-timed-verification.txt`, `probes/all-series-preflight-and-dry-run.txt`, `probes/dry-runs-v2/`, `matrices/all-series-preflight-identity.tsv`, `matrices/series-c-preflight-outputs.tsv`, `matrices/ctest220-pinned.list`, `denominators/`, `plans/benchpress-counts-invocations.sh`, `plans/benchpress-counts-plan-dry-preview.txt`, `sha256sums.txt`
