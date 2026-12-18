# Tier D Save-Time Speculative Pre-Compilation Daemon (`wf-watch`, `#5291`) — 9700X Pre-Build Census

Measurement-only pre-build census on `benchpress` (AMD Ryzen 7 9700X, Zen 5, clean `origin/main` @ `b8f097da6f4937499514a7a40a79bbbe9b19a097` including `#5368` `-MD` header replay, zero production changes to `buster14a/buster`).

## Executive Verdict: **NO-GO**

| Gate | Requirement for `GO (SCOPED)` | Measured 9700X Result | Gate Status |
| --- | --- | --- | --- |
| **1. Unprivileged watch & `< 0.2 ms` checkout (`tmpfs`/`btrfs`)** | Unprivileged `inotify`/`fanotify` handles atomic-rename saves cleanly with `< 0.2 ms` commit-time checkout on `tmpfs` and `btrfs` | Unprivileged `fanotify` fails `EPERM (1)` on `FAN_MARK_MOUNT`/`FAN_MARK_FILESYSTEM` and **`EXDEV (18)` on `77/194` (`39.7%`) real `-MD` dirs across `btrfs` subvolumes** (`/@home` vs `/@`). `inotify` requires `IN_CLOSE_WRITE \| IN_MOVED_TO` (`IN_CLOSE_WRITE` alone drops `100%` [`0/50`] of atomic renames) and filters `1×–10×` editor noise. **Checkout `< 0.2 ms` FAILS on real `btrfs` (`compress=zstd:3`):** freshly-staged dirty `.o` delivery triggers synchronous `btrfs` delalloc flush (`shell` **`1.23–1.47 ms`**, `radbin` **`1.18–1.42 ms`**, `sqlite3` **`1.56–2.09 ms`**, `raddbg` **`3.37–11.74 ms`**); even after an `8.2–13.7 ms` background `fdatasync()`, `raddbg` on `btrfs` still takes **`0.393–0.504 ms`** (`2.0×–2.5×` over `0.2 ms`), and on `tmpfs` `raddbg` `rename` (`0.206 ms`) & RAM-write (`0.771 ms`) also exceed `0.2 ms`. | **FAIL** |
| **2. `>= 5×` & `>= 5 ms` over `#5249` warm compile + bounded fan-out** | Beat `#5249` warm compile by `>= 5×` AND save `>= 5 ms` on `sqlite3`/`radbin`/`raddbg` (or `>= 50%` on multi-TU header rebuild) with bounded reverse-dep fan-out | **On `btrfs` without per-save `fdatasync`, `< 10 ms` TUs fail `< 5×`:** `lvm` `4.0×–4.3×` (`0.33 ms` saved), `shell` `1.57×–1.68×` (`0.75–0.84 ms`), `radbin` **`4.09×–4.94×` (`4.40–4.64 ms` saved, `< 5×` and `< 5 ms`)**, `sqlite3` **`3.54×–4.07×` (`< 5×`)**. **Multi-TU `btrfs` `rename`/`hardlink`/`ficlone` checkout is `1.45×–5.1×` SLOWER than `#5249` 8c warm recompile** (`Lua 33`: `2.15` vs `1.48 ms`; `musl stdio.h`: `4.98–7.40` vs `2.05 ms`; `musl features.h`: `17.36–23.45` vs `4.60 ms`). **Fan-out is unbounded/heavy-tailed:** `musl` `p95=367` (`stdio.h`), `max=1,317` (`features.h`, `98.6%`); `Lua` `p50=13.5`, `max=33` (`100%`); `RAD 5` `p90=5/5` (`base_core.h`, `47.6 ms` 1c / `29.6 ms` 8c). Live `RAD 5` abort at `2 ms` overshoots **`27.4 ms` median (`68.2 ms` max, `100%` wasted CPU)**; bursts waste `90%–99.5%` CPU at `W=0 ms` (`9.24 CPU-s` on `RAD 5`), while iterative saves waste `80%` CPU across all `W ∈ {0, 25, 100} ms` and `W >= 25 ms` delivers `0%` gain on IDE Save-and-Build macros. | **FAIL** |
| **3. Zero silent stale-cache hazard under double-save races** | `0` silent stale serves under rapid double-save races | Naive `dirty_epoch` without commit-time drain fails **`97.1%–100.0%`** (`1,942–2,000 / 2,000` stale under `100 µs` lag; `1/2,000` even at `0 µs` on `btrfs`). Unlocked concurrent `read(inotify_fd)` from watcher + commit threads still fails **`1–5 / 2,000` (`0.05%–0.25%` TOCTOU stale)** on `btrfs`. **Only mutex-serialized `inotify` drain + bookend epoch check + `IN_Q_OVERFLOW` full flush achieves `0 / 8,000` (`0.00%`)** (at `0.070 µs` clean-drain cost). | **CONDITIONAL (fragile without mutex drain)** |

