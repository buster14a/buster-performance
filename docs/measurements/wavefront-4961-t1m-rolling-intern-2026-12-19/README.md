# Wavefront `#4961`: Register-resident rolling T1M (`9..24 B`) identifier interning — 9700X A/B receipts (2026-12-19)

Paired cold-process (`wf_bench --pair`) and 4-PMC hardware-counter receipts for replacing the scratch-buffered T1M (`9..24 B`) identifier interning loop in `src/buster/compiler/c_wavefront_intern.c` with a register-resident rolling depth-16 pipeline (`wf_intern_batch_t1_2w`), a shrunk small-batch-guarded macro path (`wf_intern_batch_t1_2w_mac`), and cold miss key reconstruction (`wf_intern_resolve_t1_mask_cold`).

Tracked under [buster14a/buster#4961](https://github.com/buster14a/buster/issues/4961).

## Provenance

- **Base Buster revision:** `31b8fbbbb` (`origin/main`)
- **Head change:** `t1m_rolling_intern.diff` (single file: `src/buster/compiler/c_wavefront_intern.c`, `+401 / -291` lines)
- **Host:** `benchpress` — AMD Ryzen 7 9700X 8-Core Processor, Linux `6.18.50-2-lts` x86_64
- **Pinning & hygiene:** `cpu2` (`scaling_governor=performance`), SMT sibling `cpu10` offline (`online=0`), all builds/benchmarks/counters/gates executed under `~/buster-fast-bench/exclusive.sh`
- **Toolchain:** pinned Clang `23.1.4` (`7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`), `-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror`
- **Code placements:** `WF_PAD_BYTES = 0, 1040, 2096` via `tools/wavefront/wf_pad.c` linked before `wf_cc.o` (verified in `meta/sections.txt` and `meta/sha256_bins.txt`)

## ELF layout & symbol deltas (`wf_cc.o` / static `buster-wf-cc`)

| Section / Metric | Base (`31b8fbbbb`) | Head | Delta |
| --- | ---: | ---: | ---: |
| Static `buster-wf-cc` binary size (`p0/p1040/p2096`) | `2,063,432 B` | `2,063,432 B` | `+0 B` |
| `.text.wf_hot_fe` (`4096`-aligned, `<= 32 KiB` L1I) | `18,970 B` | `20,122 B` | `+1,152 B` |
| `.text.wf_warm_fe` | `236,453 B` | `236,405 B` | `-48 B` |
| `.text.wf_cold` | `13,621 B` | `13,621 B` | `+0 B` |
| `.text.wf_hot_be` | `10,455 B` | `10,455 B` | `+0 B` |
| `.text.wf_warm_be` | `27,795 B` | `27,795 B` | `+0 B` |
| `.text.wf_hot_enc` | `3,509 B` | `3,509 B` | `+0 B` |
| `wf_intern_batch_t1_2w` (`.text.wf_hot_fe`, `0x4be4c0`) | `1,236 B` | `2,410 B` | `+1,174 B` |
| `wf_intern_batch_t1_2w_mac` (`.text.wf_warm_fe`, `0x49ab90`) | `1,417 B` | `1,131 B` | `-286 B` |
| `wf_intern_resolve_t1_mask_cold` (`.text.wf_warm_fe`) | `1,815 B` | `2,062 B` | `+247 B` |
| `nm -u wf_cc.o` unexpected glibc symbols (`wf_cc_glibc.allow`) | `0` (`15` allowed) | `0` (`15` allowed) | `+0` |

## Bottom-up Zen 5 hardware counters

### 1. Stage isolation (`buster-wf --perf-stages 2`, `100.0%` running share)

| Corpus (`tokens`) | Metric | Base (`INTERN`) | Head (`INTERN`) | Delta (`INTERN`) | Base (`uninstr_ref`) | Head (`uninstr_ref`) | Delta (`uninstr_ref`) |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `raddbg_main.c` (`2,883,547`) | Cycles | `20.775 M` | `19.394 M` | **`-1.381 M` (`-6.65%`)** | `154.190 M` | `152.195 M` | `-1.995 M` |
| `raddbg_main.c` | Instructions | `66.501 M` | `63.459 M` | **`-3.042 M`** (`-1.05 /tok`) | `495.830 M` | `492.788 M` | `-3.042 M` |
| `raddbg_main.c` | IPC | `3.20` | `3.27` | `+0.07` | `3.22` | `3.24` | `+0.02` |
| `raddbg_main.c` | Branches / Misses | `5.078 M` / `143.09 K` | `4.337 M` / `123.10 K` | **`-741 K` / `-19.99 K`** | `72.536 M` / `1,240.9 K` | `71.794 M` / `1,222.3 K` | `-742 K` / `-18.6 K` |
| `raddbg_main.c` | L1D loads / misses | `28.109 M` / `904.31 K` | `25.533 M` / `830.87 K` | **`-2.576 M` / `-73.44 K`** | — | — | — |
| `raddbg_main.c` | L1I misses / RetOps | `77.71 K` / `66.287 M` | `66.63 K` / `63.386 M` | **`-11.08 K` / `-2.901 M`** | — | — | — |
| `raddbg_main.c` | `FE_NOOP` / `BE_STAL` | `33.082 M` / `44.577 M` | `31.011 M` / `42.248 M` | **`-2.071 M` / `-2.329 M`** | — | — | — |
| `sqlite3.c` (`671,739`) | Cycles | `3.728 M` | `3.556 M` | **`-0.172 M` (`-4.61%`)** | `44.272 M` | `43.637 M` | `-0.635 M` |
| `sqlite3.c` | Instructions | `10.406 M` | `10.254 M` | `-0.152 M` | `100.313 M` | `100.161 M` | `-0.152 M` |
| `sqlite3.c` | IPC / Bmiss | `2.79` / `34.49 K` | `2.88` / `28.70 K` | `+0.09` / `-5.79 K` | `2.27` / `647.0 K` | `2.30` / `636.9 K` | `+0.03` / `-10.1 K` |
| `sqlite3.c` | L1D loads / misses / L1I misses | `4.937 M` / `153.53 K` / `22.80 K` | `4.709 M` / `149.48 K` / `20.62 K` | `-228 K` / `-4.05 K` / `-2.18 K` | — | — | — |

### 2. Cold fresh-process `perf stat -j -r 9` across all 7 corpora (`p0`, 4-PMC zero multiplexing, `min_running = 100.0%`)

| Corpus | `cycles:u` Base | `cycles:u` Head | `Δ cycles:u` | `Δ insns:u` | `Δ branches:u` | `Δ bmiss:u` | `Δ L1D loads` | `Δ L1D misses` | `Δ L1I misses` | `Δ OC miss` | `Δ FE_NOOP` | `Δ BE_STAL` |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `raddbg` | `157.493 M` | `156.405 M` | **`-1.088 M`** | `-3.103 M` | `-682.4 K` | `-11.7 K` | `-2.92 M` | `-20.5 K` | `-42.1 K` | `+247.0 K` | `+0.37 M` | `-6.94 M` |
| `radbin` | `41.069 M` | `41.484 M` | `+0.415 M` | `-0.077 M` | `-79.6 K` | `-4.2 K` | `-0.25 M` | `-13.5 K` | `-18.8 K` | `+108.2 K` | `+0.07 M` | `+0.63 M` |
| `lnk` | `54.562 M` | `54.651 M` | `+0.090 M` | `-0.106 M` | `-101.4 K` | `-4.6 K` | `-0.34 M` | `-10.6 K` | `-23.2 K` | `+127.6 K` | `+0.01 M` | `+1.03 M` |
| `sqlite3` | `43.865 M` | `43.767 M` | **`-0.098 M`** | `-0.151 M` | `-57.6 K` | `-1.7 K` | `-0.20 M` | `-9.8 K` | `-15.1 K` | `+25.7 K` | `-0.71 M` | `+0.33 M` |
| `shell` | `15.197 M` | `15.197 M` | `-0.001 M` | `-0.008 M` | `-12.9 K` | `-0.4 K` | `-0.02 M` | `-1.8 K` | `-10.6 K` | `+7.2 K` | `-0.57 M` | `+0.29 M` |
| `lua` (33u) | `38.871 M` | `38.616 M` | **`-0.255 M`** | `-0.056 M` | `-2.0 K` | `-3.4 K` | `-0.08 M` | `-1.3 K` | `-36.0 K` | `+20.6 K` | `-1.34 M` | `+0.01 M` |
| `musl` (1,336u) | `108.270 M` | `107.849 M` | **`-0.421 M`** | `-0.224 M` | `-3.9 K` | `+0.5 K` | `-0.15 M` | `+13.7 K` | `-215.5 K` | `+28.1 K` | `-4.16 M` | `+0.31 M` |

Every single corpus reduces retired instructions, branches, L1D loads, and L1I misses.

## 3-placement paired cold-process timings (`wf_bench --pair --repeat 2`, `cpu2`)

All raw sample tables live in `bench_pair/<corpus>_p<pad>.raw.tsv` and machine-parsed summaries in `summary_bench_pair.tsv`.

| Corpus | `n` | `p0` Base / Head (`self` / `other`) | `p1040` Base / Head (`self` / `other`) | `p2096` Base / Head (`self` / `other`) | 3-pad mean (`self` / `other`) |
| --- | ---: | --- | --- | --- | --- |
| `raddbg_main.c` | 15 | `33.618 / 33.365 ms` (**`0.9925`** / **`0.9907`**) | `33.622 / 33.282 ms` (**`0.9899`** / **`0.9900`**) | `33.583 / 33.369 ms` (**`0.9936`** / **`0.9940`**) | **`-0.80%`** / **`-0.84%`** (3/3 win) |
| `sqlite3.c` | 21 | `8.540 / 8.529 ms` (**`0.9987`** / **`0.9994`**) | `8.541 / 8.532 ms` (**`0.9990`** / **`0.9984`**) | `8.561 / 8.554 ms` (**`0.9992`** / **`0.9990`**) | **`-0.10%`** / **`-0.11%`** (3/3 win) |
| `musl` (1,336u) | 15 | `24.053 / 23.922 ms` (**`0.9946`** / **`0.9949`**) | `23.911 / 23.921 ms` (`1.0004` / `1.0012`) | `23.919 / 23.939 ms` (`1.0008` / **`0.9999`**) | **`-0.14%`** / **`-0.13%`** |
| `shell.c` | 21 | `3.147 / 3.145 ms` (**`0.9994`** / **`0.9998`**) | `3.142 / 3.147 ms` (`1.0013` / `1.0033`) | `3.160 / 3.161 ms` (`1.0002` / `1.0027`) | `+0.03%` / `+0.19%` (`+1 µs`) |
| `lua` (33u) | 21 | `7.655 / 7.640 ms` (**`0.9980`** / **`0.9973`**) | `7.632 / 7.664 ms` (`1.0042` / `1.0025`) | `7.666 / 7.673 ms` (`1.0008` / `1.0003`) | `+0.10%` / `0.00%` |
| `lnk.c` | 21 | `11.574 / 11.571 ms` (**`0.9997`** / `1.0001`) | `11.561 / 11.565 ms` (`1.0004` / **`0.9992`**) | `11.565 / 11.613 ms` (`1.0042` / `1.0030`) | `+0.14%` / `+0.08%` |
| `radbin_main.c` | 21 | `9.024 / 9.034 ms` (`1.0012` / `1.0008`) | `9.024 / 9.031 ms` (`1.0008` / `1.0005`) | `9.029 / 9.069 ms` (`1.0044` / `1.0043`) | `+0.21%` / `+0.19%` |

## Correctness & static verification

- **Bit-identical `.o` parity (`meta/parity_1374.tsv`):** `1,374 / 1,374` identical objects across `raddbg` (`7,493,488 B`), `lnk` (`1,578,808 B`), `sqlite3` (`1,412,560 B`), `radbin` (`1,045,144 B`), `shell` (`570,896 B`), `lua` (`33` units, `526,424 B`), and `musl` (`1,336` units, `3,199,240 B`).
- **Wavefront gates (`wf_gates.log`):** `9 / 9` PASS (`build` 9.85s, `self` 3.05s, `tile` 0.19s, `ctest` 220/220 0.35s, `sqlite` sys0+cli14 1.29s, `lua` 33u×3×5 0.49s, `musl` 1,336u+run 0.10s, `rad` 5/5+8/8 4.35s, `san` ASan+UBSan+LSan+label check 1.26s).
- **Local static checks:** `single_return` (`0` violations), `style` (`0` failures), `check-call-graph` (`0` new cycles), `nm -u wf_cc.o` (`15` allowed, `0` unexpected), `clang --analyze` (`0` warnings on `wf_cc.c` and `wf_driver.c`).

## Design notes & rejected Zen 5 ablations (pre-rebase exploration)

1. **Direct ID extraction from the loaded `vset` (`vpermq`/`vextracti128`):** Lost `+0.37 M` to `+1.10 M` `INTERN` cycles on Zen 5 due to single-port `FP2` saturation. Folded `vpternlogq(mem)` + `2× kunpckbw + 1× kunpckwd + ONE kmovd` + SWAR nibble offset (`0`/`32` into `st + w0 + 24`) cuts `FP2` crossings by `4×` and reads IDs straight from the already-hot L1D cache line.
2. **Rolling depth-16 register-resident `CHUNK = 64` vs larger chunks (`128/256/512`) or `probe4`-first / `reg24`:** Larger chunks regressed `INTERN` cycles, L1D misses, and bmiss from duplicate misses during header bursts; `probe4`-first serialized prefetches (`+1.33 M` `BE_STAL` cold); `reg24` (`4,133 B`) wrapped a `4 KiB` L1I way (`+130 K` collateral `FUNC_BODY` L1I misses).
3. **Eliminating small-corpus overhead (`wf_intern_batch_t1_2w_mac`):** Census showed `61.8%` of Lua (`844` calls) and `74.7%` of musl (`6,090` calls) T1M batches have `1..3` items and run 100% through `wf_intern_batch_t1_2w_mac`. Keeping hot L1D stack scratch (`[24]`) with an `if (n >= 4u)` guard, prefetching all `n` items in the small path, and sharing `wf_intern_resolve_t1_mask_cold` shrank `wf_intern_batch_t1_2w_mac` by `-286 B`, offsetting cold miss reconstruction (`+247 B`) for `-48 B` net in `.text.wf_warm_fe` and exact `+0 B` binary size parity.

## Files in this record

- `meta/`: `provenance.txt`, `sections.txt`, `readelf_{base,head}_wf_cc_o.txt`, `symbols_t1m.txt`, `nm_u_head.txt`, `nm_u_unexpected.txt`, `sha256_bins.txt`, `parity_1374.tsv`, `wf_bench_selftest.txt`
- `bench_pair/`: 21 `.raw.tsv` + 21 `.txt` paired `wf_bench` logs (`7` corpora × `3` placements) + loadavg receipts
- `perf_stat/`: 42 4-PMC `perf stat -j` JSON files (`7` corpora × `2` arms × `3` passes) + `summary.txt` + `load.txt`
- `stages/`: `--perf-stages 2` outputs for `raddbg` and `sqlite3` (`base` and `head`)
- `wf_gates.log`, `summary_bench_pair.tsv`, `t1m_rolling_intern.diff`, `SHA256SUMS`
