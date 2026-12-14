# link-foreign Wave 6 measurements (#4273)

- **Date:** 2026-12-08
- **Host:** Ryzen 7 9700X (`benchpress`), Linux `6.18.50-2-lts` x86-64; every build, test suite, benchmark, and sanitizer run gated per individual hold under `~/buster-fast-bench/exclusive.sh` with `sleep 1` between holds.
- **Base revision:** `8731bf63bb7a6d43cbe2727106a468a644eccd00` (`compiler-base`)
- **Wave 6 branch:** `antigravity/linker-redesign-wave6` (stacked on Wave 5 `8b556d49f34161113a18a574be6c8e245beacb53`)
- **Architecture:** Persistent `AF_UNIX` daemon (`buster-ld --daemon` / `--stop` / `--ping` / `--socket`), `-nostdlib -ffreestanding` 9.3 KB thin client (`buster-ldc`), 4-tier incremental relink engine (Tier 1 `warm0` stat hit, Tier 2 `touch1` byte-equal check, Tier 3 `edit1-exact` bit-identical ELF/Build-ID/DWARF patching & `edit1-grow --incremental` padded slot patching with `.eh_frame_hdr`/DWARF relocation, Tier 4 full link capture fallback), refcounted private-buffer `DaemonFileCache`, and persistent `LaneSession`.

## Headline Results

Geomean speedups across all 10 workloads via `buster-ldc` (`ms` wall clock, median of timed rounds):

| Mode | Scenario | Geomean speedup vs fastest cold peer | Geomean speedup vs `bald --incremental` | Range (`buster-ldc`) | Peak speedup vs fastest cold peer |
| --- | --- | ---: | ---: | --- | --- |
| Default lanes (`mt`) | `warm0` (no changes) | **144.9x** | — | `0.050 – 0.182 ms` | **919x** (`synthcpp_g`: `0.096 ms` vs `wild 88.19 ms`) |
| Default lanes (`mt`) | `touch1` (timestamp bump) | **65.4x** | — | `0.047 – 1.233 ms` | **233x** (`synthcpp_g`: `0.378 ms` vs `wild 88.19 ms`) |
| Default lanes (`mt`) | `edit1-exact` (bit-identical code edit) | **30.5x** | **13.6x** | `0.064 – 3.057 ms` | **77.8x** (`synth_g`), **76.8x** (`synthcpp_g`) |
| Default lanes (`mt`) | `edit1-grow --incremental` (+16 B `.text` growth) | **27.6x** | **26.4x** | `0.074 – 3.187 ms` | **78.2x** (`synth_g`), **73.7x** (`synthcpp_g`) |
| One lane, CPU 2 (`1t`) | `warm0` (no changes) | **179.0x** | — | `0.065 – 0.325 ms` | **1905x** (`synthcpp_g`: `0.140 ms` vs `bald 266.7 ms`) |
| One lane, CPU 2 (`1t`) | `touch1` (timestamp bump) | **94.1x** | — | `0.066 – 1.233 ms` | **649x** (`synthcpp_g`: `0.411 ms` vs `bald 266.7 ms`) |
| One lane, CPU 2 (`1t`) | `edit1-exact` (bit-identical code edit) | **43.5x** | **5.4x** | `0.087 – 2.985 ms` | **192.0x** (`synthcpp_g`), **177.7x** (`synth_g`) |
| One lane, CPU 2 (`1t`) | `edit1-grow --incremental` (+16 B `.text` growth) | **39.1x** | **23.1x** | `0.084 – 5.891 ms` | **185.1x** (`synthcpp_g`), **169.3x** (`synth_g`) |

## Binaries & Tool Versions

- `compiler-wave6`:
  - `SHA-256`: `ad68a4fc4d78261330f55112edcada2f2d3c561790e3c49b80a0e8e3e245c07a`
  - `size`: `text 84,760,112`, `data 41,076`, `bss 228,628,117` (`dec 313,429,305`, `214M` on disk w/ `-g`)
