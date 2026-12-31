# Trial A Zen 5 Counter Plan & Rotated Balanced Design (Research Only — Zero Runs Executed)

**Status:** Research & design proposal only (updated after Astra review of Trial A prep). Verified against live `benchpress` hardware config and `perf list --details` under one short read-only `exclusive.sh` grant (`benchpress-config-and-perf-list.txt`, UTC `2026-12-31T21:55:59Z`). **No measured workloads have been run on `benchpress` and no benchpress access occurred in the follow-up turn.**

## 1. Verified `benchpress` Hardware & Kernel Configuration

- **Host:** AMD Ryzen 7 9700X (8C/16T Zen 5; L1D `384 KiB` = `48 KiB/core`, L1I `256 KiB` = `32 KiB/core`, L2 `8 MiB` = `1 MiB/core`, L3 `32 MiB`)
- **Kernel & `perf`:** `Linux benchpress 6.18.50-2-lts #1 SMP PREEMPT_DYNAMIC x86_64`, `perf version 7.2.9-1`
- **Pinned measurement CPU:** CPU `2`, `scaling_governor = performance`, SMT sibling CPU `10` is **offline** (`On-line CPU(s): 0-9,11-15; Off-line: 10`)
- **PMU ceiling:** `/proc/sys/kernel/nmi_watchdog = 1` -> **5 core hardware PMU counters free per non-multiplexed group** (6 core PMCs minus 1 held by NMI watchdog). `/proc/sys/kernel/perf_event_paranoid = -1`.
- **Memory policy:** THP `enabled = [always]`, `defrag = [madvise]`.
- **Hard measurement rules retained unchanged:**
  - Reject any counter row with `running_pct < 99.5%` (each group below uses `<= 5` HW events -> `100.0%` enabled, zero multiplexing).
  - **NEVER use `L1-icache-load-misses` (raw `0x81`)**: undocumented on Zen 5, tracks physical page-frame fingerprint instead of L1I misses.
  - **NEVER use `--perf-stages` (`BUSTER_WF_ENABLE_TRACE=1`)** for whole-compile L1I / Op-Cache totals (mid-unit `read()` syscalls evict L1I/Op-Cache).
  - Fix `SOURCE_DATE_EPOCH=1700000000` on all sides whenever any RAD corpus (`raddbg`, `radbin`, `lnk`) is verified or measured (all 3 embed `__DATE__`, and `lnk` also embeds `__TIME__`).
  - Every command runs through `EXCLUSIVE_OWNER=neon-7195 ... ~/buster-fast-bench/exclusive.sh`, one short hold (`<= ~2 min`) per run, never around a series, recording `ps` / `/proc/loadavg` and any `exclusive.sh:` busy/settle lines.

## 2. Verified Zen 5 Event Semantics & Non-Multiplexed Event Groups

All symbolic names and `(event, umask)` encodings below were confirmed verbatim from `perf list --details` on `benchpress`:

### Group G1 — Core Execution, User/Kernel Cycle Split, Mispredictions, & Faults (5 HW + 2 SW)
1. `cycles:u` (`event=0x76`, user core cycles)
2. `cycles:k` (`event=0x76`, kernel core cycles — kept strictly separate from `cycles:u`)
3. `instructions:u` (`ex_ret_instr`, `event=0xc0`)
4. `ex_ret_brn:u` (`event=0xc2`, retired branches)
5. `ex_ret_brn_misp:u` (`event=0xc3`, retired branch mispredictions)
- SW events: `page-faults`, `minor-faults`

### Group G2 — L1I & Op-Cache Front-End (5 HW, Zero `0x81`)
1. `ic_tag_hit_miss.instruction_cache_miss:u` (`event=0x18e, umask=0x18`, documented Zen 5 L1I misses)
2. `ic_cache_fill_l2:u` (`event=0x82`, 64 B IC lines filled from L2)
3. `ic_cache_fill_sys:u` (`event=0x83`, 64 B IC lines filled from L3/system)
4. `op_cache_hit_miss.op_cache_miss:u` (`event=0x28f, umask=0x04`, Op-Cache misses)
5. `op_cache_hit_miss.all_op_cache_accesses:u` (`event=0x28f, umask=0x07`, total Op-Cache accesses)

