# Zen 5 single-thread tape throughput optimization stack (#4592–#4597, #3743)

Raw AMD Ryzen 7 9700X (`benchpress`) measurements for the 6-commit single-physical-thread Zen 5 tape throughput stack rebased onto `buster14a/buster` `main` (`6818ded0d8ccf33759c28fe7980bd2fea1695eea`).

## Scope and revisions

- **Baseline (`main`):** `6818ded0d8ccf33759c28fe7980bd2fea1695eea`
- **Candidate (`zen5-single-thread-max`):** `09cb3818033ffdd8e902233d8ef5d157ed2aebd0`
  1. `1c5bf681cd98` — `c_tape: optimize expr dispatch, fortify/record calls, and census gather (#4594)`
  2. `50d447df2583` — `c_tape: single-load aligned plain lexer, MAP_POPULATE main file, gather-free numbers/bloom (#4592)`
  3. `2ca05e9a3a7f` — `Tape: gather-free idents grow, vectorized ELF emission, and on-demand .text huge tail (#4597, #4593)`
  4. `07adae4c7f76` — `Tape: lower floating _Complex on the tape path (#4596)`
  5. `ffd3578e4a4f` — `c_tape_front: vectorize loc-macro prefilter and trim front startup I/O (#4592, #4595)`
  6. `09cb3818033f` — `c_tape: activate unity-build huge-page promotions for ELF finish and CC tables (#4593, #4597)`

## Environment and protocol

- **Host:** AMD Ryzen 7 9700X (`benchpress`), Linux/x86-64, pinned to physical CPU 2 (`taskset -c 2`)
- **Lock:** Shared host lock (`~/buster-fast-bench/exclusive.sh`) held per individual run
- **Build:** `BUSTER_HOST_ARCH=znver5 ./build.sh --config Release` (CI Clang 23.1.4, static `ld.lld`, start-ordered `.text`)
- **Code-placement verification:** `./build.sh shifts --config Release <dir> c_tape.c 0 1024 2048` (3 independent `.text` placements of `c_tape.c`, interleaved across all 6 binaries)
- **Outputs:** Written to `/dev/shm` temp directories (removed on exit)
- **Corpora (4 projects):**
  1. **SQLite** (`sqlite3.c`, `9,507,037 B`) — pinned `gnu17-pinned-predefines.txt` + `ab_wave.sh` flags
  2. **RAD Debugger** (5 Linux unity builds, `74.20 MB`: `metagen_main.c`, `raddbg_server_main.c`, `radbin_main.c`, `lnk.c`, `raddbg_main.c`) — pinned `freeze/raddebugger` + `options.sh`
  3. **Lua 5.4.8** (33 units, `13.81 MB`) — both `--lanes 1` single-process and per-process (`runlist`)
  4. **musl 1.2.5** (`72.75 MB` / 1,336 units `--lanes 1`; `73.78 MB` / 1,355 units per-process)

## Headline A/B results (9700X, `taskset -c 2`, Release `znver5`)

### 1. Three-placement code shifts (`c_tape.c` at +0, +1024, +2048 B — median of 3 placements)

Every single placement of `zen5-final` beats every single placement of `main` (`6818ded0d`) across all four corpora (zero overlap between `[min..max]` placement bands). Raw log: [`raw/ab_shifts.txt`](raw/ab_shifts.txt).

| Corpus | `main` 3-shift median `[band]` | `final` 3-shift median `[band]` | Delta | Throughput |
| --- | ---: | ---: | ---: | ---: |
| SQLite (`sqlite3.c`, 9.51 MB) | `14.284 ms` `[14.236..14.295]` | `14.127 ms` `[14.084..14.163]` | **`-1.10%`** | `0.67 -> 0.67 GB/s` |
| RAD Debugger 5-unit total (74.20 MB) | `116.292 ms` `[116.035..116.533]` | `114.702 ms` `[114.659..114.891]` | **`-1.37%`** | `0.64 -> 0.65 GB/s` |
| RAD `raddbg_main` alone (34.45 MB) | `54.620 ms` `[54.567..54.673]` | `54.125 ms` `[54.121..54.130]` | **`-0.91%`** | `0.63 -> 0.64 GB/s` |
| Lua 5.4.8 `--lanes 1` (33 units, 13.81 MB) | `15.049 ms` `[15.034..15.115]` | `15.012 ms` `[14.948..15.016]` | **`-0.25%`** | `0.92 -> 0.92 GB/s` |
| musl 1.2.5 `--lanes 1` (1,336 units, 72.75 MB) | `155.732 ms` `[155.672..156.444]` | `111.408 ms` `[111.273..111.821]` | **`-28.46%`** | `0.47 -> 0.65 GB/s` |

