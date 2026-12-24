# Wavefront #6333: First-seen preamble bucketing on unordered large CLI batches (2026-12-24)

Measurement record for [buster14a/buster#6333](https://github.com/buster14a/buster/issues/6333) (`Part of #4961`), comparing `buster-wf-cc` on the AMD Ryzen 7 9700X (`benchpress`, Clang 23.1.4, `BUSTER_HOST_ARCH=znver5`):

- **Base:** `717997137ea6c88bceb99ffbf23259fa02e4e02c` (`Merge pull request #6337`)
- **Head:** tree `a341909c81d37a09d95e7ee468a274e64fb5929d` (`7499f5184` in the benchpress build worktree; 3 commits: `#6333` first-seen preamble bucketing + `SYS_getcwd` MSan fix + `asm_dirty_count` warm-reset fix)
- **Sweep identity:** `b00cf08a8006ad1c` (`sweep/manifest`, raw 64-cell samples archived via `ARCHIVED.tsv`)

## 1. 8-pad `wf_bench --sweep` across all 8 corpora (`buster-wf-cc`)

`buster-wf-cc`, head `7499f5184` over its base `717997137` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `b00cf08a8006ad1c`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| musl1336 | 0.9894 | 0.9883 | 0.9866 | 0.9849 | 0.9856 | 0.9843 | 0.9878 | 0.9864 | **0.9867** | 0.9894 | 1.0032 | 1.03% |
| lua33 | 0.9985 | 1.0042 | 1.0010 | 1.0012 | 1.0031 | 0.9994 | 1.0021 | 0.9972 | **1.0009** | 1.0042 | 1.0004 | 0.81% |
| ctest220 | 0.9998 | 1.0020 | 1.0034 | 1.0034 | 1.0010 | 1.0001 | 0.9985 | 1.0013 | **1.0012** | 1.0034 | 1.0044 | 0.96% |
| sqlite3 | 1.0063 | 1.0008 | 1.0005 | 1.0011 | 0.9991 | 0.9973 | 1.0027 | 0.9998 | **1.0010** | 1.0063 | 0.9994 | 0.82% |
| shell | 0.9986 | 1.0020 | 1.0043 | 0.9988 | 0.9980 | 1.0003 | 1.0042 | 0.9978 | **1.0005** | 1.0043 | 1.0007 | 0.66% |
| raddbg | 1.0014 | 1.0016 | 1.0011 | 1.0012 | 0.9994 | 1.0006 | 1.0016 | 1.0008 | **1.0010** | 1.0016 | 0.9998 | 0.33% |
| radbin | 0.9978 | 1.0002 | 1.0002 | 1.0018 | 1.0022 | 1.0002 | 1.0004 | 1.0003 | **1.0004** | 1.0022 | 1.0008 | 0.66% |
| lnk | 0.9963 | 0.9995 | 1.0005 | 1.0003 | 0.9992 | 1.0016 | 1.0000 | 1.0031 | **1.0001** | 1.0031 | 1.0000 | 0.85% |

Within the 1% gate: the slowest placement reads `1.0063` (zero retests triggered). `musl1336` improves on all 8 placements (`0.9843`–`0.9894`, mean `0.9867` / `-1.33%` wall time); all 7 non-bucketing controls (`lua33`, `ctest220`, `sqlite3`, `shell`, `raddbg`, `radbin`, `lnk`) average `1.0001`–`1.0012`.

## 2. `musl1336` 4-PMC `perf stat` (CPU 2, `p528`, `-r 5`, non-multiplexed)

| counter | base (`7179971`) | head (`a341909c`) | delta | % |
| --- | ---: | ---: | ---: | ---: |
| `cycles:u` | 113,874,387 | 112,179,967 | -1,694,420 | -1.49% |
| `cycles:k` | 27,892,940 | 27,557,342 | -335,598 | -1.20% |
| `instructions:u` | 283,696,871 | 279,487,728 | -4,209,143 | -1.48% |
| `branches:u` | 42,325,877 | 41,506,236 | -819,641 | -1.94% |
| `branch-misses:u` | 1,041,183 | 1,036,640 | -4,543 | -0.44% |
| `L1-dcache-load-misses:u` | 7,044,021 | 6,243,895 | -800,126 | -11.36% |
| `ic_cache_fill_l2:u` | 6,728,726 | 6,668,024 | -60,702 | -0.90% |
| `ic_cache_fill_sys:u` | 631,881 | 621,032 | -10,849 | -1.72% |
| `op_cache_miss:u` | 23,493,334 | 22,970,868 | -522,466 | -2.22% |
| `minor-faults` | 724 | 708 | -16 | -2.21% |
| `dTLB-load-misses:u` | 4,080 | 3,416 | -664 | -16.27% |
| `iTLB-load-misses:u` | 316 | 317 | +1 | +0.32% |

## 3. Preamble pool stats & output parity (`musl1336`)

- **Base `--preamble-stats`:** `restored=1091 sticky=410 captured=204 refused=2 first_sight=530 no_block=8 full=0 stale=0 far_source=0 breaker_trips=0 entries=1460 store=14017056 bytes`
- **Head `--preamble-stats`:** `restored=1102 sticky=641 captured=207 refused=2 first_sight=530 no_block=8 full=0 stale=0 far_source=0 breaker_trips=0 entries=1460 store=14128768 bytes` (`+231` sticky hits, `+11` restored, `+3` captured)
- **SHA-256 byte-parity vs base:**
  - `.o`: `1,336/1,336` identical (`0` diffs)
  - `-MD` (`.o` + `.d`): `2,672/2,672` identical (`0` diffs)
  - `-MMD` (`.o` + `.d`): `2,672/2,672` identical (`0` diffs)

## 4. `wf_cc.o` section sizes (`base` vs `head`, Clang 23.1.4 `znver5`)

| section | base | head | delta |
| --- | ---: | ---: | ---: |
| `.text.wf_hot_be` | `0x2a6e` | `0x2a6e` | `+0 B` |
| `.text.wf_hot_enc` | `0x0c6d` | `0x0c6d` | `+0 B` |
| `.text.wf_hot_fe` | `0x53e6` | `0x53e6` | `+0 B` |
| `.text.wf_warm_be` | `0x672b` | `0x672b` | `+0 B` |
| `.text.wf_warm_fe` | `0x3bbf2` | `0x3bbf2` | `+0 B` |
| `.text.wf_cold` | `0x52a4` | `0x52a4` | `+0 B` |
| `.text.wf_cold_tail` | `0x2248` | `0x2248` | `+0 B` |
| `.text` | `0x1637f` | `0x163af` | `+48 B` |
| `.text.unlikely.` | `0x9526c` | `0x953d4` | `+360 B` |
| `.text.wf_cold_end` | `0x1500` | `0x251a` | `+4,122 B` |

## 5. Verification gates (9700X, Clang 23.1.4, `--arch vector`)

- `dco audit`: 3 signed, 0 missing
- `wf_gates --except opt,san,cxx --arch vector`: ALL PASS (`52.93s`)
- `wf_gates --only tsan --arch vector`: ALL PASS (`10.62s`)
- `wf_gates --only msan --arch vector`: ALL PASS (`24.20s`, including `musl 1,336u` and `wf_fx_preamble_bucket` under MSan+origins)
- `wf_gates --only build,san --arch vector`: ALL PASS (`40.20s`)

## Files

- `sweep/manifest`, `sweep/machine`, `sweep/table.md`, `sweep/run.log`: full 8-pad sweep manifest, machine identity, formatted table, and per-cell log.
- `ARCHIVED.tsv`: archived `sweep/raw.tar.xz` (all 64 `.raw` sample files) with retrieval commands.
- `pmc_parity_sections.txt`: section-size `readelf -SW` output, `musl1336` parity & `--preamble-stats`, 4-PMC `perf stat` logs, and gate summaries.