### Group G3 — L2 Instruction AND Data Requests & Hits (Core Demand, Excl. L2 HW Prefetch) (5 HW)
1. `l2_cache_req_stat.ic_access_in_l2:u` (`event=0x64, umask=0x07`, core-to-L2 IC requests = `ic_hit_in_l2 + ic_fill_miss`)
2. `l2_cache_req_stat.ic_hit_in_l2:u` (`event=0x64, umask=0x06`, core-to-L2 IC hits = `ic_fill_hit_s + ic_fill_hit_x`)
3. `l2_cache_req_stat.dc_access_in_l2:u` (`event=0x64, umask=0xf8`, core-to-L2 DC requests = `dc_hit_in_l2 + ls_rd_blk_c`)
4. `l2_cache_req_stat.dc_hit_in_l2:u` (`event=0x64, umask=0xf0`, core-to-L2 DC hits)
5. `l2_cache_req_stat.ic_dc_miss_in_l2:u` (`event=0x64, umask=0x09`, combined IC+DC L2 misses; exact algebraic cross-check `== (ic_access - ic_hit) + (dc_access - dc_hit)`)

### Group G4 — L2 Prefetch Traffic & Dispatch Stalls (5 HW Companion)
1. `l2_request_g1.all_dc:u` (`event=0x60, umask=0xe0`, L2 DC requests including L1D hardware prefetches)
2. `l2_pf_hit_l2.l1_dc_l2_hwpf:u` (`event=0x70, umask=0xff`, L1D+L2 HW prefetches hitting L2)
3. `l2_pf_miss_l2_hit_l3.l1_dc_l2_hwpf:u` (`event=0x71, umask=0xff`, L1D+L2 HW prefetches missing L2, hitting L3)
4. `de_no_dispatch_per_slot.no_ops_from_frontend:u` (`event=0x1a0, umask=0x01`)
5. `de_no_dispatch_per_slot.backend_stalls:u` (`event=0x1a0, umask=0x1e`)

## 3. Orthogonal Rotated Balanced Schedule (One-Placement Pad-0 Counts First)

**Per-comparison byte-equality gate & genuine identical-arm control:**
- **Series 1 (Qualifying byte-equal chain + genuine duplicate control, `K = 9` arms):**
  `[A1b, A2b, A3, A4, A4R, A5, A6, A6_dup, A6_committed]`
  - All 9 arms produce byte-identical objects on `sqlite3`, `shell`, all 6 other benchmark corpora (`8/8` with `SOURCE_DATE_EPOCH=1700000000`), and all 424×2 plain-corpus invocations (`848/848`).
  - **Genuine identical-arm control:** `A6` vs `A6_dup` (byte-for-byte identical copies of fresh same-day `A6` placed in two independent arm slots with separate fresh `/dev/shm` copies).
  - **Profile-staleness arm (NOT an identical-arm control):** `A6_committed` has the older committed `cc.layout`/`cc.order` (`30,486` / `1,586` lines vs fresh `30,481` / `1,588` lines) and distinct binary SHA-256 (`7693163a...` vs `29484980...`); `A6` vs `A6_committed` measures layout-profile staleness, never zero-change noise.
- **Series 2 (Real unmodified forced-capture chain, `K = 2` arms):**
  `[A1, A2]` — verified byte-equal to each other (`8/8` benchmark corpora, `848/848` plain corpus). Kept strictly separate from Series 1 and never cross-qualified against `A6`.

