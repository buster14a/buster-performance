# Wavefront Opt-10.3 Rebased Qualification Record (#5525 / PR #6357)

- **Host:** AMD Ryzen 7 9700X 8-Core Processor (`benchpress`, exclusive lock `exclusive.sh`, zero multiplexing `mux=0`)
- **Toolchain:** CI Clang 23.1.4 (`7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`), `BUSTER_HOST_ARCH=znver5`
- **Base (`origin/main`):** `f0a7898c818f6d8e0ecb25c2f5bd0b76321e3175`
- **Timed Compiler Head:** `897b416174262c2a52a0c4c12faf2e9c8baba417`
- **Final PR #6357 Head:** `70e0a1356c62aa4282172d1de69342f706fcf92e` (diff vs `897b41617` touches only `tools/wavefront/wf_opt_enc_test.c` and `tests/wavefront/opt_exec/inline_sizes.c`; `buster-wf-opt` `p0` binary is bit-for-bit identical: `sha256 = b1514e32232638b1ffb36cb8cfc4d067a5df35decc2151f1df1c629d73fc8cf7`)
- **Prior B4 Bake-Off Record (`Opt-10.2`):** [`wavefront-opt10-b4-bakeoff-5525-2026-12-24`](../wavefront-opt10-b4-bakeoff-5525-2026-12-24/)

## 1. Compiler Throughput (`wf_bench --sweep`, 1% Gate)

`buster-wf-opt -O2`, head `897b41617` (bit-for-bit identical to `70e0a1356`) over base `f0a7898c8` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, receipt `fef9ff0ac1d29ea9`): after-itself medians in the order `main, head, head, main`, 4 fresh copies a build, 25 rounds (`raw/*.raw`, `manifest`, `machine`).

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0060 | 1.0045 | 1.0059 | 1.0052 | 1.0079 (first 1.0104) | 1.0082 | 1.0047 | 1.0025 | **1.0056** | 1.0082 | 1.0005 | 1.21% |
| shell | 1.0081 | 1.0090 | 1.0058 | 1.0040 | 1.0064 | 1.0088 | 1.0011 | 1.0057 | **1.0061** | 1.0090 | 1.0000 | 0.57% |

Automatic double-copy retest:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| sqlite3 at p2112 | 1.0079 | 0.9984 | 0.45% |

**Verdict:** Within the 1% gate — slowest placement reads **1.0090**.

### Cold `p0` Zen 5 Hardware Counters (`cold_p0_counters.tsv`, `mux=0`)

| corpus | arm | cycles:u | insns:u | branches:u | branch-misses:u | cycles:k | page-faults | wall_ms |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `shell.c` | base (`f0a7898c8`) | 56,161,414 | 123,013,882 | 17,841,746 | 724,523 | 6,833,247 | 519 | 15.888 |
| `shell.c` | head (`897b41617`/`70e0a1356`) | 56,696,872 (+0.95%) | 123,557,281 (+0.44%) | 17,910,197 (+0.38%) | 731,391 (+6,868) | 6,819,516 (-0.20%) | 520 (+1) | 15.997 |
| `sqlite3.c` | base (`f0a7898c8`) | 199,484,776 | 406,885,563 | 57,614,529 | 2,762,826 | 12,311,330 | 1,001 | 43.511 |
| `sqlite3.c` | head (`897b41617`/`70e0a1356`) | 200,923,935 (+0.72%) | 408,678,046 (+0.44%) | 57,837,394 (+0.39%) | 2,787,897 (+25,071) | 12,255,290 (-0.46%) | 1,003 (+2) | 43.775 |

## 2. `-O0` Identity vs. `-O2` Object Bytes and Program Outputs

- **`-O0` (`buster-wf-cc` / `wf_cc.o`):** Byte-for-byte identical between `f0a7898c8` and `70e0a1356` (`o0_identity.txt`; `wf_cc.o` SHA-256 `5d8b112aba38ce80091bb53d92d6a19e7fd7853189e25af01adcce20fa2a7903`, `+0 B`, and all 8 `buster-wf-cc` placement binaries identical).
- **`-O2` object `.text` bytes (`object_sizes.tsv`):** Differ intentionally because K-Enc inserts Zen 5 canonical multi-byte NOP loop alignment and raises `.text` `sh_addralign` to 64 where 64B anti-line-split alignment applies:

