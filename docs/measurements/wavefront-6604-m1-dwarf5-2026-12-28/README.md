# Wavefront M1 (`#6604`, Part of `#6180`) — Lossless DWARF 5 `-g1` on Ryzen 7 9700X

Raw 9700X measurement evidence for M1 of [buster#6180](https://github.com/buster14a/buster/issues/6180)
([buster#6604](https://github.com/buster14a/buster/issues/6604)): two-copy `buster-cc` (plain + renamed
`-DBUSTER_WF_DBG=1` copy with shared `extern WfStaticFront wf_cc_front`), fused token positions and `#line`
header relocation, shared `-g` option parsing and `-fdebug-prefix-map`, lossless DWARF 5 `-g1` emission
(`.debug_abbrev`, `.debug_info`, `.debug_line`, `.debug_rnglists`, `.debug_aranges`), Zen 5 Passes 1–5
optimizations, small-unit batches (`lua33`, `musl1336`), and full Zen 5 `wf_gates`.

- **Host:** Ryzen 7 9700X (`benchpress`, exclusive lock `exclusive.sh`, `cpu2`, staged LLVM 23.1.4).
- **Base commit:** `ec705ec45` (`buster14a/buster` `main`).
- **Measured commit:** `a95870dd1` (linearized with 0-byte `src/` diff onto `ec705ec45` as `4e62fbefe` on branch `agy/6604-m1-g1`).
- **Approved M1 `-g1` budget on cold single-threaded `sqlite3.c`:** upper 95% CI **`<= 1.1000` existing** and
  **`<= 1.1100` new** on both wall time and whole-core cycles (`wf_bench --pair --copies 8 --reps 15 --core-cycles`),
  with 0-byte plain hot/warm machine-code drift.

## Cold single-threaded `sqlite3.c` `-g1` vs plain (Pass 5 merged, `a95870dd1` / `4e62fbefe`)

| Output state | Metric | Plain mean | `-g1` mean | Copy-gmean 95% CI | Round-trim 95% CI | A/A `ctrl` 95% CI | Budget | Verdict |
| --- | --- | ---: | ---: | --- | --- | --- | --- | --- |
| `existing` | Wall time | `9.189 ms` (`1.035 GB/s`) | `10.023 ms` (`0.948 GB/s`) | **`1.0908 [1.0888, 1.0928]`** | `1.0907 [1.0903, 1.0912]` | `1.0011 [0.9992, 1.0029]` | `<= 1.1000` | **PASS (-0.72%)** |
| `existing` | Whole-core cycles | `50.952M` | `55.580M` | **`1.0908 [1.0888, 1.0928]`** | `1.0906 [1.0901, 1.0912]` | `1.0011 [0.9992, 1.0030]` | `<= 1.1000` | **PASS (-0.72%)** |
| `new` | Wall time | `9.320 ms` (`1.020 GB/s`) | `10.247 ms` (`0.928 GB/s`) | **`1.0994 [1.0947, 1.1042]`** | `1.0995 [1.0991, 1.0999]` | `1.0035 [1.0019, 1.0050]` | `<= 1.1100` | **PASS (-0.58%)** |
| `new` | Whole-core cycles | `51.678M` | `56.815M` | **`1.0994 [1.0947, 1.1042]`** | `1.0994 [1.0990, 1.0998]` | `1.0034 [1.0019, 1.0049]` | `<= 1.1100` | **PASS (-0.58%)** |

- **Output & relocations (`sqlite3.o`):** `1,588,112 B` plain -> `1,855,944 B` `-g1` (`+267,832 B`, `+16.9%`),
  **7 DWARF relocations** total (4 `.rela.debug_info`, 1 `.rela.debug_line`, 2 `.rela.debug_aranges`; vs Clang's 14,740).
- **On-host Zen 5 vs `v3` byte-identity (`sqlite3.o -g1`):** PASS, SHA-256 `744dc0037e1f8b420b478362ddff16451228b9ee41bcdcba71dab8fb382adc9e`.
- **Plain Zen 5 hot/warm sections vs `origin/main` (`ec705ec45`):** 0-byte diff across all five sections
  (`.text.wf_hot_fe` 21,928 B, `.text.wf_hot_be` 5,807 B, `.text.wf_hot_enc` 3,308 B,
  `.text.wf_warm_fe` 276,711 B, `.text.wf_warm_be` 19,369 B).

## Zen 5 optimization progression (Pre-opt -> Pass 5)

| Stage | Existing wall / cycles (copy-gmean 95% CI) | New wall / cycles (copy-gmean 95% CI) | `perf stat -r 10` deltas (`cycles:u` / `cycles:k` / `insns:u` / `bmiss:u` / `faults` / `L1I`) |
| --- | --- | --- | --- |
| Pre-opt | `1.2060` (`+10.22M` cyc) | `1.2101 [1.2085, 1.2118]` (`+10.58M` cyc) | `bmiss +118.6K`, `faults +217` |
| Pass 1 | `1.1204 [1.1190, 1.1218]` | `1.1240 [1.1228, 1.1252]` | `u +4.81M` / `k +0.80M` / `insns +11.33M` / `bmiss +22.1K` / `faults +53` / `L1I +11.1K` |
| Pass 2 (`e6cb92c3b`) | `1.1070 [1.1053, 1.1087]` / `1.1069 [1.1052, 1.1086]` | `1.1126 [1.1115, 1.1137]` / `1.1127 [1.1116, 1.1137]` | `u +4.38M` / `k +0.67M` / `insns +12.21M` / `bmiss +25.7K` / `faults +130` / `L1I +37.7K` |
| Pass 3 (`3b298a8b2`) | `1.1122 [1.1095, 1.1149]` / `1.1121 [1.1094, 1.1148]` | `1.1196 [1.1158, 1.1234]` / `1.1197 [1.1159, 1.1235]` | `u +4.67M` / `k +0.53M` / `insns +11.96M` / `bmiss +42.5K` / `faults +125` / `L1I +70.2K` |
| Pass 4 (`62a82dd75`) | `1.1155 [1.1135, 1.1175]` / `1.1156 [1.1136, 1.1176]` | `1.1271 [1.1251, 1.1291]` / `1.1270 [1.1250, 1.1290]` | `u +4.41M` / `k +1.16M` / `insns +11.23M` / `bmiss +27.5K` / `faults +175` / `L1I +76.3K` |
| **Pass 5 (`a95870dd1`)** | **`1.0908 [1.0888, 1.0928]`** / **`1.0908 [1.0888, 1.0928]`** | **`1.0994 [1.0947, 1.1042]`** / **`1.0994 [1.0947, 1.1042]`** | **`u +3.45M` / `k +0.53M` / `insns +10.79M` / `bmiss +8.2K` / `faults +92` / `L1I +44.7K`** |

Key Pass 5 wins (guided by `prof4.log` 9700X `perf record`):
1. **1-THP (2 MiB) slab layout + 128 KiB L2 rolling `nl_win` + 4.5 KiB L1D `nl_cache`:** eliminated Pass 4's
   2.69 MiB DRAM-streaming newline arrays and second THP, cutting `-83` page faults and `-0.63M` kernel cycles.
2. **Branch-free AVX-512 `wf_dbg_record_flush`:** `vpermt2d` deinterleave, `vpcompressd` jump/tail stores,
   16-lane exclusive prefix sum + 6 dummy-slot-safe stores for `ml0` labels, cutting `-19.3K` branch misses and
   `-0.96M` user cycles (`wf_dbg_record_flush` down to 315 instructions / 20 jumps).
3. **Branch-free Rule 3 in `wf_dbg_mark_jump_targets`.**

## Small-unit batches (`lua33` 33u and `musl1336` 1,336u)

| Batch | Plain wall / cycles | `-g1` wall / cycles | Copy-gmean 95% CI (wall / cycles) | Page faults (plain -> `-g1`) | Total `.o` bytes (plain -> `-g1`) | Checks |
| --- | --- | --- | --- | --- | --- | --- |
| `lua33` (33u, 702 KiB) | `7.601 ms` / `42.145M` | `14.761 ms` / `81.854M` | `1.9420 [1.9391, 1.9448]` / `1.9422 [1.9394, 1.9450]` | `314 -> 382` (`+68`) | `601,080 -> 714,376 B` (`+113,296 B`, `+18.8%`) | Zen 5 vs `v3` `0` diffs, `llvm-dwarfdump --verify` PASS |
| `musl1336` (1,336u, 1.44 MiB) | `28.058 ms` / `155.394M` | `74.670 ms` / `413.871M` | `2.6612 [2.6499, 2.6726]` / `2.6633 [2.6520, 2.6748]` | `787 -> 799` (`+12`) | `3,389,400 -> 5,536,424 B` (`+2,147,024 B`, `+63.3%`) | `cycles:k` `32.1M -> 26.3M` |

Note on batch ratios: per `docs/wavefront-debug-info.md`, `-g` disables batch header replay (`wf_hdr_replay_on`)
and preamble snapshots (`preamble_pool`) until M4 ("Header reuse in batches and `--wf-pipe`, which `-g` turns
off until then"). Local `callgrind` profiling on 100 musl units confirms 0 `debug.c` functions appear in the top
26 (all `<0.59%` of instructions); >63% of instructions are front-end header re-parsing (`wf_lex_tile_core`,
`wf_try_eval_if_flat`, `wf_warp_inactive_if`, `wf_intern_batch_t1s_4w_mac`, `wf_handle_directive`, etc.), and
page faults increase by only `+12` across all 1,336 units (`0.009` faults/unit).

## Zen 5 `wf_gates` on `benchpress` (`a95870dd1`)

- **`zen5_gates1.log`** (`self,tile,ctest,sqlite,lua,skip`): **ALL PASS (`58.30 s`)**, including M1 DWARF 5
  debug fixtures (`positions`, `#line A/B`, deferred flushes, inline calls, options/prefix maps, edge/IO,
  GNU ld/lld/buster-ld + `--gc-sections`, planted faults).
- **`zen5_gates2.log`** (`objcheck,musl,rad,libraries`): **ALL PASS (`34.98 s`)**, including all **1,869**
  corpus units `-g1` `llvm-dwarfdump --verify`, `readelf`, and `strip-debug` byte-identity vs plain.

## Plain-compile 9700X sweep policy

Per `buster14a/buster@6b230be54` (`docs/commands/wavefront-timing.md`), the plain-compile 9700X `wf_bench --sweep`
runs once after PR review clears the code and is added before queueing.

## Files

- `sqlite3_g1_existing.{txt,raw}`, `sqlite3_g1_new.{txt,raw}`, `perf_stat.txt`, `p5_hold.log`: final Pass 5 merged 9700X runs.
- `pre_opt_*`, `pass1_*`, `pass2_*`, `pass3_*`, `pass4_*`, `prof4.log`: optimization progression and Pass 4 `perf record`.
- `lua33_g1.{txt,raw}`, `musl1336_g1.{txt,raw}`, `batches_perf_stat.txt`, `batches.log`: small-unit batch runs.
- `zen5_gates1.log`, `zen5_gates2.log`: full Zen 5 `wf_gates` logs.
- `run_*.sh`: exact benchmark and gate scripts run under `exclusive.sh`.
- `sha256sums.txt`: SHA-256 digests of all files in this record.