**Joint Copy × Position Balance, Consecutive-Pair Protocol, and Identical Paths/Stack:**
1. **Fresh copies:** Materialize `C = 4` independent non-reflink byte copies per arm on `/dev/shm` with **exact equal-length paths** (e.g. `/dev/shm/t7195/c{0..3}/arm_{00..08}`), equal-length output paths (`/dev/shm/t7195/out/arm_{00..08}.o`), and identical sanitized environment + stack footprint (explicit `-O0` on all 9 arms in Series 1 so `argc` and total `argv` byte length are 100% identical across arms).
2. **Two consecutive processes per slot (second counted):** In each slot `(arm a, copy c)`, execute process 1 uncounted, then immediately execute process 2 under `taskset -c 2 perf stat -x, -e <group>` and record process 2's counters only. Output file state (`new` via `unlink` before process 2, or `existing` after process 1) is held identical across all arms and recorded explicitly.
3. **Orthogonal Latin-square rotation schedule (jointly balancing copy and round position):**
   - **Series 1 (`K = 9`, `C = 4`):** `4` complete cycles (`m = 0..3`) × `9` cyclic rotations (`r = 0..8`) = **`36` rounds (`36` counted runs/arm, `>= 24`)**.
     - In cycle `m`, rotation `r`, arm `a` executes at position `p = (a + r) mod 9` using copy `c = (m + r) mod 4`.
     - **Exact orthogonality proof:** For every arm `a` and every round position `p in {0..8}` (unique `r = (p - a) mod 9`), as `m` sweeps `0..3`, copy `c = (m + r) mod 4` visits **all 4 copies `{0, 1, 2, 3}` exactly once in position `p`**. Every arm visits every position 4 times, every copy visits every position once, and every `(arm, copy)` pair has 9 counted runs (36/arm total).
     - Split across short `exclusive.sh` holds (`<= ~90 s` each, e.g., 1 cycle = 9 complete balanced rounds per hold) per event group (`G1`–`G4`) on `sqlite3` and `shell`.
   - **Series 2 (`K = 2`: `[A1, A2]`, `C = 4`):** `16` cycles of both orders (`[A1, A2]`, `[A2, A1]`) = **`32` counted runs/arm** (`4` runs per copy in position `0` and `4` runs per copy in position `1`), per event group (`G1`–`G4`) on `sqlite3` and `shell`.
4. **Identical-arm control check:** Within Series 1, `A6` vs `A6_dup` (genuine duplicate) plus within-arm copy spread (`max copy median / min copy median`) establish the noise floor before interpreting sub-1% deltas.

## 4. Subsequent 8-Placement Sweeps (Only After Astra Reviews Counts & Glue Patches)

- Standard 8 pads: `0 528 1056 1584 2112 2640 3168 3696` (`-DBUSTER_WF_HOT_PAD_BYTES=N` + `wf_text_pad.o` at `-DWF_PAD_BYTES=N`).
- **Separate placement checks (`wf_bench --check-placements`, zero weakening):**
  - 10-symbol `BUSTER_WF_HOT_OPTIMIZER` checked across all 8 pads of each optimizer-linked arm (`A1`, `A1b`, `A2`, `A2b`, `A3`, `A4`, `A4R`).
  - 7-symbol `BUSTER_WF_HOT_ENGINE` checked across all 8 pads of each plain-cc arm (`A5`, `A6`, `A6_committed`).
  - Disposable glue patches (`patches/wf_bench_epoch_upload.patch` and `patches/wf_bench_a4r_hotset.patch`) staged for Astra's raw-patch approval before any timing.
- **Required sweep matrix (once authorized):**
  - `sqlite3` and `shell`: `A1 vs A2` (real), `A1b vs A2b`, `A2b vs A3`, `A3 vs A4`, `A4 vs A6`, `A4R vs A6`, `A4R vs A6_committed`, `A5 vs A6`, `A6 vs A6_committed`.
  - All 8 corpora (`sqlite3`, `shell`, `lua33`, `musl1336`, `ctest220`, `raddbg`, `radbin`, `lnk`, with `SOURCE_DATE_EPOCH=1700000000`): `A4 vs A6` (`BUSTER_SWEEP_BASE_DRIVER=buster-cc BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_FLAG=-O0`), `A4R vs A6`, and `A4R vs A6_committed`.
- Unchanged qualification gate: unrounded worst deciding pad `<= 1.01` including all prescribed retests per `wf_bench --sweep`; preserve every over-1%, failed, and retest result.
