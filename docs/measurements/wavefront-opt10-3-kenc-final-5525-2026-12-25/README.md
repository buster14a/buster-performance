# Wavefront Opt-10.3 (`#5525`, PR `#6357`) Final Matched 9700X Record (`6a3d00c0e` over `5480b8614`)

- **Date:** 2026-12-25 (UTC)
- **Host:** AMD Ryzen 7 9700X 8-Core Processor (`benchpress`, under `exclusive.sh` per short hold)
- **Toolchain:** Official CI Clang 23.1.4 (`tools/ci/hosted-tools.lock`)
- **Base (`origin/main`):** `5480b8614b6e872365b69e4d6c0e8654755aaff5`
- **Head (`antigravity/5525-b4-encoder`):** `6a3d00c0ea92d87a17471b224be6755d46d5f56c`
- **Prior records:**
  - Opt-10.2 bake-off B4 (`f3f925c63`): `docs/measurements/wavefront-opt10-b4-bakeoff-5525-2026-12-24/`
  - First rebased Opt-10.3 pass (`bb5603246`, `121d73a6` over `f0a7898c`): `docs/measurements/wavefront-opt10-3-kenc-rebased-5525-2026-12-25/`

## 1. Matched `wf_bench --sweep` (`buster-wf-opt -O2`, receipt `b1111fa2bc4cfec5`)

`buster-wf-opt -O2`, head `6a3d00c0e` over base `5480b8614` on AMD Ryzen 7 9700X (`wf_bench --sweep`, `b1111fa2bc4cfec5`): after-itself medians in order `main, head, head, main`, 4 fresh copies per build, 25 rounds, 8 placements (`p0..p3696`; `check-placements: PASS`, 8/8 symbols with 8 distinct `addr & 0xfff`, min distinct `addr & 0x3f = 4`).

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| `sqlite3` | 1.0045 | 1.0091 | 1.0036 | 1.0058 | 1.0078 | 1.0087 | 1.0032 | 1.0048 | **1.0059** | 1.0091 | 0.9998 | 0.62% |
| `shell` | 1.0038 | 1.0058 | 1.0053 | 1.0054 | 1.0058 | 1.0064 | 1.0044 | 1.0021 | **1.0049** | 1.0064 | 1.0015 | 1.16% |

Verdict: **Within the 1% gate** (slowest placement `1.0091`).

`-O0` `wf_cc.o` invariance: SHA-256 `1d0dcb770c171ddec8007e5bc086e96665b682f20daf89422f3c63f797d3742c` byte-for-byte identical between `5480b8614` and `6a3d00c0e` (`+0 B`).

## 2. Paired 8-Placement Generated-Program Runtime A/B (`p0..p3696`, ABBA, `mux=0`)

Using the prebuilt `p0` `buster-wf-opt` binaries from sweep `b1111fa2bc4cfec5` (`base` = `5480b8614`, `head` = `6a3d00c0e`):

- **Output equivalence:** `PROGRAM_OUTPUT_SQLITE=MATCH`, `PROGRAM_OUTPUT_LUA_SIEVE=MATCH`, `PROGRAM_OUTPUT_LOOP6228=MATCH`
- **Object `.text` delta:** `sqlite3.o` 947,749 -> 952,501 B (`+4,752 B`, `+0.501%`), `shell.o` 258,107 -> 259,163 B (`+1,056 B`, `+0.409%`), `lua_33u_total` 227,923 -> 229,185 B (`+1,262 B`, `+0.554%`), `lua/lvm.o` 36,504 -> 36,536 B (`+32 B`, `+0.088%`), `loop6228.o` 204 -> 204 B (`+0 B`).

### SQLite 3 (`-O2`, 8 placements, 3x2 ABBA = 6 runs/arm/pad, `mux=0`)
**Mean: `0.9646` (-3.54%)**, geomean `0.9645`, median `0.9708`, range `0.9358..0.9873` (faster on 8/8 placements).

