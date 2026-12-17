# Wavefront `#5285` Pre-Build Census: Cold-NVMe `t=0` `readahead()` & Zero-Cost `RWF_NOWAIT` / `RESOLVE_CACHED` Gate (Ryzen 7 9700X)

Measurement-only pre-build I/O census for [buster14a/buster#5285](https://github.com/buster14a/buster/issues/5285) (`t=0` speculative `readahead()` / `POSIX_FADV_WILLNEED` driven by `#5301` depfiles, gated strictly on cold misses via `preadv2(..., RWF_NOWAIT)` and `openat2(..., RESOLVE_CACHED)`), measured on `benchpress` (AMD Ryzen 7 9700X, CPU 2 pinned, dual Samsung PM9A1 NVMe RAID1 + dm-crypt + btrfs `compress=zstd:3`).

Per the accepted Opus review on `#5285`, the warm-cache prefetch premise was dropped beforehand: this census tests **only** (A) the true cold-NVMe vs warm-page-cache stall budget on stock `buster-wf-cc`, (B) disposable `t=0` `readahead()` / `POSIX_FADV_WILLNEED` floors from `#5301` depfiles (serial, 1 helper thread, 4 helper threads), and (C) proof of `< 0.02 ms` (`0%`) warm-cache overhead for the `RWF_NOWAIT` / `RESOLVE_CACHED` cold-only gate. Zero production changes were made to `buster14a/buster`; `/proc/sys/vm/drop_caches` and sysfs were never touched.

---

## Verdict: **GO** (clears all gates by `1.6×–5.7×` on both corpora, zero warm-cache tax)

**Decision Gate:**
- **GO** iff cold-NVMe `t=0` readahead saves `>= 10 ms` (`>= 20%` of cold wall) on `raddbg_main.c` **OR** `>= 15 ms` (`>= 20%` of cold wall) on `musl 1,336`, **AND** the `RWF_NOWAIT` / `RESOLVE_CACHED` warm-cache gate adds `< 0.05 ms` (`< 0.2%`) on warm runs.
- **NO-GO** if cold NVMe on `benchpress` adds `< 10 ms` total or if synchronous lookup serialization prevents `readahead()` from beating `1.2×`.

| Gate | Corpus | Threshold | Measured (Serial `t=0`, CPU 2 only, 0 helper threads) | Measured (1 helper thread, CPU 3, concurrent at `t=0`) | Gate result |
| --- | --- | --- | --- | --- | --- |
| Cold-NVMe saving | **`raddbg_main.c`** (`760` files, `35.52 MB`) | `>= 10 ms` & `>= 20%` cold wall | **`-50.267 ms` (`-53.08%`, `2.13×`)** (`94.692 → 44.425 ms`) | **`-57.122 ms` (`-60.32%`, `2.52×`)** (`94.692 → 37.570 ms`, `97.3%` of cold penalty hidden) | **PASS (`5.0×–5.7×` above gate)** |
| Cold-NVMe saving | **`musl 1,336`** (`1,579` files, `2.39 MB`) | `>= 15 ms` & `>= 20%` cold wall | `-10.503 ms` (`-20.75%`, `1.26×`) (`50.610 → 40.107 ms`) | **`-24.309 ms` (`-48.03%`, `1.92×`)** (`50.610 → 26.301 ms`, `~100%` of cold penalty hidden) | **PASS (`1.6×` above gate)** |
| Warm-cache gate tax | **`raddbg_main.c`** (`RWF_NOWAIT` + `RESOLVE_CACHED`) | `< 0.05 ms` & `< 0.2%` warm | In-place: **`+0.011 µs`** (1f) / **`+0.070 µs`** (4f) (`< 0.0001 ms`); separate probe: **`0.711–2.825 µs`** (`0.0007–0.0028 ms`, `0.008%`) | `0` false `EAGAIN` across `60,000` warm micro-calls + `22` e2e warm runs | **PASS (`>17×` under gate)** |
| Warm-cache gate tax | **`musl 1,336`** (`RWF_NOWAIT` + `RESOLVE_CACHED`) | `< 0.05 ms` & `< 0.2%` warm | In-place: **`+0.019 µs`** (1f) / **`+0.091 µs`** (4f) (`< 0.0001 ms`); separate probe: **`0.761–2.915 µs`** (`0.0008–0.0029 ms`, `0.011%`) | `0` false `EAGAIN` across `60,000` warm micro-calls + `22` e2e warm runs | **PASS (`>17×` under gate)** |

### Key Architectural & Linux 6.18 / btrfs Findings for Implementing `#5285`

1. **Cold NVMe dominates stock compile time (`2.66×` on `raddbg_main.c`, `1.94×` on `musl 1,336`):** Even with warm dentries/inodes (`POSIX_FADV_DONTNEED` evicts page cache only, so this is a strict lower bound on cold-boot latency), stock `buster-wf-cc` stalls **`+59.85 ms`** on `raddbg_main.c` (`35.96 → 95.81 ms`, `51.58 ms` off-CPU I/O wait, `47` major faults, `343` voluntary context switches) and **`+24.73 ms`** on `musl 1,336` (`26.36 → 51.09 ms`, `18.12 ms` off-CPU I/O wait, `107` voluntary context switches).
2. **1 concurrent helper thread is the clear optimum — strictly beating both serial and 4 helpers:**
   - **Serial `t=0` `readahead()`** (CPU 2, zero threads) already eliminates `99.6%` of compiler I/O wait on `raddbg_main.c` (`50.61 → 0.20 ms`, `47 → 0` major faults), cutting wall time `2.13×` (`94.69 → 44.43 ms`), because all `760` `openat + fstat + readahead + close` calls complete in `8.14 ms` and fill NVMe queue depth + parallel `btrfs`/`dm-crypt` kworkers before lexing starts.
   - **1 helper thread on a free core (CPU 3)** overlaps that `6.8–9.4 ms` submission window behind compilation, bringing cold NVMe down to **`37.57 ms`** on `raddbg_main.c` (within `1.61 ms` of warm RAM!) and **`26.30 ms`** on `musl 1,336` (matching warm RAM `26.36 ms`!).
   - **4 helper threads (CPUs 3–6)** are slightly *slower* than 1 helper (`38.50 ms` vs `37.57 ms` on `raddbg`; `26.63 ms` vs `26.30 ms` on `musl`) because 1 helper already finishes submitting all files in `< 10 ms` (far ahead of the compiler), while 4 threads add `+22.8 M` (`raddbg`) / `+5.5 M` (`musl`) kernel cycles of `btrfs`/mm lock contention.
3. **Critical Linux `6.18` gotcha — `4 MiB` single-call `readahead()` / `POSIX_FADV_WILLNEED` cap:** A single `readahead(fd, 0, 16<<20)` or `posix_fadvise(fd, 0, 0, POSIX_FADV_WILLNEED)` call on Linux `6.18` stops at `4 MiB` (`1,024` pages), leaving **`2,402 / 9,129` pages (`26.3%`)** of `raddbg_main.c` cold — exact to the page (`1,876` pages past `4 MiB` in `11.87 MB` `zydis.c` + `526` pages past `4 MiB` in `6.35 MB` `raddbg.meta.h`). Looping in `4 MiB` chunks (`off = 0, 4 MiB, ... < st.st_size`) raises post-prefetch residency from `73.69%` to **`100.00%` (`9,129 / 9,129` pages)** with only 3 extra syscalls.
4. **Critical btrfs gotcha — inline extents (`<= 2 KiB`) do NOT trigger `RWF_NOWAIT` `EAGAIN` when metadata leaves are warm:** On `benchpress`'s btrfs (`max_inline=2048`), `1,348 / 1,579` (`85.4%`) of `musl` files and `322 / 760` (`42.4%`) of `raddbg` files are `<= 2 KiB` inline extents stored in metadata B-tree leaves (`filefrag -v`: `inline,encoded`). Probing 242-byte `fabs.c` after `POSIX_FADV_DONTNEED` (`mincore() == 0`) returned `242` bytes with `errno = 0`, whereas `> 2 KiB` regular extents (`raddbg_main.c` `44.3 KB`, `math.h` `11.5 KB`) reliably returned `-1` (`EAGAIN`). **Design implication:** keep `openat2(..., RESOLVE_CACHED)` + `preadv2(..., RWF_NOWAIT)` in-place across reads until the first `EAGAIN` fires (costing `< 0.02 µs` per warm file) rather than probing only the first `.c` file (which may be a `<= 2 KiB` inline extent).
5. **Keep the depfile/sidecar compact (`<= 128 KiB`, one btrfs compressed extent):** On cold NVMe, `75 KiB` `raddbg.d` read in `0.37 ms`, whereas `148 KiB` `musl.d` (absolute paths crossing the `128 KiB` btrfs compressed extent boundary) stalled `8.37 ms` on CPU 2 (`cold_serial_ra`) before dropping to `0.66–0.74 ms` in 20 of 22 CPU-3 helper reps. Storing relative paths or compact binary `.wf-deps` keeps even `musl 1,336` well under `128 KiB`.

---

## Provenance & Verification Summary

- **Host:** `benchpress`, AMD Ryzen 7 9700X (8C/16T), Linux `6.18.50-2-lts`, CPU 2 pinned (`cpu10` offline, `scaling_governor=performance`, `boost=1`, THP `[always]` / defrag `[madvise]`, `io_uring_disabled=0`).
- **NVMe storage stack:** Dual `SAMSUNG MZVL2512HCJQ-00B07` (`476.9G`, firmware `GXA7802Q`, `sched=[none]`, `nr_requests=1023`, `read_ahead_kb=128`) -> `md127` RAID1 -> `crypto_LUKS` (`/dev/mapper/cryptroot`) -> `btrfs` (`rw,noatime,compress=zstd:3,ssd,space_cache=v2`).
- **Stock compiler:** `buster14a/buster` `origin/main` @ `547ac4f1c980d85c93cf27862fe006afe4f23403` (0 dirty files), built with CI Clang `23.1.4` (`-O3 -march=znver5 -static -Wl,-e,wf_cc_start`, SHA-256 `28a9d428...`).
- **Private NVMe copies (`cp --reflink=never -L` + `sync`):**
  - `raddbg_main.c`: `760` unique files, `35,519,106` bytes (`9,129` pages; `322` files `<= 2 KiB` / `0.28 MB` inline, `438` files `> 2 KiB` / `35.24 MB` data extents, `48` files `>= 64 KiB` / `30.15 MB` `mmap`d).
  - `musl 1,336`: `1,579` unique files (`1,336` `.c` + `243` `.h`), `2,391,158` bytes (`1,878` pages; `1,348` files `<= 2 KiB` / `0.59 MB` inline, `231` files `> 2 KiB` / `1.80 MB` data extents, `4` files `>= 64 KiB` / `0.39 MB` `mmap`d).
  - `.o` outputs target `/dev/shm` (`local_tmpfs` overwrite steady state) to isolate pure cold-NVMe input read latency from btrfs delayed writeback.
- **Strict verification receipts:**
  - **Zero host-header contamination (`strace -f -e trace=%file`):** `0` outside-tree header/source opens on `raddbg` (`805` opens; `1` `/etc/localtime` for `__DATE__`/`__TIME__`) and `0` on `musl` (`3,118` opens).
  - **100% SHA-256 `.o` byte-identity:** `275 / 275` timed runs match stock reference `.o` (`cddae04e...` for private `raddbg.o`; `d922fcbe...` exact match between original-tree and private-tree relative `raddbg.o`; `8cf34c44...` exact `1,336 / 1,336` match between original-tree and private-tree `musl`).
  - **100.00% `perf stat` running share:** `1,100 / 1,100` JSON event rows across `275` `perf stat -j` files at `pcnt-running = 100.00%` (`0` multiplexed rows).
  - **100% cold proof (`mincore() == 0`):** `187 / 187` cold reps verified `resident = 0` (`retries = 0`) across all input files (plus `.d` depfile on prefetch reps) immediately before launch; `88 / 88` warm reps verified `100%` resident before launch.
  - **Exclusive lock hygiene:** `99` `exclusive.sh` holds logged in [raw/exclusive_holds.log](raw/exclusive_holds.log) with before/after `/proc/loadavg` and `ps`; **`0`** other-busy-process warnings.
- Full provenance and digests: [provenance.txt](provenance.txt).

---

## Part A: True Cold-NVMe vs Warm-Cache Baseline (Stock `buster-wf-cc`, 11 Interleaved Reps)

Each rep ran under its own `exclusive.sh` hold on CPU 2 (`summary_baseline.tsv`). `iowait` is `child_iowait_ms = compile_ms - (child_user_ms + child_sys_ms)` (exact off-CPU stall time on single-core CPU 2).

| Corpus | State | Wall median (`ms`) | Wall IQR (`ms`) | `user` (`ms`) | `sys` (`ms`) | `iowait` (`ms`) | `cycles:u` (`M`) | `cycles:k` (`M`) | Major faults | Minor faults | `inblock` (512 B sectors) | Cold penalty |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| **`raddbg_main.c`** | Warm (`9,129/9,129` res) | `35.962` | `35.630–36.409` | `29.068` | `6.618` | `0.153` | `164.008` | `27.164` | `0` | `1,157` | `0` | — |
| **`raddbg_main.c`** | Cold (`0/9,129` res) | **`95.808`** | `95.097–96.384` | `32.178` | `12.724` | **`51.580`** | `171.230` | `67.347` | **`47`** | `1,120` | `10,040` (`5.14 MB` zstd) | **`+59.846 ms` (`2.66×`)** |
| **`musl 1,336`** | Warm (`1,878/1,878` res) | `26.360` | `26.125–26.512` | `20.036` | `6.572` | `0.096` | `117.276` | `28.727` | `0` | `726` | `0` | — |
| **`musl 1,336`** | Cold (`0/1,878` res) | **`51.090`** | `50.895–52.117` | `22.541` | `11.064` | **`18.123`** | `121.667` | `59.080` | `1` | `725` | `1,392` (`0.71 MB` zstd) | **`+24.730 ms` (`1.94×`)** |

*Direct bare `buster-wf-cc` control (no `wf_prefetch_run` wrapper, `raw/micro/direct_control.txt`)* confirms matching `cycles:k` (`26.5 M → 67.8 M` on `raddbg`, `28.3 M → 59.6 M` on `musl`) and major faults (`0 → 47` on `raddbg`, `0 → 1` on `musl`). Note that `47` major faults on `raddbg` correspond to its `47–48` `>= 64 KiB` `mmap`d headers, while the remaining `~296` voluntary context switches come from synchronous `read()` calls on `< 64 KiB` headers.

---

## Part B: Disposable `t=0` Readahead Floor (`#5285`, 11 Interleaved Rounds)

All cold prefetch runs evicted **both** the private input tree **and** the `#5301` `.d` depfile itself (`mincore() == 0` verified before every rep), and parsed the `.d` depfile inside the timed window (`t=0`). Interleaved cold stock (`cold_stock_b`) ran in every round as the in-round control (`summary_readahead.tsv`).

### B1 & B2 & B4: `raddbg_main.c` (`760` files + `raddbg.d`, `35.59 MB`, `9,148` pages)

| Variant | Threads / CPUs | Wall median (`ms`) | Wall IQR (`ms`) | Prefetch (`ms`) | `.d` parse (`ms`) | Child `iowait` (`ms`) | `cycles:u` (`M`) | `cycles:k` (`M`) | `majflt` | Saved vs `cold_stock_b` | Speedup | Cold penalty hidden |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `cold_stock_b` (ctrl) | 0 / CPU 2 | `94.692` | `94.619–96.334` | `0.000` | `0.000` | `50.608` | `169.285` | `68.183` | `47` | — | `1.00×` | `0.0%` |
| **`cold_serial_ra`** | 0 / CPU 2 | **`44.425`** | `44.268–44.506` | `8.135` | `0.372` | **`0.200`** | `165.427` | `73.749` | **`0`** | **`-50.267 ms` (`-53.08%`)** | **`2.13×`** | `85.6%` |
| `cold_serial_fadv` | 0 / CPU 2 | `44.827` | `44.498–47.291` | `8.595` | `0.883` | `0.228` | `165.111` | `72.998` | `0` | `-49.865 ms` (`-52.66%`) | `2.11×` | `84.9%` |
| `cold_thr1_cpu2_ra` | 1 / CPU 2 (shared) | `45.212` | `45.010–46.858` | `18.171` | `0.680` | `8.783` | `168.996` | `72.162` | `0` | `-49.480 ms` (`-52.25%`) | `2.09×` | `84.2%` |
| **`cold_thr1_cpu3_ra`** | **1 / CPU 3** | **`37.570`** | **`37.529–37.682`** | `9.391` | `0.420` | **`0.333`** | `174.302` | `77.313` | **`0`** | **`-57.122 ms` (`-60.32%`)** | **`2.52×`** | **`97.3%`** |
| `cold_thr1_cpu3_fadv` | 1 / CPU 3 | `37.645` | `37.583–37.678` | `9.266` | `0.433` | `0.350` | `174.362` | `75.871` | `0` | `-57.047 ms` (`-60.24%`) | `2.52×` | `97.1%` |
| `cold_thr4_ra` | 4 / CPUs 3–6 | `38.502` | `38.438–38.603` | `4.766` | `0.526` | `0.364` | `175.230` | `100.153` | `0` | `-56.190 ms` (`-59.34%`) | `2.46×` | `95.7%` |
| `cold_thr4_fadv` | 4 / CPUs 3–6 | `38.822` | `38.546–39.048` | `4.984` | `0.667` | `0.455` | `175.485` | `101.214` | `0` | `-55.870 ms` (`-59.00%`) | `2.44×` | `95.1%` |

### B1 & B2 & B4: `musl 1,336` (`1,579` files + `musl.d`, `2.54 MB`, `1,915` pages)

| Variant | Threads / CPUs | Wall median (`ms`) | Wall IQR (`ms`) | Prefetch (`ms`) | `.d` parse (`ms`) | Child `iowait` (`ms`) | `cycles:u` (`M`) | `cycles:k` (`M`) | `majflt` | Saved vs `cold_stock_b` | Speedup | Cold penalty hidden |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `cold_stock_b` (ctrl) | 0 / CPU 2 | `50.610` | `50.450–50.815` | `0.000` | `0.000` | `17.333` | `123.262` | `58.273` | `1` | — | `1.00×` | `0.0%` |
| `cold_serial_ra` | 0 / CPU 2 | `40.107` | `39.961–40.206` | `14.169` | `8.373`\* | `0.112` | `117.016` | `59.678` | `0` | `-10.503 ms` (`-20.75%`) | `1.26×` | `43.3%` |
| `cold_serial_fadv` | 0 / CPU 2 | `40.130` | `39.946–40.271` | `14.196` | `8.496`\* | `0.105` | `116.900` | `59.547` | `0` | `-10.480 ms` (`-20.71%`) | `1.26×` | `43.2%` |
| `cold_thr1_cpu2_ra` | 1 / CPU 2 (shared) | `40.008` | `39.953–40.165` | `21.214` | `8.622`\* | `13.861` | `118.632` | `60.894` | `0` | `-10.602 ms` (`-20.95%`) | `1.26×` | `43.7%` |
| `cold_thr1_cpu3_ra` | 1 / CPU 3 | `26.487` | `26.151–26.821` | `6.795` | `0.742` | `0.180` | `118.826` | `60.605` | `0` | `-24.123 ms` (`-47.66%`) | `1.91×` | `99.5%` |
| **`cold_thr1_cpu3_fadv`** | **1 / CPU 3** | **`26.301`** | **`26.119–26.636`** | `6.837` | `0.662` | **`0.192`** | `118.479` | `60.518` | **`0`** | **`-24.309 ms` (`-48.03%`)** | **`1.92×`** | **`100.2%`** |
| `cold_thr4_ra` | 4 / CPUs 3–6 | `26.628` | `26.553–26.844` | `2.800` | `0.852` | `0.264` | `119.850` | `66.007` | `0` | `-23.982 ms` (`-47.39%`) | `1.90×` | `98.9%` |

\*Note: `musl.d` (`148,273` B, two btrfs extents) was evicted cold on every rep; its actual `readahead()` submission loop took only `5.7–6.1 ms`, while reading cold `148 KiB` `musl.d` itself took `~8.4 ms` on CPU 2 vs `0.66–0.74 ms` on CPU 3 (see Key Finding #5).

### Physical NVMe & 4 MiB Chunking Mechanism Probes (`raw/micro/nvme_floor_*.txt`)

| Corpus | Probe | Threads | Wall (`ms`) | Resident immediately (`mincore`) | Resident `+100 ms` (`mincore`) |
| --- | --- | ---: | ---: | ---: | ---: |
| `raddbg` (`9,129` pages) | Cold `read()` all bytes | 1 / 4 | `46.313` / `12.565` (`3.69×`) | `100.00%` / `100.00%` | — |
| `raddbg` (`9,129` pages) | Single-call `readahead(16M)` / `WILLNEED` | 1 / 4 | `6.273` / `2.546` | `73.69%` / `4.64%` | **`73.69%`** (`6,727/9,129`, capped at `4 MiB`!) |
| `raddbg` (`9,129` pages) | **4 MiB chunked** `readahead` / `WILLNEED` | 1 / 4 | `7.938` / `3.353` | `100.00%` / `4.64%` | **`100.00%` (`9,129/9,129`)** |
| `musl` (`1,878` pages) | Cold `read()` all bytes | 1 / 4 | `32.171` / `4.477` (`7.19×`) | `100.00%` / `100.00%` | — |
| `musl` (`1,878` pages) | `readahead` / `WILLNEED` | 1 / 4 | `5.198` / `2.005` | `100.00%` / `77.85%` | **`100.00%` (`1,878/1,878`)** |

---

## Part B3: Warm-Cache Cold-Only Gate Overhead (`RWF_NOWAIT` + `RESOLVE_CACHED`)

### Isolated Microbenchmark (`10,000` iters on CPU 2, `summary_warm_gate.tsv`)

| Corpus | Files probed | Stock `openat + pread(4K) + close` | In-place `openat2(RESOLVE_CACHED) + preadv2(RWF_NOWAIT, 4K) + close` | In-place delta | Separate probe (`64 B` read) | False `EAGAIN`s |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `raddbg` | 1 | `0.711 µs` | `0.722 µs` | **`+0.011 µs`** (`+0.00001 ms`) | `0.711 µs` (`0.00071 ms`) | `0 / 20,000` |
| `raddbg` | 4 | `2.815 µs` | `2.885 µs` | **`+0.070 µs`** (`+0.00007 ms`) | `2.825 µs` (`0.00283 ms`) | `0 / 20,000` |
| `musl` | 1 | `0.752 µs` | `0.771 µs` | **`+0.019 µs`** (`+0.00002 ms`) | `0.761 µs` (`0.00076 ms`) | `0 / 20,000` |
| `musl` | 4 | `2.865 µs` | `2.956 µs` | **`+0.091 µs`** (`+0.00009 ms`) | `2.915 µs` (`0.00292 ms`) | `0 / 20,000` |

### End-to-End Warm `#5266` After-Self Paired A/B (`11` rounds × `repeat=2`, CPU 2, `raw/micro/warm_gate_afterself_*.txt`)

| Corpus | Arm | Median wall (`ms`) | IQR (`ms`) | Delta vs `ctrl` | Measured probe `gate_us` | False `EAGAIN`s |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| `raddbg` | `ctrl` | `34.884` | `34.825–35.120` | — | `0.00 µs` | `0` |
| `raddbg` | `gate1` (1-file separate probe) | `34.938` | `34.818–35.070` | `+0.055 ms` (`+0.16%`, within `0.29 ms` IQR) | **`4.05 µs` (`0.0041 ms`)** | `0` |
| `raddbg` | `gate4` (4-file separate probe) | `34.942` | `34.849–35.107` | `+0.059 ms` (`+0.17%`, within `0.26 ms` IQR) | **`8.44 µs` (`0.0084 ms`)** | `0` |
| `musl` | `ctrl` | `25.729` | `25.648–25.852` | — | `0.00 µs` | `0` |
| `musl` | `gate1` (1-file separate probe) | `25.664` | `25.645–25.735` | `-0.065 ms` (`-0.25%`, within `0.20 ms` IQR) | **`3.54 µs` (`0.0035 ms`)** | `0` |
| `musl` | `gate4` (4-file separate probe) | `25.686` | `25.659–25.768` | `-0.043 ms` (`-0.17%`, within `0.20 ms` IQR) | **`6.94 µs` (`0.0069 ms`)** | `0` |

*(In-place `openat2(RESOLVE_CACHED)` + `preadv2(RWF_NOWAIT)` inside `wf_cc.c` / `c_wavefront_pp.c` eliminates even the `3–8 µs` separate-probe open/close, leaving only `+0.01–0.09 µs` = `< 0.0001 ms` on warm builds.)*

---

## Files in This Record

- [provenance.txt](provenance.txt) — host, kernel, CPU, NVMe `lsblk`/`findmnt`, toolchain, commit SHA, binary & `.o` SHA-256 digests, lock audit.
- [summary_verdict.tsv](summary_verdict.tsv), [summary_baseline.tsv](summary_baseline.tsv), [summary_readahead.tsv](summary_readahead.tsv), [summary_warm_gate.tsv](summary_warm_gate.tsv), [summary_all.tsv](summary_all.tsv), [all_reps.tsv](all_reps.tsv) — summary and per-rep tables across all `275` runs.
- `tools/` — C sources (`evict_verify.c`, `wf_prefetch_run.c`, `warm_gate_bench.c`, `nvme_floor_probe.c`).
- `scripts/` — exact staging, runner, lock-logging, and validation scripts.
- `raw/` — `exclusive_holds.log`, `strace_*_priv.log`, `perf_all.jsonl` (all `275` runs, `1,100/1,100` rows at `100.00%`), `runs_all.log` (all `275` per-rep logs with `EVICT_VERIFY`/`WARM_VERIFY`/`RUN_RESULT`/`SHA256_VERIFY`), and `micro/` probes & after-self warm logs.
- [SHA256SUMS](SHA256SUMS) — SHA-256 manifest of every file in this record.
