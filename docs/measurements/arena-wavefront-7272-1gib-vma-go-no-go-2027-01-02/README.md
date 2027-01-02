# buster#7272: Pre-`clone()` 1 GiB-Spaced, 2 MiB-Aligned Per-Thread VMAs on Zen 5 — Go/No-Go Record

**Verdict: NO-GO / KILL (`#7272` closed `not_planned`).**

Pre-`clone()` main-thread `1 GiB`-spaced, `2 MiB`-aligned per-thread VMAs fail `#7272`'s `>= 1.0%` 8-core cold wall-time gate on both tested workloads on the Ryzen 7 9700X (`benchpress`):

1. **8-thread cold Wavefront `sqlite3.c` (`CLONE_VM`):** `+6.60%` wall **regression** vs. stock worker-thread `mmap`/`madvise` (`15.513 ms` vs. `14.595 ms`, 95% CI `[1.0399, 1.0733]`, `cycles:k` `+69.0%` from `124.38 M` to `211.65 M`). Pure `1 GiB` PUD / VMA-merge isolation (`preclone-1gib-2mib` vs. `preclone-packed`) is `-0.32%` (`[0.9934, 1.0027]`, noise) with zero `pmd_lock` or `vma_lock` hotspot. Even with `MADV_NOHUGEPAGE` (`14.409 ms`), 8-thread `CLONE_VM` loses to `#5710`/`#5268`'s 8-process topology (`13.365 ms` THP / `12.534 ms` nohuge) by `+15%` wall and `2.76x` `cycles:k` because `38%` of `cycles:k` goes to cross-core TLB shootdown IPIs (`smp_call_function_many_cond` + `flush_tlb_func`).
2. **8-lane cold `src/buster/arena.c` + `src/buster/lane.c`:** Production `arena.c` already places every worker's `64 GiB` arena `64 GiB` (`64` PUDs) apart with `~64 GiB` `PROT_NONE` gaps (zero shared `pmd_lock`, zero RW VMA merging), keeps `scratch_begin` in `4 MiB` `MAP_STACK` base pages (`lane.c:46`), and disables THP in multi-lane `buster-ld` (`driver.c:2811`). Measured `preclone-1gib-2mib` vs. `arena-worker-regions` (`buster-ld` path) is `-0.60%` clean wall at `4096 KiB` (`1.328` vs. `1.336 ms`; all-round CI `[0.9392, 1.0255]`) and `-0.13%` clean wall at `512 KiB` (`0.758` vs. `0.759 ms`; all-round CI `[0.9454, 1.0304]`).

---

## 1. Step 1 Code Audit (`buster` `origin/main` at `8f4e1a631`)