### 2. Interleaved single-build A/B (default link layout + per-process)

Raw logs: [`raw/ab_all.txt`](raw/ab_all.txt) and [`raw/ab_perproc.txt`](raw/ab_perproc.txt).

| Workload | `main` (`6818ded0d`) | `final` (`09cb38180`) | Delta | Throughput |
| --- | ---: | ---: | ---: | ---: |
| SQLite (`sqlite3.c`, 15 interleaved pairs) | `14.170 ms` (min `14.017`) | `14.046 ms` (min `13.928`) | **`-0.87%`** | `0.67 -> 0.68 GB/s` |
| RAD `metagen_main` | `11.195 ms` | `11.102 ms` | **`-0.84%`** | — |
| RAD `raddbg_server_main` | `11.554 ms` | `11.396 ms` | **`-1.37%`** | — |
| RAD `radbin_main` | `17.246 ms` | `17.125 ms` | **`-0.70%`** | — |
| RAD `lnk` | `21.137 ms` | `20.977 ms` | **`-0.76%`** | — |
| RAD `raddbg_main` | `54.093 ms` | `53.740 ms` | **`-0.65%`** | — |
| RAD 5-unit total (74.20 MB) | `115.266 ms` | `114.419 ms` | **`-0.73%`** | `0.64 -> 0.65 GB/s` |
| Lua 5.4.8 `--lanes 1` (33 units, 13.81 MB) | `14.960 ms` | `14.867 ms` | **`-0.62%`** | `0.92 -> 0.93 GB/s` |
| Lua 5.4.8 per-proc (`runlist`, 33 procs) | `37.147 ms` | `37.169 ms` | `+0.06%` | `0.37 -> 0.37 GB/s` |
| musl 1.2.5 `--lanes 1` (1,336 units, 72.75 MB) | `156.247 ms` | `111.493 ms` | **`-28.64%`** | `0.47 -> 0.65 GB/s` |
| musl 1.2.5 per-proc (`runlist`, 1,355 procs, 73.78 MB) | `735.485 ms` | `636.647 ms` | **`-13.44%`** | `0.10 -> 0.12 GB/s` |

## Non-multiplexed Zen 5 Topdown PMU counters (`perf stat -r 5`, 100% active)

Raw log: [`raw/pmu_and_complex.txt`](raw/pmu_and_complex.txt).

### SQLite (`sqlite3.c`)

| Counter | `main` (`6818ded0d`) | `final` (`09cb38180`) | Delta |
| --- | ---: | ---: | ---: |
| `cycles:u` | `71,476,372` | `70,489,714` | **`-1.38%`** |
| `instructions:u` | `171,917,528` | `170,499,619` | **`-0.82%`** |
| `ex_ret_ops:u` | `162,076,609` | `161,036,031` | **`-0.64%`** |
| `ex_ret_ucode_ops:u` | `1,060,408` | `896,119` | **`-15.49%`** |
| `de_no_dispatch_per_slot.no_ops_from_frontend:u` | `270,783,227` | `270,600,754` | `-0.07%` |
| `de_no_dispatch_per_slot.backend_stalls:u` | `66,646,999` | `65,447,826` | **`-1.80%`** |
| `L1-icache-load-misses:u` | `998,690` | `991,935` | `-0.68%` |
| `page-faults` | `1,022` | `842` | **`-17.61%`** |

### RAD Debugger (`raddbg_main.c`)

| Counter | `main` (`6818ded0d`) | `final` (`09cb38180`) | Delta |
| --- | ---: | ---: | ---: |
| `cycles:u` | `265,281,304` | `263,215,027` | **`-0.78%`** |
| `instructions:u` | `878,202,868` | `871,871,999` | **`-0.72%`** |
| `ex_ret_ops:u` | `816,661,630` | `811,427,031` | **`-0.64%`** |
| `ex_ret_ucode_ops:u` | `4,605,014` | `3,762,788` | **`-18.29%`** |
| `de_no_dispatch_per_slot.no_ops_from_frontend:u` | `684,673,714` | `687,937,736` | `+0.48%` |
| `de_no_dispatch_per_slot.backend_stalls:u` | `447,524,243` | `444,421,344` | **`-0.69%`** |
| `cycles:k` | `34,312,069` | `33,326,153` | **`-2.87%`** |
| `page-faults` | `4,596` | `3,905` | **`-15.03%`** |
| `dTLB-load-misses:u` | `30,871` | `30,430` | **`-1.43%`** |