- `buster-ld-wave6`:
  - `SHA-256`: `c6fde6cd532b901d328176060d620679c25f789b8e9ffbb62f73578cfa171aad` (updated with private `malloc` + `read()` `DaemonFileCache` buffers and chunked `daemon_files_byte_equal` so in-place `O_TRUNC` writes cannot alias clean `MAP_PRIVATE` page cache pages)
  - `size`: `text 1,691,255`, `data 360,932`, `bss 4,257,572` (`dec 6,309,759`, `4.1M`)
- `buster-ldc-wave6`:
  - `SHA-256`: `aff6b130b3b2afc4e31d9663d4f10b512c7d56b1b874809e71c7702e94a3267c`
  - `size`: `text 3,227`, `data 0`, `bss 0` (`dec 3,227`, `9.3K` static `-nostdlib -ffreestanding` binary)
- **Peer versions (`benchpress`):**
  - `bald`: `LLD 23.1.1 compatible (bald-1.0.1)` (`~/buster-fast-bench/linkers-claude/bin/bald`)
  - `wild`: `Wild 0.10.0 non-git-build` (`/usr/bin/wild`)
  - `mold`: `mold 3.0.0 (8de38c35a2df16a25f7ff87ac3ad07156a925beb)` (`/usr/bin/mold`)
  - `ld.lld`: `LLD 23.1.1` (`/usr/bin/ld.lld`)
  - `clang` / `llvm-dwarfdump`: `23.1.1`

## 10-Workload Daemon Benchmark vs Peers (wall ms)

Cold peer (`bald`, `wild`, `mold`, `lld`) medians come from Wave 5 (`results/wave5-own/*.tsv`). Cold `buster-ld` medians come from Wave 6 (`results/wave6-cold/*.tsv`). Daemon runs (`results/wave6-daemon/`) alternate `orig.o <-> edit_exact.o` (`edit1-exact`, round 0 verified SHA-256 identical to cold `compiler-base`) and `orig.o <-> edit_grow.o` (`+16` NOP bytes via `mutate_obj.py --grow 16` with `--incremental`, round 0 verified via `readelf -WS` and `llvm-dwarfdump --verify`). `bald --incremental` ran with `--incremental --cache=<tmp>/bald.cache`.

### Default lanes (`mt`)

| Input | fastest cold peer | bald --inc exact | bald --inc grow | cold buster-ld | ldc seed | ldc warm0 | ldc touch1 | ldc edit1-exact | ldc edit1-grow | cold/exact | cold/grow | bald_inc/exact | bald_inc/grow |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| hello, PIE | wild 2.726 | 3.271 | 2.031 | 0.925 | 0.425 | 0.057 | 0.052 | 0.064 | 0.083 | 42.4x | 32.8x | 50.8x | 24.4x |
| hello, static | wild 4.164 | 3.622 | 2.127 | 1.909 | 1.366 | 0.050 | 0.047 | 0.068 | 0.074 | 61.0x | 56.2x | 53.1x | 28.7x |
| SQLite `-O2` | wild 3.756 | 3.832 | 4.108 | 1.547 | 1.088 | 0.055 | 0.083 | 0.154 | 0.152 | 24.4x | 24.8x | 24.9x | 27.1x |
| SQLite `-O2 -g` | wild 4.770 | 3.794 | 15.37 | 2.217 | 1.545 | 0.052 | 0.097 | 0.215 | 0.272 | 22.2x | 17.5x | 17.7x | 56.6x |
| RAD Debugger unit, `-O0 -g` | wild 6.824 | 11.86 | 22.18 | 2.657 | 1.776 | 0.065 | 0.538 | 2.128 | 2.393 | 3.2x | 2.9x | 5.6x | 9.3x |
| 512 C objects `-O2` | wild 25.76 | 4.803 | 16.17 | 24.20 | 30.72 | 0.182 | 0.550 | 0.561 | 0.724 | 45.9x | 35.6x | 8.6x | 22.3x |
| 512 C objects `-O2 -g` | wild 43.88 | 7.892 | 26.63 | 36.20 | 47.47 | 0.178 | 0.201 | 0.564 | 0.561 | 77.8x | 78.2x | 14.0x | 47.5x |
| buster's 45 objects, static `-g` | bald 48.99 | 8.822 | 85.02 | 29.35 | 40.29 | 0.171 | 1.233 | 3.057 | 3.187 | 16.0x | 15.4x | 2.9x | 26.7x |
| 128 C++ objects `-O2` | bald 14.05 | 6.103 | 15.58 | 15.27 | 13.98 | 0.082 | 0.121 | 0.399 | 0.390 | 35.2x | 36.0x | 15.3x | 40.0x |
| 128 C++ objects `-O2 -g` | wild 88.19 | 7.161 | 17.30 | 69.37 | 68.55 | 0.096 | 0.378 | 1.148 | 1.197 | 76.8x | 73.7x | 6.2x | 14.5x |
| **Geomean speedup (all 10)** | | | | | | **144.9x** (warm0) | **65.4x** (touch1) | | | **30.5x** | **27.6x** | **13.6x** | **26.4x** |