| unit | base `.text` (B) | head `.text` (B) | delta (B) | delta (%) | `.o` bytes equal | program output equal |
| --- | ---: | ---: | ---: | ---: | :---: | :---: |
| `sqlite3.o` | 947,749 | 952,501 | +4,752 | +0.501% | No | **MATCH** (`bench.sql`, SQLite0/14) |
| `shell.o` | 258,107 | 259,163 | +1,056 | +0.409% | No | **MATCH** |
| `lua/lvm.o` | 36,504 | 36,536 | +32 | +0.088% | No | **MATCH** (`sieve.lua` + 5 scripts x 3 link orders) |
| `lua` (33u total) | 227,923 | 229,185 | +1,262 | +0.554% | No | **MATCH** |
| `loop6228.o` | 204 | 204 | +0 | +0.000% | No (`sh_addralign=64`) | **MATCH** (`hot_sum`) |

## 3. Paired 8-Placement Runtime A/B (`p0..p3696`, Symmetric ABBA, `mux=0`)

Script: [`opt10_3_runtime_mp_ab.sh`](opt10_3_runtime_mp_ab.sh). Every program compiled with `buster-wf-opt -O2` (`base` `f0a7898c8` vs `head` `897b41617`/`70e0a1356`), linked at 8 placements (`0, 528, 1056, 1584, 2112, 2640, 3168, 3696` B), verified byte-equal stdout before timing, and measured with `<= 3` PMU events per pass (`cycles:u,instructions:u,branch-misses:u`, `mux=0`).

| workload | rounds/arm/pad | mean | geomean | median | min | max | raw TSV |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| SQLite 3 (`bench.sql`) | 6 (3x2 ABBA) | **0.9717** (-2.83%) | 0.9714 | 0.9693 | 0.9414 | 1.0217 | [`sqlite3_mp.tsv`](sqlite3_mp.tsv) |
| `#6228` tight loop (`hot_sum`) | 8 (4x2 ABBA) | **0.9979** (-0.21%) | 0.9979 | 0.9978 | 0.9960 | 1.0000 | [`loop6228_mp.tsv`](loop6228_mp.tsv) |
| Lua 5.4.8 (`sieve.lua`) | 6 (3x2 ABBA) | **1.0258** (+2.58%) | 1.0257 | 1.0273 | 1.0055 | 1.0454 | [`lua_mp.tsv`](lua_mp.tsv) |

- **SQLite 3:** Improves on 7 of 8 placements (`0.9414`–`0.9854`), mean **-2.83%** cycles.
- **`#6228` (`hot_sum`):** Eliminates the 64B cache-line-split penalty on all 4 split placements (`p528, p1056, p2640, p3168`: `165.72M–165.77M -> 165.10M` cycles, `0.9960–0.9963`) with zero regression on aligned placements (`1.0000`).
- **Lua 5.4.8 (`sieve.lua`):** Instructions retired match within `+0.0007%` (`756.350M -> 756.355M`), and `lua/lvm.o` grows by only `+32 B`. Setting `.text` `sh_addralign = 64` pins `luaV_execute` (`0x1f50`) to `addr % 64 == 0x10` across all 8 link placements (`0x433790..0x434610`, `123.2M–124.5M` cycles), whereas `base`'s 16B-aligned `lvm.o` cycles across all four `mod 64` offsets (`118.8M` at `0x00` vs `123.4M` at `0x30`).

## 4. Combined `wf_gates` Verification on 9700X (`70e0a1356`)

All 15 suites ran under `exclusive.sh` on `benchpress` against pinned `wavefront-inputs` (`gates/*.log`):

| hold | suites | result | wall time | log |
| --- | --- | :---: | ---: | --- |
| 1 | `build`, `opt` (incl. `wf_opt_enc_test` scalar/vector/silicon/nested-aln/ported-wide/ISA gates, `wf_opt_b2_test --exec` 39,242 fns / 3.13M inputs, `#6125` masked memory, `#6202` const) | **PASS** | 22.68s | [`wf_gates_opt.log`](gates/wf_gates_opt.log) |
| 2 | `build`, `cxx`, `calls`, `equiv` (`wf_equiv`), `number` (`#6274` 3,668 objects) | **PASS** | 94.69s | [`wf_gates_calls_equiv_number_cxx.log`](gates/wf_gates_calls_equiv_number_cxx.log) |
| 3 | `build`, `san` (ASan+UBSan+LSan across `wf_opt_enc_test_san`, `buster-wf-opt-san` `#6396` small-tables + `#6142` arena reuse, `wf_opt_b1/b2/corpus/test_san`, SQLite14, Lua33, RAD, musl, c-testsuite, value fixtures) | **PASS** | 65.81s | [`wf_gates_san.log`](gates/wf_gates_san.log) |
| 4 | `build`, `self`, `tile`, `ctest` (220/220 `-O1/-O2/-O3`), `sqlite`, `lua` (33u x 3 orders x 5 scripts), `musl` (1,336/1,336), `rad` (5/5 + 8/8), `skip`, `objcheck` (1,832 units / 16,653 verified fns) | **PASS** | 63.39s | [`wf_gates_corpora.log`](gates/wf_gates_corpora.log) |