**Recommendation:** **Do NOT build `#5291` (`wf-watch`).** On-demand [`#5249`](https://github.com/buster14a/buster/issues/5249) persistent warm `wf-server` + [`#4610`](https://github.com/buster14a/buster/issues/4610) `buster-ld --daemon` already deliver `0.43–0.53 ms` (`Lua lvm.c`), `2.00–2.15 ms` (`sqlite shell.c`), `5.67–5.98 ms` (`radbin`), `7.16–7.53 ms` (`sqlite3.c`), `25.8–27.1 ms` (`raddbg`), `1.48 ms` (`Lua 33` 8c), and `4.79 ms` (`musl 1,336` 8c) on demand with zero background CPU burn, zero debounce latency on Save-and-Build hotkeys, zero `btrfs` staged-file flush traps, and zero shared-host `exclusive.sh`/`cores` contention. Attack `raddbg`'s remaining `25.8 ms` deterministically via [`#5254`](https://github.com/buster14a/buster/issues/5254) (`.wfh` snapshots) + [`#5227`](https://github.com/buster14a/buster/issues/5227) (consulted-field function caching), and **reuse this census's mutex-serialized `inotify` invalidation law directly inside `#5249` (`wf-server` header-cache invalidation).**

---

## Methodology & Verification Hygiene

- **Host & pinning:** `benchpress` (AMD Ryzen 7 9700X, Linux `6.18.50-2-lts`, `cpu10/online=0`, `cpu2/scaling_governor=performance`, zero sysfs edits). 1c runs pinned to CPU `2`, cross-core watch tests pinned writer=CPU `3` / watcher=CPU `2`, 8c runs pinned to physical CPUs `0–7`.
- **Filesystems:** `tmpfs` (`/dev/shm`) and real `btrfs` (`/home` on `/dev/mapper/cryptroot`, `compress=zstd:3,ssd,space_cache=v2`, `subvol=/@home`, with `/` on `subvol=/@`; `raw/mounts.txt`).
- **Serialization:** 24 individual runs under `~/buster-fast-bench/exclusive.sh`, logging before/after `/proc/loadavg` and top-CPU `ps` (`raw/lock_holds_audit.tsv`, `0` busy-process warnings).
- **PMU & sampling integrity:** All **67/67 `perf stat` JSON files (`268/268` HW counters, `<= 4` events/pass)** verified at **`100.00%` running share** (`raw/perf_json_audit.tsv`). Sampling hygiene on 20× warm 8c `musl 1,336` (`perf record -C 0-7 -c 500000 -e cycles:u,cycles:k`) verified **`PERF_RECORD_THROTTLE=0`** and **`Total Lost Samples=0`** (`7,587` samples; `raw/perf_record_stats.txt`).
- **Object parity:** **100% SHA-256 parity (`5/5 PASS`)** across stock `buster-wf-cc`, warm in-process `tmpfs`, warm in-process `btrfs`, and checked-out `.o` files on `tmpfs` and `btrfs` (`raw/ref_sha256_targets.txt`, `raw/part_b3_warm_base.log`).

---

## Part A — `inotify` vs `fanotify` Watch-Setup & Save-Event Floor

Full tables in `summary_part_a_watch.tsv` (`raw/part_a1_a2.log`, `raw/part_a1_fanotify_err.log`, `raw/part_a3_save_lat_full.log`, `raw/part_a3_burst.log`).

### A.1 — Unprivileged `fanotify` Capability & Subvolume Probe (`uid=1000`, `CapEff=0`)

| `fanotify_init` Flags | `init` Result | `FAN_MARK_ADD` (dir inode) | `FAN_MARK_MOUNT` | `FAN_MARK_FILESYSTEM` |
| --- | --- | --- | --- | --- |
| `FAN_CLASS_NOTIF` / `FAN_CLASS_CONTENT` | **`EPERM (1)`** | — | — | — |
| `FAN_CLASS_NOTIF \| FAN_REPORT_FID` | `OK` | `OK` (single fs/subvol only) | **`EPERM (1)`** (`btrfs` & `tmpfs`) | **`EPERM (1)`** (`btrfs` & `tmpfs`) |
| `FAN_CLASS_NOTIF \| FAN_REPORT_DFID_NAME` | `OK` | `OK` on same subvol; **`EXDEV (18)` on `77/194` real `-MD` dirs across `btrfs` subvolumes (`/@home` vs `/@`)** | **`EPERM (1)`** (`btrfs` & `tmpfs`) | **`EPERM (1)`** (`btrfs` & `tmpfs`) |
| `FAN_CLASS_NOTIF \| FAN_REPORT_DFID_NAME_TARGET` | `OK` | Same (`EXDEV` across subvols) | **`EPERM (1)`** (`btrfs` & `tmpfs`) | **`EPERM (1)`** (`btrfs` & `tmpfs`) |

Whole-mount / whole-filesystem recursive `fanotify` watching requires `CAP_SYS_ADMIN` (`EPERM`), and unprivileged per-directory `FAN_REPORT_DFID_NAME` fails with **`EXDEV (18: Invalid cross-device link)`** whenever a project's `-MD` headers span two filesystems or `btrfs` subvolumes (`9/10` failed on `Lua`, `19/125` on `raddbg`, `77/194` combined; `raw/part_a1_fanotify_err.log`).

### A.2 — Watch-Tree Registration Floor & Kernel Memory (Real `#5368` `-MD` Directories)

| Tree | Unique Dirs | `inotify` OK | `inotify` Median (`p95`) | `µs / dir` | `fanotify` OK / Fail | `fanotify` Median |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `Lua 33` (`-MD`) | `10` | `10/10` | `15.38 µs` (`15.91 µs`) | `1.538` | `1/10` (`9 EXDEV`) | `6.57 µs` |
| `musl 1,336` (`-MD`) | `56` | `56/56` | `46.11 µs` (`47.23 µs`) | `0.823` | `56/56` (`0` fail, all on `/@`) | `55.76 µs` |
| `raddbg` (`-MD`) | `125` | `125/125` | `91.84 µs` (`93.41 µs`) | `0.735` | `106/125` (`19 EXDEV`) | `99.69 µs` |
| `RAD 5` (`-MD`) | `135` | `135/135` | `98.92 µs` (`99.88 µs`) | `0.733` | — | — |
| All corpora (`-MD`) | `194` | `194/194` | `153.15 µs` (`154.96 µs`) | `0.789` | `117/194` (`77 EXDEV`) | `149.19 µs` |
| Synthetic `2,000` dirs (`btrfs` / `tmpfs`) | `2,000` | `2,000/2,000` | `1,038.8 µs` / `883.9 µs` | `0.519` / `0.442` | — | — |

Marginal kernel slab (`SUnreclaim` across `10,000` watches = `2,000` dirs × `5` instances): `324 KiB` (`33.2 B/watch` on `btrfs`) / `648 KiB` (`66.4 B/watch` on `tmpfs`), reclaimed immediately on `close()`.

### A.3 — Save-to-Event Wake Latency, Editor Noise & Burst Overflow (`tmpfs` & `btrfs`)

Writer on CPU `3`, watcher sleeping in `epoll_wait` on CPU `2` (`enter_p50`: `t_read - t_commit_syscall_enter`; `exit_p50` can be negative when `fsnotify_close`/`fsnotify_move` wakes CPU `2` before `btrfs` returns from `close()`/`rename()` on CPU `3`).

| Pattern | FS | Size | Detected | Save `p50` | Wake `enter_p50` (`p95`) | Wake `exit_p50` | Events / Save | Noise Ratio |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Direct `O_TRUNC` + `close` | `tmpfs` | `4 KB` / `1 MB` | `100%` | `1.85` / `86.9 µs` | `1.92` (`2.45`) / `2.14` (`2.58`) `µs` | `+1.48` / `+1.47 µs` | `1.00` | `0.00×` |
| Direct `O_TRUNC` + `close` | `btrfs` | `4 KB` / `1 MB` | `100%` | `4.26` / `426.4 µs` | `1.83` (`2.19`) / `1.85` (`2.46`) `µs` | `+0.52` / `-201.2 µs` | `1.00` | `0.00×` |
| VS Code/Clangd atomic (`IN_CLOSE_WRITE` ONLY) | `tmpfs` / `btrfs` | `4 KB` | **`0/50 (0%)`** | `3.21` / `12.6 µs` | **MISSED** | **MISSED** | `1.00` (`.tmp`) | **∞ (100% miss)** |
| VS Code/Clangd atomic (`CLOSE_WRITE \| MOVED_TO`) | `tmpfs` | `4 KB` / `64 KB` | `100%` | `3.40` / `8.36 µs` | `1.34` (`1.83`) / `1.34` (`1.80`) `µs` | `+0.02` / `-1.72 µs` | `2.00` (`4.00` full mask) | `1.00×` (`3.00×`) |
| VS Code/Clangd atomic (`CLOSE_WRITE \| MOVED_TO`) | `btrfs` | `4 KB` / `64 KB` | `100%` | `12.96` / `64.9 µs` | `7.64` (`9.34`) / **`47.78` (`50.54`) `µs`** | `-0.71` / `-3.37 µs` | `2.00` (`4.00` full mask) | `1.00×` (`3.00×`) |
| Vim (`.swp` + `4913` + `~` + write) | `tmpfs` / `btrfs` | `4 KB` | `100%` | `8.29` / `26.8 µs` | `0.96` (`1.93`) / `1.67` (`2.08`) `µs` | `+0.62` / `+1.21 µs` | **`4.00` (`11.00` full mask)** | **`3.00×` (`10.00×`)** |
| Burst `10 / 50 / 200` direct (`4 KB`) | `tmpfs` | `4 KB` | `0 ovf` | `0.016 / 0.079 / 0.314 ms` | `ev_p50 = 1.08–1.20 µs` (`max 4.2 µs`) | `drain 0.62–0.76 µs` | `1.00` | `0.00×` |
| Burst `10 / 50 / 200` atomic (`4 KB`) | `btrfs` | `4 KB` | `0 ovf` | `0.153 / 0.793 / 3.497 ms` | `ev_p50 = 9.09–10.10 µs` (`max 79.7 µs`) | `drain -1.04..-2.65 µs` | `2.00` | `1.00×` |
| `IN_Q_OVERFLOW` probe (`20,000` events) | `tmpfs` / `btrfs` | — | **`16,384` recv** | `15.26` / `31.83 ms` | — | — | **`3,616` lost** | **`saw_IN_Q_OVERFLOW=1`** |

---

## Part B — Commit-Time Validity Check, `.o` Delivery Floor & Double-Save Races

Full tables in `summary_part_b_checkout.tsv` and `summary_part_b_race.tsv` (`raw/part_b1_check_cost.log`, `raw/part_b2_deliver_obj.log`, `raw/part_b2b_btrfs_flush.log`, `raw/part_b3_warm_base.log`, `raw/part_b3_ipc_checkout.log`, `raw/part_b4_race.log`, `raw/part_b4b_race_mutex.log`, `raw/part_b5_multi.log`).

### B.1 — Commit-Time Validity Check Ladder (CPU `2`, `100.00%` `perf stat`)

| Target | `-MD` Files (`-MMD`) | Input Bytes (`-MD`) | Pure Atomic `dirty_epoch` | Race-Free `inotify` Drain (`EAGAIN`) | Drain + 1 `statx` | Full `-MD` `statx` Sweep (`-MMD`) | Full `-MD` `VAESENC` Hash (`-MMD`) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `Lua lvm.c` | `125` (`19`) | `661 KB` | `< 0.001 µs` | **`0.070 µs`** | `0.381 µs` | `32.87 µs` (`5.97 µs`) | `105.23 µs` (`20.12 µs`) |
| `sqlite shell.c` | `163` | `2.62 MB` | `< 0.001 µs` | **`0.070 µs`** | `0.381 µs` | `42.08 µs` | `187.82 µs` |
| `sqlite3.c` | `170` | `10.29 MB` | `< 0.001 µs` | **`0.070 µs`** | `0.361 µs` | `43.13 µs` | `418.40 µs` (`24.6 GB/s`) |
| `RAD radbin` | `508` (`163`) | `10.23 MB` | `< 0.001 µs` | **`0.070 µs`** | `0.431 µs` | `164.37 µs` (`59.31 µs`) | `680.15 µs` (`218.32 µs`) |
| `RAD raddbg` | `761` (`373`) | `35.52 MB` | `< 0.001 µs` | **`0.070 µs`** | `0.421 µs` | **`257.81 µs`** (`137.58 µs`) | **`2,768.64 µs`** (`1,844.87 µs`) |

### B.2 & B.3 — E2E Commit-Time Checkout vs `#5249` Warm Compile (`tmpfs` & `btrfs`, `100%` SHA-256 Parity)

All delivery runs replace a genuine distinct-inode existing `.o` (avoiding POSIX's same-inode `rename()` no-op). Cross-FS `tmpfs -> btrfs` `rename`, `link`, and `FICLONE` all fail with **`EXDEV (18)`** (`raw/part_b5_multi.log`).

| Target (`.o` Size) | FS | `#5249` Warm Compile (`b8f097da`, total / write) | E2E IPC+Drain + `rename` (dirty staged) | E2E IPC+Drain + `mem_write_trunc` | Dirty `hardlink` / `ficlone_dirty` (`btrfs`) | Pre-Synced `hardlink` / `ficlone` / `rename_synced` | `btrfs` `fdatasync` Tax / Save | Speedup vs Warm (`rename` / `mem_wr`) | Saved (`rename` / `mem_wr`) |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `Lua lvm.c` (`80 KB`) | `tmpfs` | `0.425 ms` (`0.003`) | `5.57 µs` | `9.18 µs` | — | `8.65 µs` / N/A / — | — | `76.3×` / `46.3×` | `0.42 / 0.42 ms` |
| `Lua lvm.c` (`80 KB`) | `btrfs` | `0.437 ms` (`0.012`) | `102.14 µs` | `110.02 µs` | `102.2` / `140.9 µs` | `14.3` / `17.8` / `23.5 µs` | `8.22 ms` | **`4.28×` / `3.97×`** | `0.34 / 0.33 ms` |
| `sqlite shell.c` (`744 KB`) | `tmpfs` | `1.995 ms` (`0.023`) | `20.93 µs` | `64.50 µs` | — | `21.08 µs` / N/A / — | — | `95.3×` / `30.9×` | `1.97 / 1.93 ms` |
| `sqlite shell.c` (`744 KB`) | `btrfs` | `2.068 ms` (`0.100`) | **`1,229.75 µs`** | **`1,314.21 µs`** | **`1,468.6` / `1,232.4 µs`** | `43.9` / `54.6` / `68.4 µs` | `9.84 ms` | **`1.68×` / `1.57×`** | `0.84 / 0.75 ms` |
| `radbin` (`1.64 MB`) | `tmpfs` | `5.668 ms` (`0.054`) | `38.42 µs` | `138.71 µs` | — | `39.27 µs` / N/A / — | — | `147.5×` / `40.9×` | `5.63 / 5.53 ms` |
| `radbin` (`1.64 MB`) | `btrfs` | `5.817 ms` (`0.221`) | **`1,178.72 µs`** | **`1,422.46 µs`** | **`1,177.7` / `1,226.7 µs`** | `80.6` / `98.3` / `122.6 µs` | `9.76 ms` | **`4.94×` / `4.09×`** | **`4.64 / 4.40 ms`** |
| `sqlite3.c` (`2.16 MB`) | `tmpfs` | `7.159 ms` (`0.063`) | `48.17 µs` | `177.02 µs` | — | `48.50 µs` / N/A / — | — | `148.6×` / `40.4×` | `7.11 / 6.98 ms` |
| `sqlite3.c` (`2.16 MB`) | `btrfs` | `7.379 ms` (`0.284`) | **`1,813.30 µs`** | **`2,086.71 µs`** | **`1,556.2` / `1,563.4 µs`** | `100.7` / `122.8` / `152.5 µs` | `9.66 ms` | **`4.07×` / `3.54×`** | `5.57 / 5.29 ms` |
| `raddbg` (`9.38 MB`) | `tmpfs` | `25.813 ms` (`0.743`) | **`206.32 µs`** | **`770.81 µs`** | — | `190.11 µs` / N/A / — | — | `125.1×` / `33.5×` | `25.61 / 25.04 ms` |
| `raddbg` (`9.38 MB`) | `btrfs` | `26.915 ms` (`1.792`) | **`3,373.77 µs`** | **`5,227.75 µs`** | **`3,433.1` / `11,743.1 µs`** | **`392.9` / `468.6` / `504.2 µs`** | `13.68 ms` | `7.98×` / `5.15×` (`2.29×` `ficlone_dirty`) | `23.54 / 21.69 ms` |

**Key `btrfs` kernel law discovered (`raw/part_b2b_btrfs_flush.log`):** On `btrfs` (`compress=zstd:3`), a freshly written staged `.o` (`< 30 s` old, dirty delalloc extents still in page cache) triggers a **synchronous delalloc flush + zstd compression** on `rename()`, `link()+rename()`, `ioctl(FICLONE)`, and `O_TRUNC` writes (`1.18–11.74 ms`!). Avoiding that flush requires `8.2–13.7 ms` of background `fdatasync()` per save (causing NVMe write amplification on speculative outputs that may never be built), and even pre-flushed `raddbg.o` replacement on `btrfs` still takes **`0.39–0.50 ms` (`> 0.2 ms`)** just to unlink the old `9.38 MB` inode's extents.

### B.4 — Rapid Double-Save Race Stress Test (`2,000` Iterations Each; Same-Size 16 B Edits)

| Scenario (`2,000` iters) | Protocol 1: Naive `dirty_epoch` (no commit drain) | Protocol 2a: Unlocked Concurrent `inotify` Drain | Protocol 2b: Mutex-Serialized `inotify` Drain | Protocol 3: `statx` Only (Linux 6.18 multigrain) |
| --- | ---: | ---: | ---: | ---: |
| `tmpfs` direct (`0` / `100 µs` lag) | **`2,000` / `2,000` stale** | `0` / `0` | **`0`** | `0` (`same_ts=0`) |
| `tmpfs` atomic (`0` / `100 µs` lag) | `0` / **`1,996` stale** | `0` / `0` | **`0`** | `0` (`same_ts=0`) |
| `btrfs` direct (`0` / `100 µs` lag) | **`1` / `1,942` stale** | `0` / **`5` stale (TOCTOU!)** | **`0`** | `0` (`same_ts=0`) |
| `btrfs` atomic (`0` / `100 µs` lag) | **`1` / `1,970` stale** | `0` / **`1` stale (TOCTOU!)** | **`0`** | `0` (`same_ts=0`) |

Unlocked concurrent `read(inotify_fd)` from watcher + commit threads leaks **`1–5 / 2,000` silent stale serves** on `btrfs` because the watcher thread removes the event from the kernel queue before incrementing `dirty_epoch`, causing a concurrent commit thread's `read()` to observe `EAGAIN` against the old epoch. Serializing `read(inotify_fd)` + `dirty_epoch++` under a mutex eliminates all stale serves (`0 / 8,000`).

---

## Part C — Header-Edit Fan-Out, Multi-TU Checkout & Wasted CPU Under Debounce

Full tables in `summary_part_c_fanout.tsv` (`raw/dep_graph_summary.tsv`, `raw/part_c1_lua_rad.log`, `raw/part_c2_musl.log`, `raw/part_b5_multi.log`, `raw/part_c4_debounce_and_audit.log`).

### C.1 — Exact Reverse-Dependency Fan-Out & Measured 1c/8c Warm Speculative Rebuilds vs Multi-TU Checkout

| Corpus / Central Header | Fan-Out Distribution (`-MMD` user / `-MD` all `.h`) | Affected TUs | `#5249` Warm Rebuild 1c / 8c (`8c CPU-ms`) | Multi-TU Checkout 8c `tmpfs` (`rename` / `mem_notrunc`) | Multi-TU Checkout 8c `btrfs` (`rename` / `hardlink` / `ficlone` / `mem_notrunc`) |
| --- | --- | ---: | ---: | ---: | ---: |
| `Lua 33` (`lua.h`, `luaconf.h`) | User `.h` (`26`): `p50=13.5`, `p95=33`, `max=33`, `mean=13.7` | `33` (`100%`) | `2.84 ms` / **`1.48 ms`** (`6.79 CPU-ms`) | `0.084` / `0.053 ms` | **`2.149 ms` (`1.45×` SLOWER!)** / `0.402` / `0.466` / `0.097 ms` |
| `musl` (`stdio.h`) | All `.h` (`241`): `p50=5`, **`p95=367`**, `p99=1,024`, **`max=1,317`**, `mean=80.5` | `367` (`27.5%`) | `4.97 ms` / **`2.05 ms`** (`15.94 CPU-ms`) | `0.775` / `0.101 ms` | **`7.399 ms` (`3.6×` SLOWER!)** / **`4.979`** / **`5.824`** / `0.304 ms` |
| `musl` (`errno.h`) | `46.3%` of repo | `618` (`46.3%`) | `7.42 ms` / **`3.13 ms`** (`23.81 CPU-ms`) | — | — |
| `musl` (`features.h`) | `98.6%` of repo | `1,317` (`98.6%`) | `13.54 ms` / **`4.60 ms`** (`36.00 CPU-ms`; full `1,336` tmpfs `4.79 ms`) | `2.143` / `0.405 ms` (`+0.84 ms` IPC) | **`23.447 ms` (`5.1×` SLOWER!)** / **`17.360`** / **`20.501`** / `0.882 ms` |
| `RAD 5` (`base_core.h`, `base_arena.h`) | User `.h` (`249`): `p50=1`, `p75=3`, **`p90=5` (`100%`)** | `5` (`100%`, `14.71 MB`) | `47.58 ms` / **`29.58 ms`** (`68.45 CPU-ms`) | `0.720` / `0.508 ms` | **`8.464 ms`** / `0.896` / `1.019` / `2.824 ms` |

On `btrfs`, multi-TU directory `rename`/`hardlink`/`ficlone` checkout actually degrades on 8 threads vs 1 thread (`musl features.h` `20.90 -> 23.45 ms`) due to `btrfs` directory `i_rwsem` contention, making cached checkout **`1.45×–5.1×` SLOWER** than simply recompiling from scratch on `#5249`'s 8c warm server!

### C.2 — Live Abort-on-Save Overshoot & Debounce Window `{0, 25, 100} ms` CPU Waste

- **Live abort-on-save (`raw/part_c1_lua_rad.log`, `raw/part_c2_musl.log`):**
  - `RAD 5` 8c (`base_core.h`), abort signaled at `2.0 ms`: **`5.0/5` TUs still finish** (`27.41 ms` median overshoot, **`68.25 ms` max**, `69.06 CPU-ms` = `100%` wasted CPU) because Wavefront compiles a unity TU without mid-TU cancellation checkpoints.
  - `musl features.h` 8c, abort at `2.0 ms`: `570/1,317` TUs done, `0.177 ms` overshoot (`0.407 ms` max), `16.77 CPU-ms` wasted.
- **Debounce dilemma (`{0, 25, 100} ms`, 8c; `raw/part_c4_debounce_and_audit.log`):**
  - **Formatter / `git checkout` burst (`10 / 50 / 200` saves over `15 / 80 / 300 ms`) at `W = 0 ms`:** **`90.0% / 98.0% / 99.5%` wasted CPU** (`RAD 5`: `418 / 2,276 / 9,244 CPU-ms`; `musl`: `115 / 627 / 2,418 CPU-ms`; `Lua 33`: `25 / 135 / 547 CPU-ms`).
  - **Setting `W = 25 ms` or `100 ms`** eliminates burst aborts (`0%` waste on raw bursts), **but**:
    1. **Iterative / autosave editing (`5` saves over `5 s` before building):** wastes **`80.0%` CPU** identically across ALL `W ∈ {0, 25, 100} ms` (`185.8 CPU-ms` wasted per build on `RAD 5`, `51.2 CPU-ms` on `musl`, `11.0 CPU-ms` on `Lua 33`).
    2. **IDE Save-and-Build latency (`:wa | make`, `Ctrl+B`):** `RAD 5` speculative cache is not ready until **`49.6 ms` (`W=25 ms`) or `124.6 ms` (`W=100 ms`)** after save — `0%` speedup when the build runs immediately after save!

---

## Files in This Record

- `provenance.txt`: host, kernel, CPU, SMT/governor, `btrfs`/`tmpfs` mounts, toolchain, lock/PMU/sampling/parity verification.
- `summary_decision_gates.tsv`: explicit Decision Gate scoring and NO-GO recommendation.
- `summary_part_a_watch.tsv`: Part A (`fanotify` probe, `inotify` setup, save latency, noise ratios, bursts, `IN_Q_OVERFLOW`).
- `summary_part_b_checkout.tsv`, `summary_part_b_race.tsv`: Part B (validity-check ladder, `tmpfs`/`btrfs` delivery, E2E IPC checkout vs `#5249` warm compile, SHA-256 parity, rapid double-save races).
- `summary_part_c_fanout.tsv`: Part C (`-MD`/`-MMD` reverse-dep fan-out, 1c/8c header rebuilds, multi-TU checkout, live abort overshoot, `{0, 25, 100} ms` debounce waste).
- `raw/`: all raw logs, `perf_json_audit.tsv` (`67` files / `268` counters at `100.00%`), `perf_record_stats.txt` (`PERF_RECORD_THROTTLE=0`), `lock_holds_audit.tsv` (`24` holds), `ref_sha256_targets.txt`, per-corpus fan-out & per-TU compile-time TSVs, and `mounts.txt`.
- `scripts/`: all disposable C benchmark harnesses (`dep_graph.c`, `part_a_watch.c`, `fanotify_err_probe.c`, `part_b_checkout.c`, `part_b5_multi.c`, `warm_compile_bench.c`, `part_c_debounce.c`, `perf_wrap.c`, `audit_hygiene.c`) and runner scripts.
- `SHA256SUMS`: SHA-256 digests of every file in this record.