#### Default lanes (`mt`) — Client Overhead (`buster-ldc` vs `buster-ld --socket`)

| Input | ldc warm0 | sock warm0 | ldc touch1 | sock touch1 | ldc exact | sock exact |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| hello, PIE | 0.057 | 0.116 | 0.052 | 0.106 | 0.064 | 0.125 |
| hello, static | 0.050 | 0.105 | 0.047 | 0.102 | 0.068 | 0.120 |
| SQLite `-O2` | 0.055 | 0.125 | 0.083 | 0.132 | 0.154 | 0.215 |
| SQLite `-O2 -g` | 0.052 | 0.174 | 0.097 | 0.156 | 0.215 | 0.356 |
| RAD Debugger unit, `-O0 -g` | 0.065 | 0.107 | 0.538 | 1.168 | 2.128 | 2.337 |
| 512 C objects `-O2` | 0.182 | 0.350 | 0.550 | 0.238 | 0.561 | 0.563 |
| 512 C objects `-O2 -g` | 0.178 | 0.273 | 0.201 | 0.219 | 0.564 | 0.615 |
| buster's 45 objects, static `-g` | 0.171 | 0.122 | 1.233 | 1.277 | 3.057 | 3.352 |
| 128 C++ objects `-O2` | 0.082 | 0.137 | 0.121 | 0.168 | 0.399 | 0.456 |
| 128 C++ objects `-O2 -g` | 0.096 | 0.138 | 0.378 | 0.430 | 1.148 | 1.492 |

### One lane, CPU 2 (`1t`)