| Component | Worker-thread `mmap`/`madvise`/`mprotect`? | Adjacent RW VMA merging (`vma->vm_refcnt`)? | Shared `1 GiB` PUD (`USE_SPLIT_PMD_PTLOCKS` `pmd_lock`)? |
| --- | --- | --- | --- |
| `src/buster/arena.c` + `lane.c` with `arena_limits_fix()` (`buster-ld` / `link-foreign`) | Zero `mmap` (`arena_regions` carves `16 TiB` stretch); per-worker `os_mprotect` on first `arena_push` (`arena.c:1522`). `driver.c:2811` sets `PR_SET_THP_DISABLE` for `>= 2` lanes. | **No.** `64 GiB` arenas (`lane.h:67`, `resolve.c:239`) leave `~64 GiB` of `PROT_NONE` between committed RW prefixes (verified in `raw/vma_audit.txt`). | **No.** Adjacent carved worker arenas sit `64` PUDs (`64 GiB`) apart (`pud = 122510, 122574, 122638, ...`). |
| `src/buster/arena.c` + `lane.c` without `arena_limits_fix()` (`benchmark-lanes` / `test-lanes`) | Per-worker `os_mmap(0, 64 GiB + 2 MiB, PROT_NONE)` + `os_mprotect` inside `lane_run_cold`. `scratch_begin` (`lane.c:46`) uses `4 MiB` `MAP_STACK` base pages. | **No** for RW prefixes (`64 GiB` apart); `PROT_NONE` reservations can abut before `mprotect`. | **No** (`64 GiB` per arena = `64` PUDs apart). |
| `src/buster/tools/dev/parallel.c` | **No.** Uses `posix_spawnp` separate child processes (`parallel.c:939`), not `CLONE_VM` threads. | **No** (separate `mm_struct`s). | **No** (separate `mm_struct`s). |
| `src/buster/compiler/unit.c` (production `buster-cc` & `#5710`) | Single-threaded by default (`--wf-pipe` spawns 1 FE thread after pre-mapping `WfPipe`). `#5710` ran 8 separate processes (separate `mm_struct`s). | **No** in single-threaded / 8-process modes. **Yes** if 8 `WfEngine`s are run in 8 `CLONE_VM` threads (`raw/vma_audit.txt` confirms `w0..w5` `WfEngine` VMAs merge into one `12 MiB` VMA). | **Yes** in hypothetical 8-thread `CLONE_VM` `WfEngine` (`~460 MiB`/engine packs 8 workers' 32 VMAs into just 5 PUDs, `raw/vma_audit.txt`). |

---

## 2. Host & Methodology

- **Host:** `benchpress` (AMD Ryzen 7 9700X), Linux `6.18.50-2-lts`, `THP=[always]`, `defrag=[madvise]`, `CONFIG_PER_VMA_LOCK=y`, `CONFIG_SPLIT_PMD_PTLOCKS=y`, `CONFIG_INIT_ON_ALLOC_DEFAULT_ON=y`, `# CONFIG_PER_VMA_LOCK_STATS is not set` (so `vma_lock_abort`/`vma_lock_success` do not exist in `/proc/vmstat`; kernel lock hotspots were measured directly with `perf record -e cycles:k`).
- **Pinning & SMT:** `online=0-9,11-15`, `smt_active=1` (non-root session; host SMT toggle untouched). Every timed trial ran under `exclusive.sh` (quiet host, `loadavg=0.14`, max background process `0.1%` CPU, `53.8 GB` free RAM), pinned strictly to the 8 physical cores `taskset -c 0-7` with SMT siblings `8-15` idle.
- **Build:** Staged Clang `23.1.4`, Release Zen 5 (`BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags` + `src/buster/app/drivers.flags`), `buster` commit `8f4e1a631`. Single paired hold completed in `29 s`.
- **Parity & Hygiene:** All 8 `.o` outputs across every Wavefront arm are 100% byte-identical to stock `buster-cc` (`SHA256 = b5298ec59befc1e557f35a403b2a52ce4dca0b27d41d0461d76f8d13cd70e75c` on pinned `sqlite3.c`, `SHA256 = 0a409f16...`). All 17 `perf record` captures had **`0` lost or throttled events** (`raw/perf_throttle_audit.txt`). In `preclone-*` Wavefront arms, worker threads executed **`0` `mmap`, `0` fallback `mmap`, and `0` VMA-modifying `madvise` syscalls**.

---

## 3. Experiment A: 8-Core Cold Wavefront `sqlite3.c` (25 Interleaved Rounds)

Each trial is a fresh cold process compiling `9.51 MB` `sqlite3.c` (`-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION`) across 8 workers pinned to cores `0-7`, writing 8 `.o` files to `/dev/shm`.

| Arm | Wall ms (median) | IQR (ms) | Paired vs `worker-mmap` [95% CI] | `cycles:k` (M) | `cycles:u` (M) | `insns:k` (M) | `page-faults` | `thp_fault_alloc` / run |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `worker-mmap` (stock worker `mmap`+`madvise`) | `14.595` | `1.027` | baseline | `124.38` | `425.58` | `30.46` | `2,048` | `48.0` |
| `preclone-packed` (pre-`clone()` `mmap(NULL)`) | `15.531` | `0.099` | **`+6.69%`** `[1.0473, 1.0745]` | `211.50` | `425.42` | `33.73` | `2,971` | `48.0` |
| `preclone-1gib-2mib` (**#7272 full fix**) | `15.513` | `0.110` | **`+6.60%`** `[1.0399, 1.0733]` | `211.65` | `424.79` | `33.75` | `2,980` | `48.0` |
| `preclone-1gib-nohuge` (`MADV_NOHUGEPAGE` 4 KiB) | `14.409` | `0.318` | `-1.47%` `[0.9776, 0.9959]` | `161.52` | `423.88` | `99.17` | `20,713` | `0.0` |
| `8proc-thp` (`#5710` 8 procs, THP on) | `13.365` | `0.370` | `-8.63%` `[0.8875, 0.9292]` | `107.40` | `415.33` | `34.14` | `2,619` | `32.0` |
| `8proc-nohuge` (`#5268` 8 procs, `PR_SET_THP_DISABLE`) | `12.534` | `2.500` | `-13.33%` `[0.8427, 0.9445]` | `58.44` | `405.25` | `77.31` | `17,493` | `0.0` |

*Key pairwise isolations:*
- **`preclone-1gib-2mib / preclone-packed` (`1 GiB` PUD + VMA-merge elimination alone):** `-0.32%` wall (`[0.9934, 1.0027]`), `-0.83%` `cycles:k` (`[0.9841, 1.0311]`) — **zero effect**.
- **`preclone-1gib-nohuge / preclone-1gib-2mib` (4 KiB vs. 2 MiB THP):** `-7.16%` wall (`[0.9232, 0.9348]`), `-24.37%` `cycles:k` (`[0.7321, 0.7670]`).
- **`preclone-1gib-2mib / 8proc-thp` (8 threads vs. 8 processes):** `+15.53%` wall (`[1.1475, 1.1726]`), `+96.02%` `cycles:k`.

### Why pre-`clone()` regressed by `+6.60%` wall and `+69%` `cycles:k` (`perf record -e cycles:k`)

- **`mmap_lock` in `worker-mmap` was tiny (`1.26%` of `cycles:k`):** `rwsem_spin_on_owner` `0.44%` + `osq_lock` `0.42%` + `rwsem_down_write_slowpath` `0.40%` = `~1.57 M` cycles across 8 cores (`~0.20 M` cycles / `~38 us` per core). Pre-`clone()` drove all three below `< 0.3%` (`0` samples in top report), as predicted.
- **Removing `mmap_lock` staggering phase-locked all 8 cores onto Zen 5's `32 MiB` LLC / DDR5 RFO `clear_page_erms` cliff:** Both arms allocated `48.0` THPs/run (`thp_fault_fallback = 0`, `thp_split_pmd = 0`, `compact_stall = 0`), yet `clear_page_erms` jumped from `18,340` samples (`~76.4 M` cyc = `1.59 M` cyc/THP) in `worker-mmap` to `29,137` samples (`~121.4 M` cyc = `2.53 M` cyc/THP) in `preclone-1gib-2mib` (`+59 M` cycles!). Simultaneously, phase-locked `sqlite3.c` fault-around bounced `next_uptodate_folio` `2.7x` (`964 -> 2,641` samples, `+930` page faults), and main-thread pre-reservation serialized 104 `mmap`/`madvise` syscalls on Core 0 (`~0.45 ms`).
- **4 KiB `CLONE_VM` (`preclone-1gib-nohuge`) still loses to 8 processes (`8proc-nohuge`):** Eliminating THP zeroing dropped `clear_page_erms` from `62.06%` to `3.51%`, but exposed **`38.0%` of `cycles:k` (`~62 M` cycles!) in cross-core TLB shootdown IPIs** (`smp_call_function_many_cond` `18.30%`, `flush_tlb_func` `5.27%`, `default_send_IPI_mask_sequence_phys` `5.12%`, `__flush_smp_call_function_queue` `4.56%`, `asm_sysvec_call_function` `3.15%`, `native_flush_tlb_local` `1.55%`, triggered by `ptep_clear_flush` + `pthread_exit` stack `MADV_DONTNEED`). `8proc-nohuge` has zero cross-core TLB shootdowns (`58.44 M` vs. `161.52 M` `cycles:k`).

---

## 4. Experiment B: 8-Lane Cold `src/buster/arena.c` + `src/buster/lane.c` (31 Interleaved Rounds)

Fresh process per trial calling `lane_run_cold(8, ...)` pinned to cores `0-7`, write-touching every 4 KiB page of `4096 KiB` or `512 KiB` per worker. Because `lane_run_cold`'s `lane_wait` barrier has a `1.000 ms` `BUSTER_LANE_WAIT_NANOSECONDS` step whenever one freshly cloned thread wakes late, both all-round medians and clean-mode medians (`cycles_u < 12 M`, no 1 ms barrier stall) are shown.

### B1. `4096 KiB` / worker (`32.0 MiB` total across 8 lanes)

| Arm | All-31 med (ms) | Clean med (ms) (n) | Clean `cycles:k` (M) | `thp_fault_alloc` | Top `perf record -e cycles:k` symbols |
| --- | ---: | ---: | ---: | ---: | --- |
| `arena-worker-nofix` (`benchmark-lanes` path) | `1.426` | `1.391` (22) | `49.65` | `16.0` | `clear_page_erms` `83.8%`, `osq_lock` `2.83%`, `prep_new_page` `2.05%` |
| `arena-worker-regions` (`buster-ld` `arena_limits_fix`) | `2.303` | `1.336` (15) | `47.07` | `16.0` | `clear_page_erms` `87.0%`, `prep_new_page` `2.27%`, `osq_lock` `0.76%` |
| `lane-scratch-worker` (`lane.c:46` `scratch_begin`) | `2.644` | `1.766` (15) | `41.93` | `0.0` | 4 KiB `MAP_STACK` base pages + worker `mmap`/`mprotect` |
| `worker-packed` (merged VMA + shared PUD + worker `mmap`) | `1.378` | `1.364` (5) | `45.62` (all: `23.61`) | `16.0` | `clear_page_erms` `82.0%`, `osq_lock` `1.28%` (staggered) |
| `preclone-packed` (merged VMA + shared PUD, pre-`clone()`) | `1.367` | `1.331` (20) | `48.20` | `16.0` | `clear_page_erms` `89.7%`, `prep_new_page` `2.44%`, `osq_lock` `0%` |
| `preclone-1gib-2mib` (**#7272 full fix**) | `1.387` | `1.328` (19) | `47.76` | `16.0` | `clear_page_erms` `89.2%`, `prep_new_page` `2.32%`, `osq_lock` `0%` |
| `preclone-1gib-nohuge` (`MADV_NOHUGEPAGE` 4 KiB) | `1.327` | `1.293` (20) | `38.04` | `0.0` | `_raw_spin_lock` `41.5%`, `do_anonymous_page` `25.7%`, `clear_page_erms` `2.46%` |

### B2. `512 KiB` / worker (`4.0 MiB` total across 8 lanes)

| Arm | All-31 med (ms) | Clean med (ms) (n) | Clean `cycles:k` (M) | `thp_fault_alloc` | Top `perf record -e cycles:k` symbols |
| --- | ---: | ---: | ---: | ---: | --- |
| `arena-worker-nofix` | `0.842` | `0.821` (18) | `23.07` | `8.0` | 8 x 2 MiB THP zeroed for 4 MiB touched |
| `arena-worker-regions` | `0.778` | `0.759` (22) | `23.19` | `8.0` | `clear_page_erms` `70.5%`, `_raw_spin_lock` `2.33%`, `osq_lock` `2.25%` |
| `lane-scratch-worker` (`lane.c:46`) | `0.389` | `0.357` (25) | `6.13` | `0.0` | `osq_lock` `13.6%`, `_raw_spin_lock` `6.58%`, `lock_vma_under_rcu` `3.68%` |
| `worker-packed` | `1.705` | `0.754` (9) | `14.35` (all: `10.78`) | `8.0` | `clear_page_erms` `60.5%`, `osq_lock` `2.99%` |
| `preclone-packed` | `1.697` | `0.742` (13) | `21.15` | `8.0` | 8 x 2 MiB THP zeroed in lockstep |
| `preclone-1gib-2mib` (**#7272 full fix**) | `0.779` | `0.758` (21) | `26.09` | `8.0` | `clear_page_erms` `75.8%`, `prep_new_page` `2.13%`, `osq_lock` `0%` |
| `preclone-1gib-nohuge` (`MADV_NOHUGEPAGE` 4 KiB) | `0.312` | `0.287` (20) | `3.49` | `0.0` | `_raw_spin_lock` `27.8%`, `do_anonymous_page` `12.9%`, `clear_page_erms` `4.27%` |

*Takeaways from Experiment B:*
- **`1 GiB` PUD / VMA-merge isolation (`preclone-1gib-2mib` vs. `preclone-packed`):** `-0.23%` clean wall at `4096 KiB`, `+2.2%` at `512 KiB` — zero measurable `pmd_lock` or `vma->vm_refcnt` win.
- **Against current `arena.c` (`arena-worker-regions`):** `-0.60%` clean wall at `4096 KiB`, `-0.13%` clean wall at `512 KiB` — below 1% gate.
- **`MADV_NOHUGEPAGE` `<= 512 KiB` scratch control confirmed (`#7272` §2):** `4 KiB` pages beat `2 MiB` THP by `-62%` wall (`0.287` vs. `0.758 ms`) and `-85%` `cycles:k` (`3.49 M` vs. `26.09 M`), which `lane.c:46` (`BUSTER_SCRATCH_ARENA_SMALL_BYTES = 4 MiB` `MAP_STACK`) and `driver.c:2811` (`PR_SET_THP_DISABLE`) already achieve on `main`.

---

## 5. Bonus Linux 6.x `CLONE_FILES` Finding (`expand_fdtable()` `synchronize_rcu()`)

During initial harness verification on `benchpress`, running 8 single-TU `WfEngine` instances in `CLONE_FILES` threads took **`179–218 ms`** (`task-clock = 111 ms`, `0.65` active cores) vs. `14.5 ms` for 8 separate processes. `strace -f -w -T -e openat` isolated `98.5%` of wall time (`1.276 s` summed across 8 threads) to five exact `fdtable` doublings caused by `wf_hdr_fd_done` leaving ~130 header FDs open per worker:
- `fd = 64`: `32.2 ms`
- `fd = 128`: `22.5 ms`
- `fd = 256`: `45.3 ms`
- `fd = 512`: `48.5 ms`
- `fd = 1024`: `29.0 ms`
- **Total stall: `177.5 ms`** (Linux `fs/file.c` `expand_fdtable()` executes synchronous `synchronize_rcu()` whenever `atomic_read(&files->count) > 1`).

Pre-expanding the descriptor table while single-threaded before `clone()` (`dup2(0, 2047); close(2047);` — `files->count == 1`, zero `synchronize_rcu()`) immediately dropped 8-thread wall time from `180–218 ms` to `14.3–15.5 ms`. Any future `CLONE_FILES` multithreaded Wavefront driver must either close header FDs promptly (`< 64` concurrent FDs) or pre-expand `fdtable` before `clone()`.

---

## 6. Files in This Record

- `raw/wf_sqlite3_paired.tsv` — 25 interleaved rounds x 6 arms (wall, `cycles:u`, `cycles:k`, `insns:u`, `insns:k`, `page-faults`)
- `raw/arena_lane_paired.tsv` — 31 interleaved rounds x 7 arms x 2 footprints (`4096 KiB`, `512 KiB`)
- `raw/vmstat_deltas.tsv` — `/proc/vmstat` per-run deltas across all 20 suite x arm cells (`thp_fault_fallback=0`, `thp_split_pmd=0`, `compact_stall=0` throughout)
- `raw/perf_cycles_k_top.txt` — `perf report --stdio --no-children -n` top kernel hotspots for all 17 captures
- `raw/perf_throttle_audit.txt` — `lost_or_throttle=0` verification for all 17 captures
- `raw/vma_audit.txt` — `/proc/self/maps` PUD, `mod2M`, and VMA-merge audit across all modes
- `raw/host_state.txt` — kernel, THP knobs, CPU online/SMT, memory, loadavg, and top processes before/after the hold
- `raw/SHA256SUMS.bins` — hashes of the Release Zen 5 binaries and pinned `sqlite3.c`
- `scripts/` — `wf_vma_bench.c`, `arena_lane_vma_bench.c`, `wf_8proc_runner.c`, `build_7272.sh`, `run_7272.sh`