| pad | `base` sym | `head` sym | `base` cycles | `head` cycles | ratio | `base` bmiss | `head` bmiss |
| --- | --- | --- | ---: | ---: | ---: | ---: | ---: |
| `p0` | `0x4436b0` | `0x443b10` | 152,007,072 | 147,522,827 | **0.9705** | 420,211 | 412,883 |
| `p528` | `0x4438c0` | `0x443d50` | 155,154,855 | 147,584,777 | **0.9512** | 489,696 | 411,848 |
| `p1056` | `0x443ad0` | `0x443f50` | 152,918,767 | 148,503,587 | **0.9711** | 401,432 | 409,700 |
| `p1584` | `0x443ce0` | `0x444150` | 153,152,524 | 149,220,454 | **0.9743** | 490,402 | 410,842 |
| `p2112` | `0x443ef0` | `0x444350` | 152,277,870 | 148,778,702 | **0.9770** | 421,348 | 408,892 |
| `p2640` | `0x444100` | `0x444590` | 156,470,651 | 148,582,682 | **0.9496** | 478,388 | 407,640 |
| `p3168` | `0x444310` | `0x444790` | 152,735,162 | 150,800,660 | **0.9873** | 413,008 | 416,000 |
| `p3696` | `0x444520` | `0x444990` | 158,317,629 | 148,159,765 | **0.9358** | 427,478 | 421,852 |

### `#6228` tight loop (`-O2`, 8 placements, 4x2 ABBA = 8 runs/arm/pad, `mux=0`)
**Mean: `0.9979` (-0.21%)**, geomean `0.9979`, median `0.9978`, range `0.9960..1.0000` (all 8 placements stabilized at 165.10M cycles; eliminates the 64B split-line penalty on `p528/p1056/p2640/p3168`).

### Lua 5.4.8 (`-O2`, 33u, 8 placements, 3x2 ABBA = 6 runs/arm/pad, `mux=0`)
**Mean: `1.0293` (+2.93%)**, geomean `1.0291`, median `1.0342`, range `1.0046..1.0465` (`lvm.o` `sh_addralign=64` pins `luaV_execute` to `addr % 64 == 0x10` across all 8 placements).

## 3. Cold `p0` Compile-Time Zen 5 Hardware Counters (`mux=0`)

| corpus | arm | `cycles_u` | `insns_u` | `branches_u` | `bmiss_u` | `cycles_k` | `page_faults` | `wall_ms` |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3.c` | `base` | 199,583,474 | 406,885,380 | 57,614,483 | 2,759,580 | 12,392,055 | 1,001 | 43.640 |
| `sqlite3.c` | `head` | 200,782,386 | 408,677,864 | 57,837,348 | 2,788,072 | 12,427,194 | 1,003 | 43.810 |
| `shell.c` | `base` | 56,487,846 | 123,013,882 | 17,841,746 | 724,924 | 6,840,554 | 518 | 16.053 |
| `shell.c` | `head` | 56,488,447 | 123,557,280 | 17,910,196 | 731,285 | 6,753,912 | 520 | 16.012 |

## 4. Full 9700X `wf_gates` + Combined `#6407` v3 & `#6453` Audits

- **All 15 `wf_gates` suites on 9700X (`6a3d00c0e`):** `build`, `opt`, `calls`, `equiv` (slot 21), `number` (1,834 units / 3,668 objects), `cxx`, `san` (including `#6330` arena reuse and `#6441` forced-small-table sanitizer build slot 22), `self`, `tile`, `ctest`, `sqlite`, `lua`, `musl`, `rad`, `skip`, `objcheck` — **ALL PASS** (`wf_gates_summary.txt`, `holds_master.log`).
- **Combined `#6407` (`7c6ee6b8`) x86-64-v3 audit:**
  - `wf_host_isa_test --repo`: **PASS** (`246 ops, 246 header ops, 72 source files audited, 4,081,233 checks, mode=v3-guard-aes-audit-only`).
  - `BUSTER_HOST_ARCH=v3` (`-march=x86-64-v3 -maes`, `-Wall -Wextra -Werror`) builds of `buster-wf-cc`, `buster-wf-opt`, `wf_opt_enc_test`, `wf_opt_b2_test`, and `wf_gates`: **ALL PASS**.
  - Live execution of v3 `wf_opt_enc_test --self-test` on a non-VBMI Intel Xeon host: **PASS** (`reads` encoded 23,713 B, `silicon` encoded 214 B, AVX-512 silicon execution cleanly skipped via `__builtin_cpu_supports`, `nested-aln` executed live on baseline x86-64).
- **Combined `#6453` (`48c6c4c4`) audit:** auto-merges cleanly with zero conflicts in `wf_gates_equiv.c` retaining all 4 equivalence parts (`--self-test`, `known.tsv`, `pair`, `layer`) with `wf_build_wait(cfg, 21u)`, and compiles cleanly with CI Clang 23.1.4.