| Input | fastest cold peer | bald --inc exact | bald --inc grow | cold buster-ld | ldc seed | ldc warm0 | ldc touch1 | ldc edit1-exact | ldc edit1-grow | cold/exact | cold/grow | bald_inc/exact | bald_inc/grow |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| hello, PIE | wild 1.701 | 1.173 | 1.720 | 0.436 | 0.359 | 0.069 | 0.070 | 0.087 | 0.084 | 19.4x | 20.4x | 13.4x | 20.6x |
| hello, static | wild 4.636 | 1.065 | 1.954 | 1.277 | 1.361 | 0.065 | 0.066 | 0.092 | 0.100 | 50.3x | 46.2x | 11.6x | 19.5x |
| SQLite `-O2` | wild 3.592 | 1.248 | 3.690 | 1.049 | 1.089 | 0.068 | 0.093 | 0.180 | 0.179 | 20.0x | 20.1x | 6.9x | 20.6x |
| SQLite `-O2 -g` | bald 5.297 | 1.377 | 6.103 | 1.761 | 2.313 | 0.068 | 0.113 | 0.208 | 0.221 | 25.5x | 23.9x | 6.6x | 27.6x |
| RAD Debugger unit, `-O0 -g` | bald 7.797 | 11.05 | 14.53 | 2.361 | 2.570 | 0.077 | 0.587 | 2.237 | 5.891 | 3.5x | 1.3x | 4.9x | 2.5x |
| 512 C objects `-O2` | bald 87.01 | 1.861 | 57.64 | 52.39 | 66.35 | 0.325 | 0.335 | 0.648 | 0.654 | 134.3x | 133.0x | 2.9x | 88.1x |
| 512 C objects `-O2 -g` | bald 126.8 | 6.381 | 48.22 | 82.15 | 98.31 | 0.315 | 0.339 | 0.713 | 0.749 | 177.7x | 169.3x | 8.9x | 64.4x |
| buster's 45 objects, static `-g` | bald 103.7 | 7.414 | 157.5 | 58.87 | 68.07 | 0.142 | 1.233 | 2.985 | 2.793 | 34.7x | 37.1x | 2.5x | 56.4x |
| 128 C++ objects `-O2` | bald 42.89 | 1.634 | 10.22 | 37.87 | 36.08 | 0.138 | 0.175 | 0.484 | 0.475 | 88.6x | 90.4x | 3.4x | 21.5x |
| 128 C++ objects `-O2 -g` | bald 266.7 | 4.095 | 16.19 | 192.1 | 177.0 | 0.140 | 0.411 | 1.389 | 1.441 | 192.0x | 185.1x | 2.9x | 11.2x |
| **Geomean speedup (all 10)** | | | | | | **179.0x** (warm0) | **94.1x** (touch1) | | | **43.5x** | **39.1x** | **5.4x** | **23.1x** |

#### One lane, CPU 2 (`1t`) — Client Overhead (`buster-ldc` vs `buster-ld --socket`)

| Input | ldc warm0 | sock warm0 | ldc touch1 | sock touch1 | ldc exact | sock exact |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| hello, PIE | 0.069 | 0.140 | 0.070 | 0.147 | 0.087 | 0.161 |
| hello, static | 0.065 | 0.142 | 0.066 | 0.144 | 0.092 | 0.170 |
| SQLite `-O2` | 0.068 | 0.144 | 0.093 | 0.168 | 0.180 | 0.255 |
| SQLite `-O2 -g` | 0.068 | 0.143 | 0.113 | 0.190 | 0.208 | 0.283 |
| RAD Debugger unit, `-O0 -g` | 0.077 | 0.274 | 0.587 | 3.432 | 2.237 | 7.844 |
| 512 C objects `-O2` | 0.325 | 0.370 | 0.335 | 0.384 | 0.648 | 0.700 |
| 512 C objects `-O2 -g` | 0.315 | 0.376 | 0.339 | 0.387 | 0.713 | 0.808 |
| buster's 45 objects, static `-g` | 0.142 | 0.164 | 1.233 | 1.333 | 2.985 | 3.006 |
| 128 C++ objects `-O2` | 0.138 | 0.276 | 0.175 | 0.252 | 0.484 | 0.539 |
| 128 C++ objects `-O2 -g` | 0.140 | 0.204 | 0.411 | 0.512 | 1.389 | 1.397 |

## Cold Wave 6 vs Wave 5 Regression Check (`results/wave6-cold/summary.txt`)

Side-by-side median wall ms (`wave5`, `buster_ld5`, `wave6`, `buster_ld`); medium and large workloads (`52.39 vs 52.36`, `82.15 vs 81.96`, `58.87 vs 59.58`, `37.87 vs 37.87`, `192.1 vs 191.0` in `1t`; `-1.9%` to `+1.5%` on `synth_o`/`synth_g`/`buster_self`/`synthcpp_o`/`synthcpp_g` in `mt`) show zero cold regression (`<= 2%`), with sub-ms `hello_pie` showing ~20–55 us process-spawn variance.

## Correctness & Sanitizer Receipts

