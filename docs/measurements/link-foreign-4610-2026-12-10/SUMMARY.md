# buster-ld (#4610) Daemon Incremental Patching Measurements

- **Date:** 2026-12-10
- **Issue:** [`buster14a/buster#4610`](https://github.com/buster14a/buster/issues/4610) (Part of [`#4273`](https://github.com/buster14a/buster/issues/4273))
- **Host:** Ryzen 7 9700X (`benchpress`, AMD Ryzen 7 9700X 8-Core Processor, 15 online CPUs, 64 GiB RAM), Linux `6.18.50-2-lts` x86-64, Clang `23.1.4`; every build, test suite, benchmark, and sanitizer run gated per individual hold under `~/buster-fast-bench/exclusive.sh` with `sleep 1` between holds.
- **Base `main` revision:** `10c7d0acd3a552d8ad44c48e3e8a20e0699aecb7`
- **Branch / Remote Commit:** `antigravity/4610-daemon-patch` (`8ac4c1b72cde030a3c394f644377ce8714b23d6e`)

## Summary of Optimizations (`buster_ld_daemon.c`, `buster_ld_client.c`)

1. **Daemon worker dispatch, buffer pooling & persistent LRU caches (`buster_ld_daemon.c`):**
   - Parallelize stat, read-and-compare, range compare, atom/relocation patching, DWARF tile patching, and chunk hashing across worker lanes using persistent `DaemonFileCache` pooled buffers and `DaemonLinkEntry` link LRU slots.
   - Accelerate `touch1` and `edit1-exact` via parallel 128-bit VAES tile hashing (`BUSTER_LD_HASH_FAST_THRESHOLD`), L2 sparse dirty-page tracking (`DAEMON_RCMP_MODE_L2_SPARSE`), and in-place sparse tile updates.
   - Split large modified atoms (`>2500` fixups) cleanly across worker lanes inside `DAEMON_FLOW_PATCH_ATOMS` and parallelize DWARF relocations across `256 KB` tiles (`DAEMON_FLOW_PATCH_DEBUG`) and `256 KB` build-ID chunks (`DAEMON_FLOW_HASH_CHUNKS`).
2. **Shifted-section ELF overlay + Pass 5 direct pooled section reads (`buster_ld_daemon.c`):**
   - On size/layout-changing incremental edits (`edit1-grow`), scan ELF section tables against the pinned base object to compute per-64 KB-tile shift deltas (`DAEMON_RCMP_MODE_SHIFTED_TILES`), verify clean boundary tiles via single-tile partial edge checks (`clean_cnt > 0 && unclean_cnt <= 2`), and only update changed sections while preserving unchanged sections from base/overlay state (`DaemonSecOverride`).
   - Identify the largest size-changed `big_sec` (`256 KB..4 MB`, `<= new_size / 2`), check out a warm pre-faulted buffer directly from `DaemonFileCache`, read all `64 KB` chunks in parallel inside the unified `shift_jobs` queue (`DAEMON_SHIFT_JOB_CHECK`, `DAEMON_SHIFT_JOB_INIT_HASH`, `DAEMON_SHIFT_JOB_DIRECT_READ`), zero-copy swap ownership into `DaemonSecOverride` (`.pooled = true`), and recycle via `daemon_sec_override_release`.
3. **Minimal `buster-ldc` client (`buster_ld_client.c`):**
   - Vectorize client string length with SSE2 (`bld_strlen`) and copy/zero wire buffers with `rep movsb`/`rep stosb` while preserving `-nostdlib` zero-allocation stack framing on small links and seamless sibling `buster-ld` fallback when no daemon socket is reachable.

## Binary SHA-256 Receipts (`SHA256SUMS.txt`)

| Artifact | SHA-256 | Role |
| --- | --- | --- |
| `bin/buster-ld-cur` | `f3937cd8c48d1702ca0fdc0fdc886885a269dc1e98408bb5a0f0a272ce0a6f95` | Pass 5 Release `buster-ld` (`8ac4c1b7`) |
| `bin/buster-ldc-cur` | `f5d35dac4ccaf7148a729a0da920140a4ffc74ad8f972f39de4ab99b3ae661fc` | Pass 5 Release `buster-ldc` (`8ac4c1b7`) |
| `bin/buster-ld-main` | `4bb4a98da874a4526b02b2fdce97518ebcd79cb12f2a3d9e7258fb918f3671f3` | Base `main` (`10c7d0ac`) Release `buster-ld` |
| `bin/buster-ldc-main` | `aff6b130b3b2afc4e31d9663d4f10b512c7d56b1b874809e71c7702e94a3267c` | Base `main` (`10c7d0ac`) Release `buster-ldc` |
| `bin/compiler-base` | `efdd769ead1edfa17d22ca33c3596d027240e2708417225fa306276d7daef3cb` | Oracle `compiler` at base `main` (`10c7d0ac`) |

## 10-Workload Incremental Benchmark Results (`results/summary.md`, median ms)

All `#4610` `mt` latency targets passed (`ALL_MT_TARGETS_MET`), and all 10 `1t` workloads `>= 0.15 ms` improved cleanly over `main` (0 regressions).

### Default lanes (`mt`)

| Input | main warm0 | cur warm0 | main touch1 | cur touch1 | touch1 x | main exact | cur exact | exact x | main grow | cur grow | grow x | bald exact | bald grow |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| hello, PIE | 0.066 | 0.050 | 0.049 | 0.050 | 0.98x | 0.058 | 0.055 | 1.05x | 0.089 | 0.063 | 1.42x | 3.271 | 2.031 |
| hello, static | 0.052 | 0.047 | 0.045 | 0.045 | 1.00x | 0.065 | 0.060 | 1.07x | 0.073 | 0.064 | 1.15x | 3.622 | 2.127 |
| SQLite `-O2` | 0.059 | 0.049 | 0.071 | 0.054 | 1.32x | 0.154 | 0.088 | 1.76x | 0.154 | 0.096 | 1.60x | 3.832 | 4.108 |
| SQLite `-O2 -g` | 0.055 | 0.051 | 0.094 | 0.066 | 1.43x | 0.217 | 0.098 | 2.22x | 0.268 | 0.114 | 2.34x | 3.794 | 15.37 |
| RAD Debugger unit, `-O0 -g` | 0.067 | 0.056 | 0.534 | 0.114 | 4.70x | 2.209 | 0.460 | 4.80x | 1.886 | 0.553 | 3.41x | 11.86 | 22.18 |
| 512 C objects `-O2` | 0.173 | 0.164 | 0.180 | 0.163 | 1.10x | 0.484 | 0.181 | 2.67x | 0.494 | 0.190 | 2.60x | 4.803 | 16.17 |
| 512 C objects `-O2 -g` | 0.178 | 0.155 | 0.180 | 0.157 | 1.15x | 0.597 | 0.182 | 3.29x | 0.566 | 0.209 | 2.71x | 7.892 | 26.63 |
| buster's 45 objects, static `-g` | 0.127 | 0.087 | 1.211 | 0.185 | 6.55x | 2.857 | 0.510 | 5.60x | 2.759 | 0.537 | 5.14x | 8.822 | 85.02 |
| 128 C++ objects `-O2` | 0.101 | 0.082 | 0.116 | 0.094 | 1.24x | 0.255 | 0.138 | 1.84x | 0.264 | 0.171 | 1.54x | 6.103 | 15.58 |
| 128 C++ objects `-O2 -g` | 0.093 | 0.081 | 0.384 | 0.135 | 2.84x | 0.958 | 0.330 | 2.90x | 1.122 | 0.436 | 2.57x | 7.161 | 17.30 |
| **Geomean vs main** | | | | | **1.74x** | | | **2.37x** | | | **2.23x** | | |

### One lane, CPU 2 (`1t`)

| Input | main warm0 | cur warm0 | main touch1 | cur touch1 | touch1 x | main exact | cur exact | exact x | main grow | cur grow | grow x | bald exact | bald grow |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| hello, PIE | 0.067 | 0.068 | 0.069 | 0.070 | 0.99x | 0.101 | 0.086 | 1.18x | 0.083 | 0.083 | 1.01x | 1.173 | 1.720 |
| hello, static | 0.063 | 0.066 | 0.063 | 0.065 | 0.97x | 0.088 | 0.094 | 0.94x | 0.098 | 0.090 | 1.08x | 1.065 | 1.954 |
| SQLite `-O2` | 0.068 | 0.067 | 0.093 | 0.092 | 1.00x | 0.178 | 0.123 | 1.45x | 0.171 | 0.127 | 1.34x | 1.248 | 3.690 |
| SQLite `-O2 -g` | 0.079 | 0.073 | 0.115 | 0.105 | 1.09x | 0.209 | 0.142 | 1.48x | 0.223 | 0.200 | 1.11x | 1.377 | 6.103 |
| RAD Debugger unit, `-O0 -g` | 0.075 | 0.077 | 0.532 | 0.349 | 1.52x | 2.204 | 1.264 | 1.74x | 1.957 | 1.216 | 1.61x | 11.05 | 14.53 |
| 512 C objects `-O2` | 0.324 | 0.301 | 0.333 | 0.314 | 1.06x | 0.617 | 0.379 | 1.63x | 0.610 | 0.352 | 1.73x | 1.861 | 57.64 |
| 512 C objects `-O2 -g` | 0.317 | 0.300 | 0.340 | 0.321 | 1.06x | 0.705 | 0.353 | 2.00x | 0.705 | 0.369 | 1.91x | 6.381 | 48.22 |
| buster's 45 objects, static `-g` | 0.105 | 0.102 | 1.092 | 0.547 | 2.00x | 2.914 | 1.238 | 2.35x | 2.754 | 1.289 | 2.14x | 7.414 | 157.5 |
| 128 C++ objects `-O2` | 0.132 | 0.125 | 0.170 | 0.164 | 1.03x | 0.312 | 0.214 | 1.46x | 0.331 | 0.251 | 1.32x | 1.634 | 10.22 |
| 128 C++ objects `-O2 -g` | 0.133 | 0.129 | 0.388 | 0.331 | 1.17x | 1.217 | 0.800 | 1.52x | 1.195 | 0.864 | 1.38x | 4.095 | 16.19 |
| **Geomean vs main** | | | | | **1.16x** | | | **1.53x** | | | **1.42x** | | |

## `warm0` Client-vs-Server Split (`results/warm0_split.txt`)

Compares end-to-end `buster-ldc-cur` wall time (process spawn + client + IPC + server) vs sending the exact pre-encoded `BLD6` `DaemonWireRequest` directly over an `AF_UNIX` socket in Python without spawning `buster-ldc` per iteration (`5` warmups, `25` rounds).

| Workload | Mode | argc | wire B | `ldc` e2e med (us) | e2e min (us) | `AF_UNIX` srv med (us) | srv min (us) | implied client spawn+exec (us) | srv share |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `synth_o` | `mt` | 543 | 37222 | 149.0 | 144.4 | 69.1 | 68.3 | 79.9 | 46.4% |
| `synth_o` | `1t` | 545 | 37240 | 303.8 | 301.0 | 200.1 | 198.9 | 103.7 | 65.9% |
| `synthcpp_g` | `mt` | 157 | 10299 | 75.1 | 72.6 | 25.9 | 25.6 | 49.1 | 34.6% |
| `synthcpp_g` | `1t` | 159 | 10317 | 128.7 | 124.9 | 60.9 | 60.6 | 67.9 | 47.3% |
| `buster_self` | `mt` | 74 | 8200 | 66.9 | 63.6 | 19.1 | 18.7 | 47.8 | 28.5% |
| `buster_self` | `1t` | 76 | 8218 | 106.0 | 104.1 | 40.5 | 40.2 | 65.4 | 38.2% |

## Verification & Qualification Summary

| Check | Result | Receipt |
| --- | --- | --- |
| Daemon regression suite (`verify-daemon-4610.py`) | `DAEMON_VERIFY_ALL_PASS` (C/C++ PIE O2/O2g, 5-step chain, 3-obj edit, >2500 fixups split, edge cases, 10/10 corpus `edit1-exact` SHA-256 + `edit1-grow` DWARF/readelf, clean `--stop`) | `logs/verify-daemon.log` |
| 9-step multi-edit overlay chain (`overlay_chain_4610.py`) | `OVERLAY_CHAIN_ALL_PASS` across `raddbg`, `buster_self`, `synthcpp_g` (`readelf -WS` + `llvm-dwarfdump --verify` exact parity on all 9 steps; `seed`/`touch1`/`exact1` bit-identical to cold `compiler-base`; `touch_overlay == grow1`; `back_to_orig` differs vs `seed` only in 16B `.note.gnu.build-id` and 32B shrunk `.text` tail `0xcc` vs `0x00`) | `logs/overlay-chain.log` |
| Release build + call-graph check | Zero warnings on `buster_ld.c`; `check-call-graph` `0` disallowed cycles (`49` TUs, `58,327` functions, `384,712` calls, `9` allowed, `0` split variables) | `logs/check-call-graph.log` |
| Self-syntax checks (`-fsyntax-only -Wall -Werror`) | `SELF_SYNTAX_PASS` on `main.c` (`parse` + compile) and `buster_ld.c` | `logs/self-syntax.log` |
| Release compiler test suites | `RELEASE_TESTS_PASS`: `test-call-graph`, `test-lanes`, `test-link`, `test-executable`, `test-foreign --cross-check`, `test-foreign-corpus` (`364` checks, `0` failures) | `logs/release-tests.log` |
| Cold byte-identity & stopped-daemon fallback | `COLD_IDENTITY_PASS: 40/40` (`10` workloads × `{1t, mt}` × `{compiler, buster-ld}` vs `compiler-base`) + `[PASS] buster-ldc stopped-daemon fallback (sock+env)` | `logs/cold40.log` |
| `BUSTER_SANITIZER=address` (ASan+UBSan+LSan) | `[address] SANITIZER_DAEMON_CLEAN (0 errors, 0 leaks, 0 races)` + `ASAN_TESTS_PASS` (`test-link`, `test-executable`, `test-foreign --cross-check`) | `logs/asan-daemon.log`, `logs/asan-tests.log`, `logs/san-address/*` |
| `BUSTER_SANITIZER=thread` (TSan) | `[thread] SANITIZER_DAEMON_CLEAN (0 errors, 0 leaks, 0 races)` + `TSAN_TESTS_PASS` (`test-link`, `test-executable`, `test-foreign --cross-check`) | `logs/tsan-daemon.log`, `logs/tsan-tests.log`, `logs/san-thread/*` |

## Reproduction

```sh
./build.sh --config Release
python3 scripts/verify-daemon-4610.py --bld bin/buster-ld-cur --ldc bin/buster-ldc-cur --compiler-base bin/compiler-base
python3 scripts/overlay_chain_4610.py
python3 scripts/bench-daemon-4610.py --bld bin/buster-ld-cur --ldc bin/buster-ldc-cur --compiler-base bin/compiler-base --results-dir results/cur --skip-bald
python3 scripts/summarize-daemon-4610.py --main-dir results/main --cur-dir results/cur
python3 scripts/warm0_split_4610.py
python3 scripts/cold40_4610.py
```
