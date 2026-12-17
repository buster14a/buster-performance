# Wavefront `#5288` Pre-Build Census: Lazy On-Demand Function-Stub JIT (`--run-tiered`)

**Verdict: NO-GO** (recommend closing/deferring [`buster14a/buster#5288`](https://github.com/buster14a/buster/issues/5288) and prioritizing link-turnaround elimination via [`#5255`](https://github.com/buster14a/buster/issues/5255) eager direct-to-RAM JIT / [`#4610`](https://github.com/buster14a/buster/issues/4610) persistent `buster-ld` daemon plus static pruning).

Measurement-only pre-build census conducted on `benchpress` (AMD Ryzen 7 9700X, CPU 2 pinned, SMT sibling CPU 10 offline, **100.00% `perf` running share** verified across all 43 `--perf-stages` profiles and all 60 `perf stat -j` event rows) against untouched `buster14a/buster` `origin/main` commit `e994f0063e567c44ce8ab0da8df041ca8ed90134` (**zero production changes** to `buster`).

---

## 1. Decision Gate Summary

Issue `#5288` passes the pre-build decision gate **iff**:
1. Never-executed functions (`exec == 0`) account for **`>= 50%`** of `FUNC_BODY + ENCODE` compile cycles across representative edit-compile-test runs, **AND**
2. Projected end-to-end compile+link+run wall speedup exceeds **`>= 1.4x` standalone** (or **`>= 2.0x` paired with `#5255`** direct-to-RAM JIT, after subtracting realistic stub-trap + on-demand-compile overhead for executed functions).

| Gate | Requirement | Measured Result on 9700X | Pass / Fail |
|---|---|---|---|
| **Gate 1** | `>= 50%` of `FUNC_BODY + ENCODE` cycles in `exec == 0` functions across representative edit-compile-test runs | **Fails on core workloads:** `sqlite3+speedtest1` **43.79%**, 4 of 5 Lua benchmark scripts **47.23%–49.94%**, Lua 5-script union **38.95%**, `RAD lnk` **43.74%**, `c-testsuite 220` **0.65%**. If address-taken functions are compiled eagerly (callback-table / async-signal safety), `sqlite3+shell smoke_claude` (**49.33%**), `sqlite3+smoke.c` (**45.16%**), and `Lua unit_min` (**42.87%**) also drop below 50%. Only headless `raddbg --bin --rdi` (**87.38%**) exceeds 80% because the GUI is unused (and `radbin` already exists as the standalone CLI). | **FAIL** |
| **Gate 2a (Standalone)** | `>= 1.4x` end-to-end compile+link+run wall speedup standalone | **0 / 17 workloads pass.** Actual range: **`1.000x–1.140x`** (`sqlite3+shell smoke_min` peaks at `1.140x`; `raddbg` at `1.099x`; `lnk` at `1.056x`; Lua at `1.013x–1.028x`; `radbin` at `1.019x–1.020x`; `speedtest1` at `1.012x`). Even **compile-only** peaks at `1.381x` (`raddbg`) / `1.379x` (`sqlite3+shell smoke_min`) due to Amdahl's Law. | **FAIL** |
| **Gate 2b (Paired w/ `#5255`)** | `>= 2.0x` compile+run speedup paired with `#5255` | **Fails on real CLI/benchmark runs & fails on incremental value:** Real runs (`bench.sql` **1.196x**, `speedtest1` **1.147x**, `radbin` **1.225x–1.230x**, `raddbg` **1.457x**) stay far below `2.0x`. Where paired total exceeds `2.0x` (sub-ms SQLite smokes `2.59x–2.90x`, Lua `2.19x–2.57x`, `lnk` `2.07x`, `c-testsuite` `37.1x`), **eager `#5255` link-elimination alone** already delivers `1.87x–37.2x`; `#5288` adds only **`1.028x–1.069x`** (`0.28–0.54 ms`) on Lua, **`1.111x`** on `lnk`, **`1.203x–1.355x`** on sub-ms SQLite smokes, **`1.013x–1.033x`** on real SQLite/`radbin` runs, and **`0.997x`** (slower) on `c-testsuite`. | **FAIL** |

---

## 2. Host, Baseline, Methodology & Verification

- **Baseline:** `buster14a/buster` `origin/main` @ `e994f0063e567c44ce8ab0da8df041ca8ed90134` (exported via `git archive` to `~/buster-fast-bench/census-5288/src_stock`; production checkout untouched).
- **Host:** `benchpress` — AMD Ryzen 7 9700X (Zen 5, 8 cores / 16 threads, Linux `6.18.50-2-lts`, Clang 23.1.4, CPU 2 pinned via `taskset -c 2` / `wf_bench --cpu 2`, SMT sibling CPU 10 offline, governor `performance`, THP `[always]`, zero sysfs edits). Every individual build, census run, timing, and `perf` invocation held its own short `~/buster-fast-bench/exclusive.sh` lock with before/after `/proc/loadavg` and `ps` snapshots logged in [`raw/host_activity.txt`](raw/host_activity.txt).
- **100.00% `perf` running share:** Verified programmatically in [`provenance.txt`](provenance.txt):
  - **43 / 43** `buster-wf --perf-stages 5` outputs report `min_running=100.00%`.
  - **60 / 60** `wf_bench --perf-reps` `perf stat -j` event lines (`raw/timings/perf_*.json`) report `pcnt-running: 100.00`.
- **Disposable Wavefront Probes** ([`scripts/census_5288.patch`](scripts/census_5288.patch), [`scripts/c_wavefront_5288_census.h`](scripts/c_wavefront_5288_census.h), [`scripts/wf_census_rt.c`](scripts/wf_census_rt.c)):
  1. `buster-wf-census-meta` (`-DBUSTER_WF_5288_META=1`): Measures per-function `FUNC_BODY` `rdtscp` cycles, proportional tile `ENCODE` `rdtscp` cycles (weighted by emitted `.text` bytes per tile), body token count, MOp count, emitted `.text` bytes, static/deferred flags, and address-taken status (`WF_5288_WARM_REPS=5`: 1 unrecorded warmup + 5 averaged warm compiles per unit, zero codegen changes). Also logs `#4961` statically pruned functions per unit.
  2. `buster-wf-census-meta-perfn` (`-DBUSTER_WF_5288_META=1 -DBUSTER_WF_5288_META_PERFN=1`): Flushes `wf_encode_flush` directly per function to measure per-function `ENCODE` `rdtscp` directly as an independent cross-check against tile-weighted `ENCODE`. Across all 22 workload rows, tile-weighted and direct per-function `ENCODE` agree within **`0.03–0.27` percentage points**.
  3. `buster-wf-census-exec` (`-DBUSTER_WF_5288_EXEC=1`): Emits a single 8-byte `lock inc qword ptr [rip + __wf_5288_cnt + gid*8]` at each lowered function entry right after `wf_bind_params` (preserving `sub rsp` frame patching at `fn_start_lbl + 8 + 2*ep_used_callee`, verified on a 2-TU self-test including a 2,048-byte stack frame). Linked with `wf_census_rt_wrap.o` (`-Wl,--wrap=_exit`), which allocates a 65,536-entry `.bss` counter array and dumps non-zero `(gid, count)` pairs via `atexit`, `__attribute__((destructor))`, and `__wrap__exit`.
- **Byte-Identity Verification ([`provenance.txt`](provenance.txt)):**
  - **Object files (`stock == meta == perfn`):** 100% byte-identical across `sqlite3.o`, `shell.o`, `speedtest1.o`, `smoke_claude.o`, 33/33 Lua `.o` files (`a1637594...`), `radbin.o`, `raddbg.o`, and 220/220 `c-testsuite` `.o` files (`06a8c7ce...`). `lnk.o` differs only in 1 byte (`22:23:35` vs `22:23:36`) and 3 bytes (`22:23:35` vs `22:24:06`) of its embedded `__TIME__` literal.
  - **Runtime outputs (`stock == exec`):** 100% byte-identical across all SQLite queries, all 6 Lua scripts, all 4 RAD output files (`out.rdi`, `out.sym`, `windows.exe` + `windows.rdi`, `dbg.rdi`), and all 220/220 `c-testsuite` `.expected` outputs.
- **Independent External Cross-Check (Claude's Clang `llvm-cov` on `sqlite3.c`):** On the exact same `smoke_claude.c` SQL workload, our Wavefront instrumentation measures `931 / 2,544` (`36.60%` executed / `63.40%` never-executed functions; `52.19%` `.text` never-executed; `53.64%` `FUNC_BODY+ENCODE` `rdtsc` never-executed) vs Claude's independent `clang -fprofile-instr-generate` run (`935 / 2,576` = `36.3%` executed functions, `49.1%` lines never-executed) — matching within 0.3 percentage points.

---

## 3. Amdahl's Law Ceiling: Hardware Stage Breakdown (`--perf-stages 5`)

Lazy function compilation (`#5288`) can **only** skip work inside `FUNC_BODY` and `ENCODE`. Front-end stages (`READ`, `LEX`, `INTERN`, `PP`, `STRUCT`, `FILE_SCOPE`) must still run to find function boundaries, signatures, types, structs, globals, and call targets.

| Unit | Warm ms | Ref Mcyc | `LEX+INT+PP` Mcyc | `STRUCT+FS` Mcyc | `FUNC_BODY` Mcyc | `ENCODE` Mcyc | **`BE` (`FB+ENC`) %Ref** | `ELF_WR` Mcyc | Fresh-proc `wf_bench` ms (`cycles:u`) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3.c` | 7.936 | 42.286 | 18.084 | 1.993 | 20.336 | 1.580 | **51.83%** | 0.202 | 8.330 ms (`42.58M`) |
| `shell.c` | 2.779 | 14.457 | 7.264 | 0.728 | 5.876 | 0.513 | **44.19%** | 0.140 | 3.150 ms (`15.03M`) |
| `speedtest1.c` | 0.643 | 3.005 | 2.126 | 0.187 | 0.513 | 0.060 | **19.07%** | 0.026 | 0.870 ms (`3.41M`) |
| `smoke_claude.c` | 0.226 | 0.960 | 0.666 | 0.051 | 0.009 | 0.001 | **1.04%** | 0.001 | 0.414 ms |
| `lua33_sum` (33 unpooled)* | 13.934 | 73.597 | 56.710 | 3.840 | 6.865 | 0.439 | **9.92%** (**18.47%** batch)* | 0.154 | 7.857 ms (`39.55M` batch) |
| `radbin_main.c` | 8.006 | 43.797 | 24.791 | 3.716 | 13.793 | 1.024 | **33.83%** | 0.106 | 9.593 ms (`43.97M`) |
| `lnk.c` | 10.433 | 56.465 | 26.512 | 4.379 | 22.919 | 1.614 | **43.45%** | 0.187 | 12.113 ms (`56.99M`) |
| `raddbg_main.c` | 28.630 | 154.052 | 68.546 | 19.057 | 58.149 | 4.766 | **40.84%** | 1.297 | 34.556 ms (`160.97M`) |
| `ctest_3sample` (`00100/150/200`) | 0.303 | 1.588 | 0.799 | 0.040 | 0.523 | 0.032 | **34.95%** | 0.004 | 2.287 ms batch (`8.77M`) / 30.848 ms per-proc |

*\*Note on Lua 33:* Individual `--perf-stages 5` runs compile each of the 33 `.c` units without batch preamble pooling (`73.597 Mcyc` summed, `13.934 ms`), whereas stock batch compilation (`buster-wf-cc -c <33 files>`) pools shared headers and finishes in `7.857 ms` (`39.550 Mcyc` user cycles). Because preamble pooling only removes header front-end work, `FUNC_BODY + ENCODE` is invariant at **`7.304 Mcyc` (`1.383 ms` at `5.282 GHz`)** — **`18.47%`** of batch user cycles (`17.60%` of batch wall time). Our projection applies `pct_be_unexec` directly to the exact `1.383 ms` `BE_stage` time on top of the `7.857 ms` batch wall time.

**Key takeaway from Amdahl's Law:** Even if a hypothetical zero-overhead oracle eliminated **100%** of `FUNC_BODY + ENCODE` for `exec == 0` functions, compile-only speedup could never exceed `1 / (1 - 0.50 * 0.69) = 1.53x` on SQLite, `1 / (1 - 0.18 * 0.54) = 1.11x` on Lua 33, `1 / (1 - 0.34 * 0.57) = 1.24x` on `radbin`, or `1 / (1 - 0.43 * 0.44) = 1.23x` on `lnk` — **before** adding link time, runtime, or lazy-stub overhead.

---

## 4. Complete Workload Census (Metrics 1, 2, and 3)

### Workload Fixtures
- **SQLite 3.53.2** (`-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION`):
  - `sqlite3+shell: smoke_min`: 3-statement `CREATE TABLE / INSERT 2 rows / SELECT` via `sqlite3` CLI (`:memory:`).
  - `sqlite3+shell: smoke_claude` & `sqlite3+smoke.c: smoke_claude`: Claude's 1,000-row recursive CTE + `CREATE INDEX` + `LIKE`/`ORDER BY`/`UPDATE`/`DELETE`/`group_concat` workload (both via `shell.c` CLI and direct C API `smoke_claude.c`).
  - `sqlite3+shell: bench.sql`: 40,000-row CTE insert, 2 indexes, `GROUP BY`, self-`JOIN`, `UPDATE`.
  - `sqlite3+speedtest1: sz5 main`: Official SQLite `speedtest1 --memdb --size 5 --testset main` (`--testset main` runs the standard main suite without altering stock `-DSQLITE_ENABLE_RTREE` flags; note `scripts/run_sqlite_census.sh` originally omitted `--testset main` and was re-run with `--testset main` to produce `counts_speedtest1_sz5.tsv`).
  - Note on `wf_bench` shell runs: census counts piped `< script.sql` into `sqlite_shell`; `wf_bench` (`posix_spawn`) passed `'.read script.sql'` directly (`0.316 ms`, `1.207 ms`, `74.805 ms`).
- **Lua 5.4.8 (33 units, `-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX`):** `unit_min.lua` (`local function add(a,b) return a+b end; print("ok", add(19,23))`), all 5 Wavefront Lua benchmark scripts (`arithmetic.lua`, `calls.lua`, `closures.lua`, `strings.lua`, `tables.lua`), plus their 5-script union (`union(5 scripts)`).
- **RAD Debugger (native Linux CLI runs on `benchpress`, exact `wf_gates.c` flags & inputs):**
  - `radbin --rdi rad_server_c0 --thread_count:1` (DWARF-to-RDI conversion of Clang `-O0 -g` `raddbg_server`).
  - `radbin --breakpad rad_server_c0 --thread_count:1` (DWARF-to-Breakpad `.sym`).
  - `lnk /BREPRO /NODEFAULTLIB /ENTRY:mainCRTStartup /SUBSYSTEM:CONSOLE /DEBUG:FULL /RAD_DEBUG /RAD_WORKERS:1` linking 7 Windows COFF objects (`u0..u6.obj`) into `windows.exe` + `windows.rdi`.
  - `raddbg --bin --rdi rad_server_c0 --thread_count:1` (full GUI debugger binary invoked in headless CLI mode).
- **`c-testsuite` (220/220 single-exec C tests):** Compiled both as a single Wavefront batch (`2.287 ms`) and 220 separate compiler processes (`30.848 ms`), linked and executed across all 220 tests (all 220 exited 0 matching `.expected`). Note: during Step 5 timings, the temporary `wf-ceiling-agy` directory was cleaned by another session; the identical 220 `c-testsuite` sources at `~/buster-fast-bench/4332-claude/build/c-testsuite/tests/single-exec/` were used for the remaining `ctest` timing runs.

### Table 1 & Table 2: Function Counts and Never-Executed (`exec == 0`) Shares

| Workload | Lowered Fns (`#4961` pruned) | Exec `>=1` | Hot `>=10` | Unexec `==0` | **Unexec % Fns** | Unexec % Toks | **Unexec % `.text`** (net w/ 8B stub) | **Unexec % `FB+ENC` `rdtsc`** | Per-fn `ENC` xcheck | Non-AT eager-safe % `BE` | Total Dynamic Calls |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3+shell: smoke_min` | 3,090 (12) | 783 | 150 | 2,307 | **74.66%** | 65.91% | **67.27%** (66.34%) | **68.58%** | 68.68% | 56.60% | 12,333 |
| `sqlite3+shell: smoke_claude` | 3,090 (12) | 1,026 | 488 | 2,064 | **66.80%** | 58.05% | **59.49%** (58.66%) | **60.65%** | 60.82% | 49.33% | 181,618 |
| `sqlite3+smoke.c: smoke_claude` | 2,546 (6) | 933 | 474 | 1,613 | **63.35%** | 50.37% | **52.17%** (51.33%) | **53.61%** | 53.86% | 45.16% | 178,254 |
| `sqlite3+shell: bench.sql` | 3,090 (12) | 1,008 | 540 | 2,082 | **67.38%** | 59.01% | **60.44%** (59.60%) | **61.89%** | 62.04% | 50.51% | 15,276,476 |
| `sqlite3+speedtest1: sz5 main` | 2,582 (12) | 1,164 | 930 | 1,418 | **54.92%** | 40.64% | **42.40%** (41.69%) | **43.79%** | 44.02% | 36.65% | 18,609,859 |
| *`sqlite3.c ONLY: smoke_min`* | 2,544 (6) | 719 | 150 | 1,825 | *71.74%* | *59.95%* | *61.68%* (60.73%) | *63.33%* | *63.49%* | *54.02%* | 12,209 |
| *`sqlite3.c ONLY: smoke_claude(C)`* | 2,544 (6) | 931 | 474 | 1,613 | *63.40%* | *50.38%* | *52.19%* (51.35%) | *53.64%* | *53.89%* | *45.19%* | 178,248 |
| *`sqlite3.c ONLY: bench.sql`* | 2,544 (6) | 944 | 529 | 1,600 | *62.89%* | *51.15%* | *52.89%* (52.06%) | *54.70%* | *54.92%* | *46.17%* | 15,275,915 |
| *`sqlite3.c ONLY: speedtest1 sz5`* | 2,544 (6) | 1,147 | 920 | 1,397 | *54.91%* | *40.77%* | *42.71%* (41.98%) | *43.98%* | *44.22%* | *36.68%* | 18,487,710 |
| `Lua 33: unit_min.lua` | 1,088 (0) | 365 | 102 | 723 | **66.45%** | 47.07% | **56.31%** (54.88%) | **53.78%** | 54.02% | 42.87% | 10,053 |
| `Lua 33: arithmetic.lua` | 1,088 (0) | 407 | 130 | 681 | **62.59%** | 44.31% | **52.72%** (51.38%) | **49.94%** | 50.20% | 39.61% | 50,979 |
| `Lua 33: calls.lua` | 1,088 (0) | 399 | 128 | 689 | **63.33%** | 44.81% | **54.43%** (53.07%) | **51.57%** | 51.82% | 40.72% | 54,928 |
| `Lua 33: closures.lua` | 1,088 (0) | 405 | 146 | 683 | **62.78%** | 43.46% | **52.47%** (51.12%) | **49.54%** | 49.84% | 38.63% | 15,692 |
| `Lua 33: strings.lua` | 1,088 (0) | 430 | 162 | 658 | **60.48%** | 40.98% | **49.91%** (48.62%) | **47.23%** | 47.50% | 36.97% | 27,023 |
| `Lua 33: tables.lua` | 1,088 (0) | 441 | 149 | 647 | **59.47%** | 41.70% | **50.24%** (48.96%) | **47.71%** | 47.99% | 36.96% | 161,233 |
| `Lua 33: union(5 scripts)` | 1,088 (0) | 540 | 320 | 548 | **50.37%** | 33.71% | **41.67%** (40.59%) | **38.95%** | 39.19% | 29.48% | 309,855 |
| `RAD radbin: --rdi server` | 662 (5,070) | 294 | 180 | 368 | **55.59%** | 61.11% | **60.18%** (59.95%) | **57.21%** | 57.11% | 56.36% | 14,783,850 |
| `RAD radbin: --breakpad server` | 662 (5,070) | 301 | 185 | 361 | **54.53%** | 61.00% | **60.03%** (59.81%) | **56.94%** | 56.85% | 56.01% | 14,895,151 |
| `RAD lnk: /BREPRO 7 objs` | 1,720 (4,946) | 980 | 545 | 740 | **43.02%** | 46.69% | **44.46%** (44.15%) | **43.74%** | 43.71% | 38.90% | 297,750 |
| `RAD raddbg: --bin --rdi server` | 2,515 (5,022) | 345 | 216 | 2,170 | **86.28%** | 87.23% | **88.50%** (88.17%) | **87.38%** | 87.31% | 78.29% | 14,878,367 |
| `c-testsuite 220` | 431 (18) | 415 | 14 | 16 | **3.71%** | 0.35% | **0.65%** (0.55%) | **0.65%** | 0.85% | 0.63% | 1,166,414 |

### Table 3: End-to-End Compile + Link + Run Projections (Standalone & Paired with `#5255`)

**Realistic Lazy-Stub Overhead Model** ([`scripts/wf_5288_analyze.c`](scripts/wf_5288_analyze.c#L429-L467)):
- **Gross BE saving:** `BE_stage_ms * pct_be_unexec`, where `BE_stage_ms = (FUNC_BODY_Mcyc + ENCODE_Mcyc) / f_eff_GHz` calibrated directly from `--perf-stages 5`.
- **Token-store retention + 8B stub emission (`oh_retain`):** `2.0 cyc/token` across retained tokens (cf. `docs/commands/wavefront.md` unity store `~3 cyc/tok`) + `4 cyc/fn` to emit 8B stubs.
- **Per-executed-function first-call trap + on-demand compile overhead (`oh_trap`):** `1,500 cyc/exec_fn` (trampoline save/restore + lookup + per-fn encode flush + dual-map RX patch) + `struct_cyc_per_tok * tok_exec` (re-scanning the function's token range with `wf_structure_tile`).
- **`#5255` Direct-to-RAM JIT baseline:** Eliminates external `link_ms` and `ELF_WRITE` (`elf_stage_ms`), adding `0.300 ms` in-process JIT map/relocation overhead (`oh_5255_ms`).
- **Two critical sensitivities also modeled:**
  1. **Address-taken eager-safe (`non-AT`):** Compiling address-taken functions eagerly avoids trampoline/thunk identity hazards in callback tables and async signal handlers (`-0.02` to `-1.06 ms` gross saving).
  2. **Unpatched stub-`jmp` (`stub-jmp`):** If callsites are NOT backpatched and repeat calls stay on an 8B/16B `jmp rel32` stub (`1.5 cyc/call` across `total_calls - n_exec`), workloads with `14.8M–18.6M` dynamic calls pay **`+4.05–5.29 ms`**, exceeding the entire compile saving and producing a **net slowdown** (`bench.sql`: `100.19 -> 101.79 ms`; `speedtest1`: `109.19 -> 113.19 ms`; `radbin`: `66.63 -> 69.40 ms`). Thus `#5288` cannot stay simple — it requires full callsite backpatching to avoid regressing real runs.

| Workload | Compile ms | Link ms | Run ms | **Today Total ms** | Gross BE Save / Lazy OH (ms) | **Standalone Proj ms (Spd)** | Compile-Only Spd | **`#5255` Eager ms (Spd)** | **`#5255+#5288` Lazy ms (Spd)** | **Incr `#5288` over `#5255`** | Unpatched Stub-Jmp ms |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3+shell: smoke_min` | 11.480 | 13.908 | 0.316 | **25.704** | 3.666 / 0.513 | **22.551 (1.140x)** | 1.379x | 12.031 (2.136x) | **8.879 (2.895x)** | **1.355x** | 22.554 |
| `sqlite3+shell: smoke_claude` | 11.480 | 13.908 | 1.207 | **26.595** | 3.242 / 0.588 | **23.941 (1.111x)** | 1.301x | 12.922 (2.058x) | **10.268 (2.590x)** | **1.258x** | 23.992 |
| `sqlite3+smoke.c: smoke_claude` | 8.744 | 12.960 | 1.147 | **22.851** | 2.219 / 0.502 | **21.134 (1.081x)** | 1.244x | 10.153 (2.251x) | **8.436 (2.709x)** | **1.203x** | 21.185 |
| `sqlite3+shell: bench.sql` | 11.480 | 13.908 | 74.805 | **100.193** | 3.308 / 0.582 | **97.467 (1.028x)** | 1.311x | 86.520 (1.158x) | **83.794 (1.196x)** | **1.033x** | **101.794 (slower!)** |
| `sqlite3+speedtest1: sz5 main` | 9.200 | 12.975 | 87.011 | **109.186** | 1.865 / 0.582 | **107.902 (1.012x)** | 1.162x | 96.468 (1.132x) | **95.184 (1.147x)** | **1.013x** | **113.189 (slower!)** |
| `Lua 33: unit_min.lua` | 7.857 | 11.918 | 0.200 | **19.975** | 0.744 / 0.204 | **19.436 (1.028x)** | 1.074x | 8.328 (2.399x) | **7.788 (2.565x)** | **1.069x** | 19.438 |
| `Lua 33: arithmetic.lua` | 7.857 | 11.918 | 0.534 | **20.309** | 0.691 / 0.218 | **19.836 (1.024x)** | 1.064x | 8.662 (2.345x) | **8.189 (2.480x)** | **1.058x** | 19.850 |
| `Lua 33: calls.lua` | 7.857 | 11.918 | 0.614 | **20.389** | 0.713 / 0.215 | **19.891 (1.025x)** | 1.068x | 8.742 (2.332x) | **8.244 (2.473x)** | **1.060x** | 19.906 |
| `Lua 33: closures.lua` | 7.857 | 11.918 | 0.232 | **20.007** | 0.685 / 0.217 | **19.539 (1.024x)** | 1.063x | 8.360 (2.393x) | **7.892 (2.535x)** | **1.059x** | 19.544 |
| `Lua 33: strings.lua` | 7.857 | 11.918 | 0.255 | **20.030** | 0.653 / 0.226 | **19.603 (1.022x)** | 1.058x | 8.383 (2.389x) | **7.955 (2.518x)** | **1.054x** | 19.610 |
| `Lua 33: tables.lua` | 7.857 | 11.918 | 0.539 | **20.314** | 0.660 / 0.228 | **19.883 (1.022x)** | 1.058x | 8.667 (2.344x) | **8.236 (2.467x)** | **1.052x** | 19.928 |
| `Lua 33: union(5 scripts)` | 7.857 | 11.918 | 2.174 | **21.949** | 0.539 / 0.260 | **21.671 (1.013x)** | 1.037x | 10.302 (2.131x) | **10.024 (2.190x)** | **1.028x** | 21.759 |
| `RAD radbin: --rdi server` | 9.593 | 11.437 | 45.603 | **66.633** | 1.550 / 0.262 | **65.345 (1.020x)** | 1.155x | 55.477 (1.201x) | **54.189 (1.230x)** | **1.024x** | **69.399 (slower!)** |
| `RAD radbin: --breakpad server` | 9.593 | 11.437 | 46.723 | **67.753** | 1.542 / 0.264 | **66.475 (1.019x)** | 1.154x | 56.597 (1.197x) | **55.318 (1.225x)** | **1.023x** | **70.559 (slower!)** |
| `RAD lnk: /BREPRO 7 objs` | 12.113 | 12.906 | 2.189 | **27.208** | 1.983 / 0.531 | **25.756 (1.056x)** | 1.136x | 14.567 (1.868x) | **13.116 (2.074x)** | **1.111x** | 25.839 |
| `RAD raddbg: --bin --rdi server` | 34.556 | 23.619 | 47.295 | **105.470** | 10.217 / 0.691 | **95.944 (1.099x)** | 1.381x | 81.910 (1.288x) | **72.384 (1.457x)** | **1.132x** | 100.091 |
| `c-testsuite 220 (batch)` | 2.287 | 2,011.900 | 52.952 | **2,067.139** | 0.004 / 0.143 | **2,067.278 (1.000x)** | **0.943x** | 55.535 (37.222x) | **55.674 (37.129x)** | **0.997x** | 2,067.607 |
| `c-testsuite 220 (per-proc)` | 30.848 | 2,011.900 | 52.952 | **2,095.700** | 0.004 / 0.143 | **2,095.839 (1.000x)** | **0.996x** | 84.096 (24.920x) | **84.235 (24.879x)** | **0.998x** | 2,096.168 |

Full per-workload breakdowns (including all 4 `sqlite3.c`-only slices and Top-5 executed / Top-5 never-executed functions) are in [`raw/analysis_full.txt`](raw/analysis_full.txt) and [`raw/summary_table.tsv`](raw/summary_table.tsv).

---

## 5. Structural Findings: Why Lazy Function Stubs Do Not Pay Off

1. **The heaviest functions execute on virtually every run (heavy-tail inversion):**
   - **SQLite:** `sqlite3VdbeExec` (`72,800 B`, `4.25%` of `sqlite3.c` BE cycles) and `yy_reduce` (`52,291 B`, `1.94%`), plus `sqlite3_str_vappendf`, `sqlite3WhereCodeOneLoopStart`, and `sqlite3Select`, execute even on the 3-statement `smoke_min` query! On `speedtest1`, `sqlite3Pragma` (`32,368 B`, `1.91%`) executes too, pulling `exec == 0` down to `43.79%`.
   - **Lua 5.4.8:** `lvm.c:luaV_execute` (`46,521 B`, `43,369` tokens, **`12.89%`** of the entire 33-unit Lua backend!) executes on every single script, including 2-line `unit_min.lua`. Looking at single-TU incremental edits to `lvm.c` (`1.768 ms` compile, `1.272 Mcyc` = `17.81%` BE): even though `59.4%–81.2%` of `lvm.c`'s 32 functions never execute, only **`14.5%–21.5%`** of `lvm.c`'s `FUNC_BODY+ENCODE` cycles are unexecuted (~`0.04–0.05 ms` gross saving).
   - **RAD Debugger:** In `radbin`, the 3 core pipeline functions (`d2r_convert` `8.67%`, `rdim_bake` `8.19%`, `rb_thread_entry_point` `5.49%` — **`22.35%`** combined) run on every invocation. In `lnk`, `cv2r_convert` (`5.35%`) and `rdim_bake` (`5.02%`) execute immediately.
2. **Wavefront `#4961` already prunes ~75–88% of RAD header functions statically:**
   - Before backend lowering even begins, Wavefront's existing static reachability pass already eliminates **`5,070`** functions in `radbin` (`88.5%` of all `5,732` definitions), **`4,946`** in `lnk` (`74.2%`), and **`5,022`** in `raddbg` (`66.6%`). Lazy runtime stubs only fight over the remaining dynamically live residue.
3. **External linking — not backend codegen — dominates edit-compile-test latency:**
   - On `sqlite3+shell smoke_min` (`25.70 ms`), linking is `13.91 ms` (`54.1%`); on `Lua 33 unit_min` (`19.98 ms`), linking is `11.92 ms` (`59.7%`); on `RAD lnk` (`27.21 ms`), linking is `12.91 ms` (`47.4%`); on `c-testsuite 220` (`2,067.1 ms`), linking is `2,011.9 ms` (`97.3%`).
   - Eliminating the external linker via **`#5255` eager direct-to-RAM JIT** (or `#4610` persistent `buster-ld` daemon) delivers **`1.87x–37.2x`** on short turnaround loops without token-store retention, dual-mapped RX/RW patching, callsite backpatching, or debugger/signal-handler trampoline complexity. Adding `#5288` on top only shaves `0.28–0.54 ms` on Lua, `1.45 ms` on `lnk`, `1.72–3.15 ms` on sub-ms SQLite smokes, and regresses `c-testsuite`.
4. **Recommendation:** Close or defer `#5288`. Invest engineering budget in:
   - Link-turnaround elimination (`#5255` **eager** `--run` / `#4610` persistent `buster-ld`), where the real `2x–37x` edit-compile-test speedup lives;
   - Extending static reachability / dead-function pruning (`#5213`/`#5229`), which has zero runtime or patching overhead.

---

## 6. Receipt Inventory & Reproduction

| Path | Contents |
|---|---|
| [`provenance.txt`](provenance.txt) | Exact `buster` SHA (`e994f006`), `lscpu`, Clang 23.1.4 version, disposable binary SHA-256s, `.o` byte-identity verification (including `lnk.o` `__TIME__` audit), `100.00%` perf running share verification |
| [`raw/summary_table.tsv`](raw/summary_table.tsv) | Machine-readable 22-row summary table of all census metrics & projections |
| [`raw/perf_stages_summary.tsv`](raw/perf_stages_summary.tsv) | Hardware-counter `--perf-stages 5` summary table |
| [`raw/analysis_full.txt`](raw/analysis_full.txt) | Complete per-workload report including overhead breakdown and Top-5 executed / never-executed functions |
| [`raw/host_activity.txt`](raw/host_activity.txt) | Pre/post `/proc/loadavg` and `ps` snapshots for every timing and `perf` hold |
| [`raw/sqlite/`](raw/sqlite/), [`raw/lua/`](raw/lua/), [`raw/rad/`](raw/rad/), [`raw/ctest/`](raw/ctest/), [`raw/derived/`](raw/derived/) | Raw per-function `meta`, `perfn`, `exec_map`, `unit`, and dynamic `counts` TSVs |
| [`raw/perf_stages/`](raw/perf_stages/) | All 43 raw `buster-wf --perf-stages 5` outputs (`100.00%` running share) |
| [`raw/timings/`](raw/timings/) | All `wf_bench` median/min/max timing logs and 10 `perf stat -j` JSONs (`100.00%` running share) |
| [`scripts/`](scripts/) | `census_5288.patch`, `c_wavefront_5288_census.h`, `wf_census_rt.c`, `wf_5288_analyze.c`, and all 6 reproduction shell runners |
| [`SHA256SUMS`](SHA256SUMS) | SHA-256 manifest of all files in this receipt |

**Reproducing from `buster14a/buster` @ `e994f0063e567c44ce8ab0da8df041ca8ed90134`:**
Apply `scripts/census_5288.patch` to a `git archive` export, compile `buster-wf-census-meta`, `buster-wf-census-meta-perfn`, `buster-wf-census-exec`, `wf_census_rt_wrap.o`, and `wf_5288_analyze` with Clang 23.1.4 (`-O3 -march=znver5`), then run `scripts/run_sqlite_census.sh` (with `--testset main` for `speedtest1`), `scripts/run_lua_census.sh`, `scripts/run_rad_census.sh`, `scripts/run_ctest_census.sh`, `scripts/run_timings_and_perf.sh`, and `scripts/run_analysis.sh`.

All new C helper files and patches in `scripts/` are original contributions under `Apache-2.0 WITH LLVM-exception`.

---
Agent session: bc7d4e56-b39b-46e4-809b-7f8c231e7242 (Google Antigravity conversation ID; no share URL is exposed)
Model: Google Antigravity (exact model identifier not exposed to the session)
