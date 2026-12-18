# Warm Compilation Server Stack Pre-Build Census (`#5249`, `#5280`, `#5281`)

Measurement-only pre-build census on `benchpress` (AMD Ryzen 7 9700X, Zen 5, `origin/main` @ `547ac4f1c980d85c93cf27862fe006afe4f23403`, zero production changes to `buster14a/buster`).

## Executive Verdicts (Decision Gates)

| Issue | Proposal | Decision Gate | Measured Result on 9700X | Verdict |
| --- | --- | --- | --- | --- |
| [`#5249`](https://github.com/buster14a/buster/issues/5249) | Persistent warm `wf-server` serving per-TU compiles | Beat cold per-TU on `musl 1,336` by `>= 5×` (1c) and `>= 3×` (8c `THP=off`), and match/beat `7.98 ms` 8c cold batch | Persistent Unix-socket warm server: **`21.68 ms` 1c (`14.48×` vs `313.99 ms` `THP=on`, `18.10×` vs `392.40 ms` `THP=off`)**; **`6.82 ms` 8c (`9.57×` vs `65.26 ms` `THP=off`, beating both local `8.48 ms` and `#5268`'s `7.98 ms` cold 8-way batch!)**. Single-TU warm wins: `sqlite3.c` `-15.2%`, `raddbg_main.c` `-25.1%`. **Architectural requirement:** native multi-request/batch Unix-socket client + `inotify`/session validation + blocking `accept4`/`epoll` (NO `--spin-us`). | **GO** |
| [`#5280`](https://github.com/buster14a/buster/issues/5280) | `LD_PRELOAD` transparent `posix_spawn`/`execve` interceptor (`libwfintercept.so`) | `>= 70%` of real `make`/`ninja` compiles bypass `/bin/sh -c`, OR `LD_PRELOAD` adds `< 10%` over `CC=wf-client` with clean POSIX semantics | GNU Make 4.4.1 bypasses `/bin/sh -c` **`100.00%` (`1,381/1,381`)**, but Ninja 1.13.2 bypasses **`0.00%` (`0/1,375`; `100%` via `/bin/sh -c` -> `bash`)** (combined `50.11% < 70%`). `LD_PRELOAD` `ld.so`+`dlsym` tax is `< 10%` (`+0.67–0.74%` Make, `+4.77–4.97%` Ninja), **but clean POSIX semantics and payoff fail**: Ninja pays `426.8 ms` (1c) / `65.4 ms` (8c) in `bash` startup unless `libwfintercept.so` parses `/bin/sh -c` inside `ninja` and emulates `pipe2`/`dup2`/`ppoll` `POLLHUP`-before-`wait4(pid)`/`setpgid`/`sigmask`/`kill(-pgid)`; Make spends `~112–127 ms` in DAG/stat overhead dwarfing `21–35 ms` freestanding `wf-client` spawn while requiring virtual-PID `wait4(-1)` + jobserver `ppoll` interposition. | **NO-GO** (defer behind `#5249`) |
| [`#5281`](https://github.com/buster14a/buster/issues/5281) | Co-hosted `buster-buildd` merging `wf-server` + `buster-ld` | Save `>= 15%` (`>= 0.5 ms`) over separate `#5249` + `#4610` daemons on 1-file edit turnaround, OR `>= 10%` on clean `musl`/`Lua` compile+link | **0/5 edit1 targets pass**: strict theoretical upper bound (`ELF_WRITE` + `.o` tmpfs write + IPC + `buster-ld` `stat` + `read_cmp` + `parse_plan`) on 8-lane is **`0.040 ms` (`7.45%`)** on `lua_lvm` (`0.068 ms` / `10.85%` CLI), **`0.130 ms` (`6.04%`)** on `sqlite_shell`, **`0.228 ms` (`3.03%`)** on `sqlite_core`, **`0.200 ms` (`3.34%`)** on `radbin`, and **`1.475 ms` (`5.45%` of `27.05 ms`)** on `raddbg`. Clean full `Lua 33` compile+link upper bound is **`0.196 ms` (`5.00%` 1c)** / **`0.226 ms` (`8.14%` 8c)** over separate daemons (`< 10%`). | **NO-GO** (defer behind separate `#5249` + `#4610`) |

---

## Methodology & Verification Gates

- **Host:** `benchpress` (AMD Ryzen 7 9700X, Linux `6.18.50-2-lts`, `THP=[always]`, `defrag=[madvise]`, `shmem_enabled=[never]`, `cpu10` offline = `0`).
- **Pinning:** 1-core runs pinned to physical CPU `2`; 8-core runs pinned to physical CPUs `0–7`.
- **Locking:** Every build, trace, benchmark, and `perf` run held `~/buster-fast-bench/exclusive.sh` per command (153 logged holds in `raw/lock_holds_audit.tsv`).
- **PMU integrity:** All **91/91 `perf stat` JSON files (364/364 counters)** ran at **`100.00%` running share** (`0` multiplexed counters; `raw/perf_json_audit.tsv`). Sampling profile on 8c warm `musl` verified **`PERF_RECORD_THROTTLE=0`** and **`Total Lost Samples: 0`** (`raw/perf_musl_8c_top.txt`).
- **Bitwise `.o` parity:** **100% SHA-256 parity** against all `1,591` stock cold per-TU reference objects (`raw/ref_sha256_all.txt`) across `batch1`, `batch8`, and every Part A.4a and A.4b run.

---

## Part A (`#5249`): Spawn, Batch, IPC Micro-Floor & Persistent Warm Server

### A.1 & A.2 — Cold 1-Process-Per-TU vs Cold Batch Baselines

Full table in `summary_part_a_baselines.tsv` (`raw/part_a1_a2.log`). Cycles and minor faults are per full corpus pass.

| Corpus | Cores | Cold Per-TU `THP=on` | Cold Per-TU `THP=off` | Cold Batch `THP=on` | Cold Batch `THP=off` | Cold Per-TU `THP=on` Cycles (u / k / %k) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `musl 1,336` | 1c | `313.99 ms` | `392.40 ms` | `25.38 ms` | `27.07 ms` | `1,755.3 M` (`616.9 M` / `1,138.3 M` / `64.9%`) |
| `musl 1,336` | 8c | `57.50 ms` | `65.26 ms` | `11.56 ms` | **`8.48 ms`** | `2,113.4 M` (`693.8 M` / `1,419.6 M` / `67.2%`) |
| `Lua 33` | 1c | `25.14 ms` | `30.33 ms` | `7.83 ms` | `8.62 ms` | `141.2 M` (`90.4 M` / `50.8 M` / `36.0%`) |
| `Lua 33` | 8c | `5.87 ms` | `5.94 ms` | `6.95 ms` | **`4.17 ms`** | `184.2 M` (`98.9 M` / `85.2 M` / `46.3%`) |
| `c-testsuite 220` | 1c | `30.56 ms` | `35.71 ms` | `2.26 ms` | `2.70 ms` | `172.7 M` (`53.0 M` / `119.7 M` / `69.3%`) |
| `c-testsuite 220` | 8c | `5.95 ms` | `6.41 ms` | `5.98 ms` | **`1.84 ms`** | `208.5 M` (`59.4 M` / `149.1 M` / `71.5%`) |
| `sqlite3.c` | 1c | `8.52 ms` | `9.24 ms` | — | — | `48.8 M` (`43.7 M` / `5.1 M` / `10.5%`) |
| `raddbg_main.c` | 1c | `34.90 ms` | `38.22 ms` | — | — | `194.9 M` (`160.9 M` / `34.0 M` / `17.4%`) |

### A.3 — Pure Spawn + IPC Micro-Floor (`#5249` Step 1)

Freestanding `-nostdlib -static` C client (`scripts/wf_client_nostdlib.c`, `9.1 KB` binary, `4 KiB` stack buffer) vs glibc dynamic control (`wf_client_glibc`) vs in-parent persistent socket (`scripts/wf_ipc_bench.c`) talking to `scripts/wf_stub_server.c`. Full table in `summary_part_a3_ipc.tsv` (`raw/part_a3.log`).

| Configuration | Cores | Reqs | Median Wall | `µs/req` | `M cyc/req` | Total Cycles | Minor Faults |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| In-parent keepalive `AF_UNIX` (abstract `@`) | 1c | 1,336 | **`3.711 ms`** | **`2.778`** | `0.0155` | `20.70 M` | `8` |
| In-parent reconnect `AF_UNIX` (abstract `@`) | 1c | 1,336 | `6.599 ms` | `4.940` | `0.0278` | `37.15 M` | `65` |
| In-parent keepalive + `SCM_RIGHTS` `memfd` (reused / fresh) | 1c | 1,336 | `4.026 / 4.971 ms` | `3.013 / 3.721` | `0.0170 / 0.0270` | `22.65 / 36.11 M` | `8 / 8` |
| Spawned `wf_client_nostdlib` (path socket) | 1c | 500 | `13.011 ms` | `26.022` | **`0.1379`** | `68.95 M` | `2,578` |
| Spawned `wf_client_nostdlib` (abstract `@`) | 1c | 500 | **`12.797 ms`** | **`25.593`** | **`0.1374`** | `68.71 M` | `2,597` |
| Spawned `wf_client_glibc` (dynamic control) | 1c | 500 | `51.864 ms` | `103.728` | `0.5803` | `290.13 M` | `28,933` |
| Spawned `wf_client_nostdlib` + `--spin-us 50` (**REFUTED**) | 1c | 500 | `29.151 ms` | `58.301` | `0.2984` | `149.21 M` | `2,585` |
| Spawned `wf_client_nostdlib` (abstract `@`) | 1c | 1,336 | **`35.433 ms`** | `26.522` | `0.1450` | `193.67 M` | `6,909` |
| Spawned `wf_client_nostdlib` + `SCM_RIGHTS` `memfd` | 1c | 1,336 | `37.017 ms` | `27.707` | `0.1482` | `198.05 M` | `6,923` |
| In-parent keepalive `AF_UNIX` (abstract `@`) | 8c | 1,336 | **`0.840 ms`** | **`0.629`** | `0.0280` | `37.44 M` | `91` |
| In-parent keepalive + `SCM_RIGHTS` `memfd` (fresh) | 8c | 1,336 | `1.185 ms` | `0.887` | `0.0376` | `50.23 M` | `31` |
| Spawned `wf_client_nostdlib` (abstract `@`) | 8c | 1,336 | **`21.308 ms`** | `15.949` | `0.1837` | `245.43 M` | `6,923` |
| Spawned `wf_client_nostdlib` + `--spin-us 50` (**REFUTED**) | 8c | 1,336 | `48.038 ms` | `35.957` | `0.7298` | `975.00 M` | `6,975` |

Key takeaways from A.3:
1. Freestanding `-nostdlib` `wf-client` (`0.1374 M` cyc/req, `25.6 µs/req`) beats `#5249`'s `0.27 M` refutation bar by **`2.0×`** and beats glibc dynamic `wf-client` (`0.580 M` cyc/req) by **`4.22×`**.
2. **`--spin-us 50` is decisively refuted**: it regresses 1c wall time by `2.28×` (`2.17×` cycles) and 8c wall time by `2.25×` (**`3.97×` cycles**) due to worker spin contention. Blocking `accept4`/`epoll` wins everywhere.
3. On 8 cores, spawning `1,336` `wf-client` processes from a single parent hits a hard **`21.31 ms` OS spawn floor**, whereas persistent in-parent Unix sockets complete `1,336` round-trips in **`0.840 ms`** (`25.4×` faster).
4. `SCM_RIGHTS` `memfd` transfer adds only `+0.23 µs/req` (reused) to `+1.19 µs/req` (fresh spawned).

### A.4 — Persistent Warm `wf_server_proto` End-to-End (100% SHA-256 Parity)

In-process persistent warm Wavefront server (`scripts/wf_server_proto.c`, retaining arenas + header/preamble cache across requests, zero `fork+exec`, zero arena teardown). Full table in `summary_part_a4_warm.tsv` (`raw/part_a4.log`).

| Corpus & Mode | Cores | A.4a Persistent Socket | A.4a vs Cold Per-TU | A.4a Cycles/pass (u / k) | A.4a RSS | A.4b Spawned `wf-client` | A.4b vs Cold Per-TU |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `musl 1,336` (zero-statx) | 1c | **`21.68 ms`** | **`14.48×`** (`18.10×` `THP=off`) | `120.4 M` (`79.4 M` / `41.0 M`) | `80.7 MiB` | `63.10 ms` | `4.98×` (`6.22×` `THP=off`) |
| `musl 1,336` (`+statx`) | 1c | `31.76 ms` (`+46.5%`) | `9.89×` | `179.5 M` (`82.4 M` / `97.0 M`) | `80.8 MiB` | — | — |
| `musl 1,336` (dyn, zero-statx) | 8c | **`6.82 ms`** (`6.24 ms` perf) | **`9.57×`** vs `8c THP=off` | `247.3 M` (`155.4 M` / `92.0 M`) | `488.8 MiB` | `41.24 ms` | `1.58×` vs `8c THP=off` |
| `musl 1,336` (static shard) | 8c | `7.40 ms` | `8.82×` vs `8c THP=off` | `228.8 M` (`139.5 M` / `89.3 M`) | `506.0 MiB` | — | — |
| `musl 1,336` (`+statx`) | 8c | `8.27 ms` (`+21.2%`) | `7.90×` vs `8c THP=off` | `299.3 M` (`151.7 M` / `147.6 M`) | `482.2 MiB` | — | — |
| `Lua 33` (zero-statx / `+statx`) | 1c | **`3.02 ms`** / `3.93 ms` | **`8.32×`** | `17.6 M` (`16.2 M` / `1.4 M`) | `28.3 MiB` | `4.65 ms` | `5.41×` |
| `Lua 33` (dyn) | 8c | **`1.94 ms`** | **`3.07×`** (`2.15×` vs batch8) | `46.4 M` (`39.4 M` / `7.1 M`) | `172.6 MiB` | `3.61 ms` | `1.65×` |
| `c-testsuite 220` (zero / `+statx`) | 1c | **`1.77 ms`** / `2.49 ms` | **`17.30×`** | `9.94 M` (`4.74 M` / `5.20 M`) | `21.0 MiB` | `6.77 ms` | `4.51×` |
| `c-testsuite 220` (dyn) | 8c | **`0.600 ms`** | **`10.68×`** (`3.06×` vs batch8) | `18.85 M` (`7.08 M` / `11.77 M`) | `147.4 MiB` | `4.39 ms` | `1.46×` |
| `sqlite3.c` | 1c | **`7.22 ms`** | **`-15.2%`** (`-13.6%` cyc) | `42.2 M` (`40.2 M` / `2.0 M`) | `36.8 MiB` | `7.37 ms` | `-13.5%` |
| `raddbg_main.c` | 1c | **`26.12 ms`** | **`-25.1%`** (`-24.2%` cyc) | `147.8 M` (`142.6 M` / `5.2 M`) | `122.9 MiB` | `26.36 ms` | `-24.5%` |

Key takeaways from A.4:
1. Persistent warm server (`A.4a`) crushes every `#5249` gate: **`14.48×`** (1c) and **`9.57×`** (8c vs `THP=off`) on `musl 1,336`, beating both local (`8.48 ms`) and `#5268` (`7.98 ms`) cold 8-way batch at **`6.82 ms`**, with **`14` minor faults/pass** (1c) vs `252,404` cold (`18,000×` fewer faults!) and `0` throttled samples in `perf record`.
2. **Per-request `statx` validation (`#5249` Step 2)** executes `27,539` `statx` calls per `musl` pass (`330,468 / 12`), adding **`+10.08 ms` (`+46.5%`)** on 1c, **`+1.45 ms` (`+21.2%`)** on 8c, `+30.0%` on `Lua`, and `+41.2%` on `c-testsuite`. Production `wf-server` MUST use `inotify` / session-scoped invalidation instead of per-request `statx` sweeps.
3. **1-process-per-TU `wf-client` (`A.4b`)** is bounded by OS spawn serialization on 8c (`41.24 ms` vs `6.82 ms` persistent socket), proving that `#5249`'s first-class protocol must accept persistent multi-request / batch connections (while shipping the `9.1 KB` `-nostdlib` `wf-client` as the compatibility shim for legacy `CC=` builds).

---

## Part B (`#5280`): Real Make/Ninja `/bin/sh -c` Audit & `LD_PRELOAD` Tax

### B.1 & B.3 — Direct `posix_spawn` vs `/bin/sh -c` & POSIX Edge-Case Audit

All 13 `strace -f` traces re-parsed cleanly (`summary_part_b_traces.tsv`, `raw/part_b_traces_reparsed.txt`, `raw/tool_symbols.txt`).

| Project | Build Tool | Mode | Compiles | Direct | Via `/bin/sh -c` | `% Direct` | `pipe2` | `dup2` | `setpgid` | `rt_sigprocmask` | `ppoll` | Wait Pattern |
| --- | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| `musl 1.2.5` | GNU Make 4.4.1 | `-j1` | 1,343 | 1,343 | 0 | **`100.00%`** | 1 | 3 | 0 | 11,222 | 0 | `wait4(-1)` ×1,402 |
| `musl 1.2.5` | GNU Make 4.4.1 | `-j8` | 1,343 | 1,343 | 0 | **`100.00%`** | 2 | 745 | 0 | 11,206 | 1,386 | `wait4(-1)` ×4,173 |
| `musl 1,336` | Ninja 1.13.2 | `-j1` | 1,336 | 0 | 1,336 | **`0.00%`** | 1,336 | 2,672 | 1,336 | 10,690 | 2,671 | `wait4(pid)` ×1,336 |
| `musl 1,336` | Ninja 1.13.2 | `-j8` | 1,336 | 0 | 1,336 | **`0.00%`** | 1,336 | 2,672 | 1,336 | 10,690 | 820 | `wait4(pid)` ×1,336 |
| `Lua 5.4.8` | GNU Make 4.4.1 | `-j1` / `-j8` | 34 | 34 | 0 | **`100.00%`** | 0 / 1 | 0 / 30 | 0 | 273 | 0 / 45 | `wait4(-1)` ×34 / 119 |
| `Lua 5.4.8` | GNU Make 4.4.1 | `linux-noreadline -j8` | 36 | 36 | 0 | **`100.00%`** | 1 | 19 | 0 | 316 | 35 | `wait4(-1)` ×112 |
| `Lua 33` | Ninja 1.13.2 | `-j1` | 33 | 0 | 33 | **`0.00%`** | 33 | 66 | 33 | 266 | 65 | `wait4(pid)` ×33 |
| `sqlite3` | GNU Make / CMake Make | `-j1` | 2 / 2 | 2 / 2 | 0 / 0 | **`100.00%`** | 0 / 2 | 0 | 0 | 17 / 798 | 0 | `wait4(-1)` ×2 / 12 |
| `sqlite3` | CMake + Ninja | `-j1` | 2 | 0 | 2 | **`0.00%`** | 2 | 4 | 2 | 712 | 3 | `wait4(pid)` ×2 |
| `buster` | CMake `Ninja Multi-Config` | `-j1` / `-j8` | 4 | 0 | 4 | **`0.00%`** | 4 | 8 | 4 | 992 | 9 | `wait4(pid)` + `wait4(-1)` |

- **Unique builds total:** GNU Make **`1,381/1,381` (`100.00%` direct)**; Ninja **`0/1,375` (`0.00%` direct, `100.00%` `/bin/sh -c` -> `/usr/bin/bash`)**; combined **`50.11%` (`< 70%`)**. Note that `buster` itself rejects `Unix Makefiles` at `CMakeLists.txt:53` and requires `Ninja Multi-Config`.
- **Observed POSIX hazards (`raw/tool_symbols.txt`, `raw/part_b_traces_reparsed.txt`):**
  - `ninja` ALWAYS spawns `/bin/sh -c` via `posix_spawn` (`clone3(CLONE_VFORK)`) with `pipe2` + `dup2(w, 1/2)` + `setpgid(0,0)` + `POSIX_SPAWN_SETSIGMASK`, then waits for `POLLHUP` EOF on the output pipe in `ppoll` BEFORE calling `wait4(pid)`, and sends `kill(-pgid, SIGINT)` on abort.
  - `make` uses `posix_spawn` (`clone3(CLONE_VFORK|CLONE_CLEAR_SIGHAND)`) + `wait4(-1)` across mixed compiler and non-compiler children (`ar`, `ranlib`, `mkdir`, `sed`) + jobserver/output-sync `pipe2`/`dup2`/`ppoll` (`1,386` calls on `-j8`).

### B.2 — `LD_PRELOAD` `ld.so` + `dlsym` Overhead Tax

Full table in `summary_part_b_preload.tsv` (`raw/part_b_finish.log`). Tested empty shared object (`libnoop_preload.so`) and constructor `dlsym(RTLD_NEXT, ...)` hook (`libdlsym_preload.so`, `scripts/libnoop_preload.c`).

| Workload (`1,336` cmds) | Cores | No `LD_PRELOAD` | `libnoop` (`Δ%`) | `libdlsym` (`Δ%`) | `Δ µs / proc` | Cycles (none → dlsym) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `1,336 × /bin/sh -c ':'` | 1c | `426.82 ms` | `448.43 ms` (`+5.06%`) | `452.33 ms` (`+5.98%`) | `+19.09 µs` | `2,389.7 → 2,537.1 M` |
| `1,336 × /bin/sh -c ':'` | 8c | `65.37 ms` | `68.90 ms` (`+5.40%`) | `68.82 ms` (`+5.27%`) | `+2.58 µs` | `2,602.6 → 2,748.1 M` |
| `1,336 × wf_client_glibc` (dynamic) | 1c | `137.34 ms` | `153.26 ms` (`+11.59%`) | `156.32 ms` (`+13.82%`) | `+14.20 µs` | `758.6 → 874.8 M` |
| `1,336 × /bin/sh -c wf_client_nostd` | 1c | `473.44 ms` | — | `500.95 ms` (`+5.81%`) | `+20.59 µs` | `2,651.5 → 2,798.6 M` |
| `1,336 × /bin/sh -c wf_client_nostd` | 8c | `76.17 ms` | — | `80.38 ms` (`+5.52%`) | `+3.15 µs` | `2,904.1 → 3,075.4 M` |
| **Real `make -j1` `musl` (`CC=wf-client`)** | 1c | `162.41 ms` | `163.49 ms` (`+0.67%`) | `163.61 ms` (`+0.74%`) | `+0.90 µs` | `891.7 → 898.5 M` |
| **Real `make -j8` `musl` (`CC=wf-client`)** | 8c | `133.12 ms` | `134.60 ms` (`+1.11%`) | `134.01 ms` (`+0.67%`) | `+0.66 µs` | `981.5 → 1,048.9 M` |
| **Real `ninja -j1` `musl` (`CC=wf-client`)** | 1c | `530.01 ms` | `553.27 ms` (`+4.39%`) | `556.38 ms` (`+4.97%`) | `+19.74 µs` | `2,942.2 → 3,109.8 M` |
| **Real `ninja -j8` `musl` (`CC=wf-client`)** | 8c | `97.54 ms` | `101.05 ms` (`+3.59%`) | `102.20 ms` (`+4.77%`) | `+3.49 µs` | `3,112.5 → 3,262.0 M` |

Why `#5280` is **NO-GO**:
1. On **Ninja**, `bash` startup alone consumes `426.8 ms` (1c) / `65.4 ms` (8c) — **81–87% of Ninja's entire stub runtime**. Interposing `execve` inside `/bin/sh` leaves `bash` untouched and saves `< 4%` net after the `+4.8–5.0%` `LD_PRELOAD` tax; bypassing `/bin/sh` requires parsing arbitrary POSIX shell command strings inside `ninja`'s `posix_spawn` and emulating pipes/`POLLHUP`/`setpgid`/`sigmask`/`wait4(pid)`.
2. On **GNU Make**, Make's own Makefile/stat overhead is `~112–127 ms` (`162.4 - 35.4 ms` on `-j1`, `133.1 - 21.3 ms` on `-j8`), so removing freestanding `wf-client` spawns gains at most `~16%` (`133 → 112 ms`, still **`16×` slower** than `#5249`'s `6.82 ms` persistent warm server!) at the cost of fragile virtual-PID `wait4(-1)` interposition.

---

## Part C (`#5281`): Split Daemons (`#5249` + `#4610`) vs Co-Hosted `buster-buildd` Ceiling

Real end-to-end warm 1-file edit turnaround on `/dev/shm` tmpfs using persistent `wf_server_proto` (`#5249`) + existing `#4610` `buster-ld --daemon`, measured with both in-process Unix socket client (`scripts/bld_inproc_client.c`) and pure-C `posix_spawn` `buster-ldc` CLI timer (`scripts/spawn_once.c`), plus `buster-wf --perf-stages` HW `ELF_WRITE` cycles (converted at `5.58 GHz`) and lightweight `CLOCK_MONOTONIC_RAW` phase instrumentation in `buster-ld-prof` (`scripts/make_ld_prof.py`). Full table in `summary_part_c_turnaround.tsv` (`raw/part_c.log`, `raw/clean_lua_ldtime.log`, `raw/perfstages_*.txt`, `raw/ldprof_*.log`).

### C.1 & C.2 — 1-File Edit Turnaround & Exact Co-Hostable Ceiling (8-Lane `buster-ld`)

Strict theoretical upper bound for co-hosting = `ELF_WRITE` + `.o` tmpfs write + (`stock_link_ms` − `patch_write_ms`), i.e. assuming co-hosting eliminates 100% of `.o` serialization, tmpfs I/O, IPC, `stat`, `read_cmp`, and `parse_plan` while keeping only the unavoidable executable `patch_write` and compile body.

| Target (8-Lane `buster-ld`) | `.o` Size | `warm0` (inproc / CLI) | `edit1` Total (inproc / CLI) | Warm Compile | `ELF_WRITE` (`M cyc` / est) | `.o` tmpfs Write | `buster-ld` Stock (inproc / CLI) | `stat` | `read_cmp` | `parse_plan` | `patch_write` | **Max Co-Hostable Ceiling (inproc / CLI)** |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `lua_lvm` (`lvm.c`) | `79.7 KB` | `0.018 / 0.040 ms` | **`0.532 / 0.623 ms`** | `0.498 ms` | `0.008 M` (`0.0014 ms`) | `0.0057 ms` | `0.0335 / 0.0614 ms` | `0.0074 ms` | `0.0062 ms` | `0.0006 ms` | `0.0010 ms` | **`0.040 ms (7.45%)` / `0.068 ms (10.85%)`** |
| `sqlite_shell` (`shell.c`) | `741.7 KB` | `0.024 / 0.044 ms` | **`2.154 / 2.302 ms`** | `2.075 ms` | `0.141 M` (`0.0253 ms`) | `0.0404 ms` | `0.0777 / 0.1414 ms` | `0.0229 ms` | `0.0189 ms` | `0.0040 ms` | `0.0133 ms` | **`0.130 ms (6.04%)` / `0.194 ms (8.42%)`** |
| `sqlite_core` (`sqlite3.c`) | `2.16 MB` | `0.017 / 0.040 ms` | **`7.527 / 7.735 ms`** | `7.427 ms` | `0.212 M` (`0.0380 ms`) | `0.1114 ms` | `0.1019 / 0.1841 ms` | `0.0275 ms` | `0.0356 ms` | `0.0042 ms` | `0.0234 ms` | **`0.228 ms (3.03%)` / `0.310 ms (4.01%)`** |
| `radbin` (`radbin_main.c`) | `1.64 MB` | `0.016 / 0.039 ms` | **`5.979 / 6.066 ms`** | `5.877 ms` | `0.109 M` (`0.0195 ms`) | `0.0869 ms` | `0.0964 / 0.1489 ms` | `0.0255 ms` | `0.0291 ms` | `0.0034 ms` | `0.0032 ms` | **`0.200 ms (3.34%)` / `0.252 ms (4.16%)`** |
| `raddbg` (`raddbg_main.c`) | `9.38 MB` | `0.013 / 0.037 ms` | **`27.055 / 26.829 ms`** | `26.604 ms` | `1.293 M` (`0.2317 ms`) | `0.7850 ms` | `0.4633 / 0.5323 ms` | `0.0401 ms` | `0.1785 ms` | `0.1806 ms` | `0.0054 ms` | **`1.475 ms (5.45%)` / `1.544 ms (5.75%)`** |

1-lane `buster-ld` upper bounds (`summary_part_c_turnaround.tsv`) show the same result: `lua_lvm` `0.049 ms` (`8.31%` inproc) / `0.092 ms` (`14.30%` CLI — `5.4×` below `0.5 ms`), `sqlite_shell` `0.109 ms` (`5.07%`), `sqlite_core` `0.318 ms` (`4.15%`), `radbin` `0.166 ms` (`2.78%`), `raddbg` `1.737 ms` (`6.36%`).

### Clean Full `Lua 33` Compile + Link Ceiling (`raw/part_c.log`, `raw/clean_lua_ldtime.log`)

- **Warm `wf-server` compile (`33` `.o`s, `677.9 KB`):** `3.175 ms` (1c; all 33 `.o` tmpfs writes sum to `0.0555 ms`) / `2.154 ms` (8c; `0.1031 ms`).
- **Full `buster-ld --time` link (median of 5 runs):** `0.732 ms` (1 lane: `resolve 0.338 ms` [`open 0.098`, `headers 0.007`], `convert 0.200 ms`, `write 0.159 ms`) / `0.624 ms` (8 lanes: `resolve 0.330 ms` [`open 0.086`, `headers 0.002`], `convert 0.111 ms`, `write 0.133 ms`). (Cold `buster-ld` spawn in `PARTC_CLEAN_LUA`: `1.164 / 1.205 ms`, total `4.325 / 3.330 ms`.)
- **Co-hostable upper bound over separate daemons** (`ELF_WRITE ~0.015 ms` + 33 tmpfs writes + `resolve.open+headers` [which also includes glibc/libm/CRT] + `~0.020 ms` IPC): **`<= 0.196 ms` (`5.00%` of `3.907 ms`) on 1c** and **`<= 0.226 ms` (`8.14%` of `2.778 ms`) on 8c** — strictly below the `10%` gate.

Every single workload fails `#5281`'s gate (`>= 15%` and `>= 0.5 ms` on 1-file edit, or `>= 10%` on clean compile+link). Separate `#5249` + `#4610` daemons already deliver **`0.53 ms`** end-to-end 1-file edit turnaround on `Lua 33` and **`27.05 ms`** on `raddbg` (`98.3%` pure compile), with clean fault/memory isolation and an optional `+0.23–1.19 µs` `SCM_RIGHTS` `memfd` handoff if desired later.

---

## Upstream Bugs Discovered During Census (Zero Production Changes Made)

1. **`buster-wf-cc` `DIRECT_ELF` `MAP_SHARED` `st_mtime` staleness on `tmpfs`:** When overwriting an existing `>= 64 KiB` `.o` on `tmpfs` via `MAP_SHARED`, Linux `tmpfs` does not advance `st_mtime` on mmap stores alone (`MTIME_BEFORE == MTIME_AFTER_WFCC`), causing `buster-ld --daemon` (and `make`/`ninja`!) to treat a modified `.o` as unchanged. (`wf_server_proto` writes via `writev`/`write`, which updates `st_mtime` reliably.)
2. **`buster-ld --daemon` (`#4610`) `patch1` (`sparse=1`) crash on `-no-pie` `sqlite3`:** After a verified 1-byte `.rodata` edit in `shell.o` or `sqlite3.o` (`wf_server_proto` `.o` 100% SHA-256 identical to stock `buster-wf-cc`; fresh `buster-ld` link passes `select 21+21 == 42`), `buster-ld --daemon`'s sparse `patch1` path corrupted `58,747` bytes across `.fini_array`/`.dynamic`/`.got`/`.data`, causing `SIGSEGV` (`verify=FAIL_RC_-11` in `summary_part_c_turnaround.tsv`, whereas `lua_lvm` passed `verify=PASS`).

---

## Files in This Record

- `provenance.txt`: host, kernel, CPU, THP, toolchain, corpus, and lock/PMU verification details.
- `summary_decision_gates.tsv`: explicit GO/NO-GO decision table for `#5249`, `#5280`, `#5281`.
- `summary_part_a_baselines.tsv`, `summary_part_a3_ipc.tsv`, `summary_part_a4_warm.tsv`: Part A (`#5249`) tables.
- `summary_part_b_traces.tsv`, `summary_part_b_preload.tsv`: Part B (`#5280`) trace & `LD_PRELOAD` tables.
- `summary_part_c_turnaround.tsv`: Part C (`#5281`) turnaround & phase-budget table.
- `raw/`: raw benchmark logs, `perf_musl_8c_top.txt`, `ref_sha256_all.txt` (`1,591` hashes), `part_b_traces_reparsed.txt`, `tool_symbols.txt`, `perfstages_*.txt`, `ldprof_*.log`, `clean_lua_ldtime.log`, `perf_json_audit.tsv` (`91` files / `364` counters), `lock_holds_audit.tsv` (`153` holds).
- `scripts/`: all disposable C prototype sources and measurement runner scripts.
- `SHA256SUMS`: SHA-256 digests of every file in this record.
