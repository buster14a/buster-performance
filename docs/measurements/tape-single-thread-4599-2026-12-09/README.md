# Single-thread tape-path throughput and 6-layer persistent lane cache (buster14a/buster#4599)

Raw 9700X measurement evidence for [buster14a/buster#4599](https://github.com/buster14a/buster/pull/4599), recorded on `benchpress` under `~/buster-fast-bench/exclusive.sh`, pinned to a single logical CPU (`taskset -c 2`), built with `BUSTER_HOST_ARCH=znver5` in `Release` mode using CI's pinned Clang 23.1.4 (`7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`).

## Host and environment

- **Machine:** `benchpress`, AMD Ryzen 7 9700X 8-Core Processor (16 logical CPUs; CPU 10 offline, pinned to CPU 2 via `taskset -c 2`).
- **Kernel:** `Linux benchpress 6.18.50-2-lts #1 SMP PREEMPT_DYNAMIC Tue, 08 Sep 2026 10:48:06 +0000 x86_64 GNU/Linux`.
- **Transparent Huge Pages:** `[always] madvise never`.
- **Toolchain:** Clang 23.1.4 (`llvm-project` `7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`), `ld.lld`, `BUSTER_HOST_ARCH=znver5`, `--config Release`.
- **Corpora:**
  - SQLite (`sqlite3.c`, 9,507,037 B) from `/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite/sqlite3.c`.
  - RAD Debugger 5 unity builds (74.20 MB total: `metagen_main.c` 8.37 MB, `raddbg_server_main.c` 8.91 MB, `radbin_main.c` 10.26 MB, `lnk.c` 11.16 MB, `raddbg_main.c` 35.51 MB) from the frozen `raddebugger` checkout on `benchpress`.
  - Lua 5.4.8 (33 units, 13.81 MB) from the frozen corpus on `benchpress`.
  - musl 1.2.5 (1,355 per-process units, 73.78 MB; 1,336 basename-unique `--lanes 1` units, 72.75 MB) from the frozen corpus on `benchpress`.
- **Events:** `perf stat` with `task-clock,cycles:u,instructions:u,branch-misses:u,page-faults` (`r=5` for SQLite/Lua, `r=3` for RAD/musl), outputs in `/dev/shm` tmpfs.

## Record contents

This record preserves **both** full 9700X measurement sets:

1. [`post-rebase-5271f78c8/`](post-rebase-5271f78c8/) — **Post-rebase exact PR #4599 HEAD** (`5271f78c8012901dcfbf7abb6e99793ab88e62af`) vs rebased `main` base (`cb306f7817b27b823c87e2978dfe72b55ac31f02`):
   - Build logs: `results/build-base-cb306f781.log`, `results/build-head-5271f78c8-shifts.log`
   - Interleaved A/B + 3-placement code-shift check (`c_tape.c` shifts `0`, `16`, `32` bytes): `results/ab-and-shifts.log`, `scripts/run_ab_and_shifts.sh`
   - `.comment = buster tape`, byte-identical `.o` parity (33/33 Lua, 1,336/1,336 musl), byte-identical musl stderr, and linked SQLite/Lua execution: `results/parity.log`, `scripts/run_parity.sh`
   - Post-merge roofline follow-up (`musl` 1,248 tape-only vs 88 fallback split + all-core 8C/15T scaling): `results/musl-split-and-allcore.log`
2. [`pre-rebase-504a33d77/`](pre-rebase-504a33d77/) — **Pre-rebase development build** on `504a33d77883c748026329714326f5f3c8cddf9b` (`compiler-base` vs `compiler-final`, equivalent to pre-rebase commit `b7a49e469ec7640f36e16f3882bf60720d5ca082`):
   - Standalone harness logs & musl bail inventories: `results/base-hold1.log`, `results/base-summary.txt`, `results/base-musl.bails`, `results/final-build.log`, `results/final-hold1.log`, `results/final-summary.txt`, `results/final-musl.bails`
   - Interleaved A/B + parity & linked execution: `results/final-ab-and-parity.log`, `results/final-musl-1336-parity.log`
   - 3-placement code-shift check (`c_tape.c` shifts `0`, `16`, `32` bytes): `results/final-shifts-0-16-32.log`
   - Scripts: `scripts/bench4.sh`, `scripts/build_base.sh`, `scripts/final_ab_and_parity.sh`

## Binary SHA-256 digests (omitted binaries)

| Set | Binary | SHA-256 |
| --- | --- | --- |
| Post-rebase (`cb306f781` vs `5271f78c8`) | `compiler-cb306f781` (base) | `53ee64bb53e8fcdcd0295c080a44c12ee199ba773a5525bf2fcb038ebf01ba6d` |
| Post-rebase (`cb306f781` vs `5271f78c8`) | `compiler-5271f78c8` (head) | `99d8f8c0519119f1bfbaea1499d2906742f2d9bed98a44d5497efac6d94298cc` |
| Post-rebase (`cb306f781` vs `5271f78c8`) | `pr4599-shifts/compiler-0` | `c959ad1da247e509409cfaa428a32abd3357a9de0280edf803b3e71fe90e2c0a` |
| Post-rebase (`cb306f781` vs `5271f78c8`) | `pr4599-shifts/compiler-16` | `8ae93e431515123d204c0e96d9d8d0f0c1d0053317aa3e69e2c53d1b26e184ff` |
| Post-rebase (`cb306f781` vs `5271f78c8`) | `pr4599-shifts/compiler-32` | `8ea0d18ec911b350ffe5a3c7e836f77bd1d74ff2987fa0b7a84d53bb5be9defc` |
| Pre-rebase (`504a33d77`) | `compiler-base` | `39162a377f9543d5de5bc40c4bebd5777a0703e62bbf7485a787f398c6441bde` |
| Pre-rebase (`504a33d77`) | `compiler-final` | `a8b7430933311794430adb529efe6eebf645dd9487dc6234e2c4bd89222ab9ac` |

## 1. Post-rebase results: `cb306f781` vs `5271f78c8` (exact PR #4599 HEAD)

### Interleaved A/B (`post-rebase-5271f78c8/results/ab-and-shifts.log`)

| Workload | Bytes | Base (`cb306f781`) tc / cycles / insns | Head (`5271f78c8`) tc / cycles / insns | Throughput | Speedup |
| --- | ---: | ---: | ---: | ---: | ---: |
| SQLite (`sqlite3.c`, mean of 2× r=5) | 9.51 MB | 14.33 ms / 73.34M / 174.21M | **13.83 ms** / 71.01M / 171.67M | 0.69 GB/s | **1.04×** |
| RAD `metagen_main.c` | 8.37 MB | 9.92 ms / 47.08M / 138.87M | **9.69 ms** / 46.37M / 134.07M | 0.86 GB/s | **1.02×** |
| RAD `raddbg_server_main.c` | 8.91 MB | 11.37 ms / 53.73M / 155.35M | **11.04 ms** / 52.50M / 149.95M | 0.81 GB/s | **1.03×** |
| RAD `radbin_main.c` | 10.26 MB | 17.50 ms / 85.08M / 249.78M | **17.03 ms** / 82.94M / 242.91M | 0.60 GB/s | **1.03×** |
| RAD `lnk.c` | 11.16 MB | 21.51 ms / 105.76M / 291.16M | **20.54 ms** / 101.16M / 285.02M | 0.54 GB/s | **1.05×** |
| RAD `raddbg_main.c` | 35.51 MB | 55.39 ms / 272.57M / 897.90M | **53.98 ms** / 265.06M / 877.77M | 0.66 GB/s | **1.03×** |
| RAD 5-unit total | 74.20 MB | 115.69 ms / 564.22M / 1,733.06M | **112.28 ms** / 548.03M / 1,689.72M | 0.66 GB/s | **1.03×** |
| Lua 5.4.8 per-proc (33 units) | 13.81 MB | 37.50 ms tc (39.63 ms wall) / 151.55M | **34.95 ms** tc (37.03 ms wall) / 141.59M | 0.40 GB/s | **1.07×** |
| Lua 5.4.8 `--lanes 1` (33 units) | 13.81 MB | 32.46 ms tc / 139.82M / 324.02M (4,256 flt) | **14.66 ms** tc / 73.85M / 170.92M (1,484 flt) | 0.94 GB/s | **2.21×** |
| musl 1.2.5 per-proc (1,355 units) | 73.78 MB | 708.22 ms tc (788.06 ms wall) / 2,162.4M | **681.56 ms** tc (761.61 ms wall) / 2,037.8M | 0.11 GB/s | **1.04×** |
| musl 1.2.5 `--lanes 1` (1,336 units) | 72.75 MB | 495.19 ms tc / 1,934.3M / 5,138.7M (105,558 flt) | **155.21 ms** tc / 740.02M / 1,727.8M (17,893 flt) | 0.47 GB/s | **3.19×** |

### 3-placement code-shift check (`c_tape.c` shifts `0`, `16`, `32`)

| Workload | Base (`cb306f781`) | Shift `0` | Shift `16` | Shift `32` |
| --- | ---: | ---: | ---: | ---: |
| SQLite (`r=5`) | 14.09 ms / 72.42M cyc | **13.74 ms** / 70.65M cyc | **13.74 ms** / 70.68M cyc | **13.76 ms** / 70.85M cyc |
| RAD `raddbg_main.c` (`r=3`) | 55.85 ms / 274.09M cyc | **54.11 ms** / 264.91M cyc | **54.09 ms** / 264.69M cyc | **54.03 ms** / 264.45M cyc |
| Lua 5.4.8 `--lanes 1` (`r=5`) | 32.46 ms / 139.82M cyc | **14.58 ms** / 73.67M cyc | **14.47 ms** / 73.38M cyc | **14.48 ms** / 73.43M cyc |
| musl 1.2.5 `--lanes 1` (`r=3`) | 495.19 ms / 1,934.3M cyc | **153.68 ms** / 737.99M cyc | **154.18 ms** / 739.50M cyc | **154.12 ms** / 739.24M cyc |

### Parity and execution (`post-rebase-5271f78c8/results/parity.log`)

- `.comment = buster tape`: SQLite (`1/1`), RAD Debugger (`5/5`), Lua 5.4.8 (`33/33`), musl 1.2.5 (`1,248/1,336` in `--lanes 1`, `1,267/1,355` across all per-proc units; 88 fallback units: 68 `_Complex`, 9 VLA, 11 misc).
- Byte-identical `.o` parity (`--lanes 1` cached vs per-process uncached): `0/33` diffs on Lua 5.4.8, `0/1,336` diffs on musl 1.2.5.
- Diagnostic stderr parity on musl (`--lanes 1` head vs base): exact match (`285,172` bytes).
- Linked & executed binaries: `SQLITE_EXEC sum=100 cnt=4 rc=1` (exit 0) and `LUA_EXEC 50005000 6765 42 99 buster-tape 1` (exit 0).

## 2. Pre-rebase results: `504a33d77` (`compiler-base` vs `compiler-final`)

Preserved in [`pre-rebase-504a33d77/`](pre-rebase-504a33d77/) (note: this pre-rebase snapshot still enabled `lean_arenas` on plain `-c`, which was later re-gated on `--tape` in `5271f78c8` to preserve `tests/arena/resources.c` reservation checks):

| Workload | Bytes | Base (`504a33d77`) | Final (`compiler-final`) | Throughput | Speedup |
| --- | ---: | ---: | ---: | ---: | ---: |
| SQLite (`sqlite3.c`) | 9.51 MB | 14.24 ms / 72.18M / 171.83M | **13.62 ms** / 69.98M / 168.76M | 0.70 GB/s | **1.05×** |
| RAD 5-unit total | 74.20 MB | 118.52 ms / 565.5M / 1,720.0M | **112.22 ms** / 544.1M / 1,672.7M | 0.66 GB/s | **1.06×** |
| Lua 5.4.8 per-proc (33 units) | 13.81 MB | 38.08 ms tc (40.24 ms wall) | **34.25 ms** tc (35.95 ms wall) | 0.40 GB/s | **1.11×** |
| Lua 5.4.8 `--lanes 1` (33 units) | 13.81 MB | 32.36 ms tc / 139.19M / 323.13M | **14.55 ms** tc (14.34 ms standalone) / 73.24M / 169.36M | 0.95–0.96 GB/s | **2.22×–2.24×** |
| musl 1.2.5 per-proc (1,355 units) | 73.78 MB | 720.14 ms tc (796.77 ms wall) | **656.00 ms** tc (719.60 ms wall) | 0.11 GB/s | **1.10×** |
| musl 1.2.5 `--lanes 1` (1,336 units) | 72.75 MB | 491.69 ms tc / 1,928.5M / 5,128.9M | **154.86 ms** tc (152.41 ms standalone) / 738.95M / 1,719.7M | 0.47–0.48 GB/s | **3.18×–3.22×** |

---
Agent session: 44b03e8f-3abd-4872-adb4-c31310079538 (Google Antigravity session ID; no share URL is exposed)
Model: Google / Gemini 4 Neon (XHigh)