- **Call graph & syntax (`compiler` + `buster_ld`):** `check-call-graph` 0 disallowed cycles (`47` TUs, `53,196` functions, `348,169` calls); `-fsyntax-only -Wall -Werror` exited 0 on both `main.c` and `buster_ld.c`.
- **10/10 Release test suites (`results/wave6-tests.log`):** `test-link`, `test-executable`, `test-object-writer --cross-check`, `test-import --cross-check`, `test-bind --cross-check`, `test-lanes`, `test-dynamic --cross-check`, `test-static --cross-check`, `test-foreign --cross-check`, `test-foreign-corpus` (`364 checks, 0 failures`) all exited 0.
- **40/40 Cold byte identity (`results/wave6-identity.log`):** `ALL_IDENTICAL (40/40)` across all 10 workloads × `{1t, mt}` × `{compiler-wave6, buster-ld-wave6}` vs `compiler-base`, plus `FALLBACK_IDENTICAL` (`81eb12a3...`) when invoking `buster-ldc` without a running daemon (sibling `execve` fallback to `buster-ld`).
- **Functional & 10/10 corpus daemon verification (`results/wave6-daemon-verify.log`):** `DAEMON_VERIFY_ALL_PASS`:
  - Synthetic C PIE (`-O2` and `-O2 -g`): `seed`, `warm0`, `touch1`, `edit1-exact` all 100% SHA-256 bit-identical to cold `compiler-base`, executed cleanly with updated output, and passed `llvm-dwarfdump --verify`.
  - Synthetic C++ PIE (`-O2 -g`) with virtual methods/vtables: `seed` and `edit1-exact` 100% SHA-256 bit-identical, executed cleanly, passed `llvm-dwarfdump --verify`.
  - `edit1-grow --incremental`: same-line (`0.606 ms`) and multi-line `-g` (`0.622 ms`, shifting subsequent functions called across `.o` files and growing `.debug_line`) both executed cleanly and passed `readelf -WS` and `llvm-dwarfdump --verify`.
  - Edge cases: deleted-output recovery, structural fallback + warm recovery, `@response` edit & `-o` retarget, and clean `--stop` (socket unlinked, exit 0).
  - 10/10 corpus `edit1-exact` byte-identity (`hello_pie` `0.244ms`, `hello_static` `0.338ms`, `sqlite_o` `0.604ms`, `sqlite_g` `0.790ms`, `raddbg` `2.856ms`, `synth_o` `1.438ms`, `synth_g` `1.427ms`, `buster_self` `3.931ms`, `synthcpp_o` `0.963ms`, `synthcpp_g` `1.898ms`): 100% SHA-256 bit-identical to cold `compiler-base`.
  - DWARF `--verify` under `edit1-grow`: exited 0 on `sqlite_g`, `raddbg`, `synth_g`, `buster_self`; on `synthcpp_g`, matched the exact pre-existing GCC 13 libstdc++ COMDAT zero-tombstone baseline counts shared identically by cold `ld.lld`, `compiler-base`, and `buster-ld` (`766578` / `87823` / `1202841`) with 0 new errors.
- **Sanitizers (`results/wave6-sanitize/`):**
  - `BUSTER_SANITIZER=address` (ASan+UBSan+LSan) and `BUSTER_SANITIZER=thread` (TSan) builds (`compiler`, `buster-ld`, `buster-ldc` w/ `BUSTER_LD_CLIENT_LIBC=1`) both exited 0.
  - Both sanitizers passed `test-link`, `test-executable`, `test-foreign --cross-check`, cold `synth_g.mt` (`226610e1268c6d2352058ac4b2787388f48f7e2ffff4d276b5d0ae46dfa140e4`), and the full 8-lane daemon lifecycle (`--daemon --lanes 8` -> `seed` -> `warm0` -> `touch1` -> `edit1-exact` -> `edit1-grow --incremental` -> fallback -> `@rsp` -> `sqlite_g` -> `--stop`) with **0 errors, 0 memory leaks, and 0 data races**.