## Tape coverage and execution parity

- **musl 1.2.5 tape coverage (`1,355` units):** `1,274 -> 1,342` units compiled on `buster tape` (**`99.04%`**), cutting fallback bails from `81` ([`raw/musl_base.bails`](raw/musl_base.bails)) to `13` ([`raw/musl_cand.bails`](raw/musl_cand.bails)).
- **musl `src/complex/*.c`:** `68 / 68` compiled on `buster tape` (`.comment = buster tape`), linked with `clang -O0` against a test driver exercising `float/double/long double _Complex` (`cexp`, `clog`, `csin`, `ccos`, `ctan`, `csqrt`, `cpow`, `catan`, `cabs`), matching `clang -O0` output byte-for-byte ([`raw/pmu_and_complex.txt`](raw/pmu_and_complex.txt)).
- **SQLite and RAD Debugger object diff:** Wave 1's expanded `tape_cc_call_record_fast` emits direct `mov -disp(%rbp), %reg` instead of `lea -disp(%rbp), %r11; mov (%r11), %reg` (3 B shorter per local struct pass, reducing RAD `.o` sizes by 192 B to 4,032 B); Waves 2A–8 produce byte-identical objects vs Wave 1.

## Negative experiments evaluated and discarded on 9700X

Recorded so later sessions avoid repeating measured regressions:

- **Wave 3 (16 B `TapeSlot`):** regressed wall time vs 8 B slot density.
- **Wave 4A/4B (eager huge pages < 1 MB / eager `arena->huge`):** regressed `metagen_main` and small units via kernel zero-page faults.
- **Wave 4D/4E (483-function `.text.buster_start` packing / `noinline` on hot `tape_cc_*`):** regressed I-cache/call overhead.
- **Wave 6B (YMM `_mm256_cmpeq_epi64_mask` in `tape_cc_member_find`, 16-entry `tile_v`, L1D `active_macro_bloom`, miss-list prefetches):** regressed all 4 corpora (`+0.93%` SQLite with `+3.7M` insns and `+49K` `ucode_ops` from YMM `vzeroupper` inside `tape_cc_expr`, `+0.48%` RAD, `+0.75%` Lua, `+1.33%` musl).
- **Wave 7A (dynamic 65536/8192 window/segment growth in `tape_refill`):** reduced `raddbg_main` `cycles:u` `-0.6%` but added `+5.1M` `cycles:k` (`+1.44%` wall) and `+36` SQLite page faults (`+0.28%`).
- **Wave 7B/7C (outlining `tape_expr_logical`, `tape_expr_comma_op`, `tape_cc_scope_close_slow`, `front_include`):** shrank `tape_cc_expr` (`14 KB -> 9 KB`) and `front_segment` (`16 KB -> 3.4 KB`), cutting `raddbg_main` `cycles:u` `-0.73%`, but increased SQLite wall time `+0.65%..+0.82%` (`+20K` `ex_ret_brn_misp`) and Lua/musl `+0.20%..+0.56%`.

## Files

- [`raw/ab_shifts.txt`](raw/ab_shifts.txt) — 3-placement shift interleaved A/B across all 4 corpora
- [`raw/ab_all.txt`](raw/ab_all.txt) — single-build interleaved A/B + multiplexed perf across all 4 corpora
- [`raw/ab_perproc.txt`](raw/ab_perproc.txt) — per-process Lua & musl interleaved A/B + `.comment` & bail counts
- [`raw/pmu_and_complex.txt`](raw/pmu_and_complex.txt) — non-multiplexed Zen 5 Topdown PMU counters + 68/68 musl `src/complex/*.c` execution parity
- [`raw/musl_base.bails`](raw/musl_base.bails), [`raw/musl_cand.bails`](raw/musl_cand.bails) — musl 1.2.5 bail lists (`81 -> 13`)
- [`scripts/ab_wave.sh`](scripts/ab_wave.sh), [`scripts/run_shifts.py`](scripts/run_shifts.py) — reproduction harnesses

---
Agent session: 44b03e8f-3abd-4872-adb4-c31310079538 (Google Antigravity session ID; no share URL is exposed)
Model: Google / Gemini 4 Neon (XHigh)
