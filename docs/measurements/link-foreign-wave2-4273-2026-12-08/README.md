# `link-foreign` Wave 2 Cold-Link Measurements (#4273)

Measurement receipts on the Ryzen 7 9700X (`benchpress`) comparing baseline (`8731bf63bb7a6d43cbe2727106a468a644eccd00`), Wave 1 (`0a9b522bc24d22bb66c055ece1c8984ebae13a32`), Wave 2 (`antigravity/linker-redesign-wave2`), and peer linkers (`bald`, `wild`, `mold`, `ld.lld`).

## Host and Binary Versions

- **Host:** `benchpress`, AMD Ryzen 7 9700X (16 online logical CPUs across 0–9, 11–15 reported offline/online count `CPU(s): 16`, 8 cores), 62 GiB RAM, Arch Linux (`Linux 6.18.50-2-lts`). All builds, tests, benchmarks, `perf` captures, and sanitizers ran per command under `EXCLUSIVE_OWNER=antigravity-4273 ~/buster-fast-bench/exclusive.sh`.
- **`compiler-base`:** Release build of `8731bf63bb7a6d43cbe2727106a468a644eccd00`, SHA-256 `51d062d91ee1e48f732f2fd7b82678f4a8509dd31be5c85ff2a7ec3f3deb8ee3`.
- **`compiler-wave1`:** Release build of `0a9b522bc24d22bb66c055ece1c8984ebae13a32`, SHA-256 `5d8fd38c2ac1a55d18ac7e79ad7078c40f9e14b39bd422fa1e5559c56faa73b4`.
- **`compiler-wave2`:** Release build of Wave 2 (`antigravity/linker-redesign-wave2`), SHA-256 `1937d192494dd5b1454f56f027954268bdb34f4cd56f503a8c059d87eb9689f9`.
- **Peer linkers:**
  - `bald`: `bald-1.0.1` (LLD 23.1.1 compatible, `--no-incremental --cache=0`)
  - `wild`: `Wild 0.10.0`
  - `mold`: `mold 3.0.0`
  - `lld`: `LLD 23.1.1`

## What Changed in Wave 2

1. **Step 2A (`executable_impl.c`):** Vectorized `executable_debug_apply` (active bitmask loop, conditional high-lane gather load, direct `strings->strings[]`, masked scalar copy instead of `vpscatter`). Keeps per-lane `lane_parts_by_cost` chunk writing (`executable_chunks`).
2. **Step 2B (`import.c`, `link.c`, `foreign.c`, `foreign_link.c`, `foreign_unwind_link.c`):** Tightened per-object capacity accounting via `alloc_bits` / `alloc_section_count` / `discarded_alloc_count` / `priority_section_count`, skipped unwind reference scans outside `BUSTER_LINK_CLASS_EH_FRAME`, computed `relocation_bytes` directly, and deferred fixup capacity reservation to relocation import (`link_initialize_deferred(..., true)` + `link_reserve_fixups`).
3. **Step 2C (`foreign_link_lanes.c`):** Balanced lane work via `object_costs` / `unwind_costs`, sharded large relocation tables into `ForeignRelocTask` slices with a 1-pass fast path when `max_reloc_bytes <= split_threshold` and direct monotonic move + `link_rebase_ids` into `output->link`.
4. **Step 2D (`foreign_unwind.c`):** Cached last CIE offset/index across `.eh_frame` parsing, stacked inline disjoint FDE batches, and skipped redundant symbol/section imports when the FDE owner matches the previous owner.
5. **Step 2E (`foreign_order.c`, `foreign.c`):** Parallelized 4-pass radix ordering (`foreign_name_order_lanes`) from `foreign_winners` on multi-lane vector builds and vectorized histogram/scatter (`foreign_order_sort`).
6. **Step 2F (`foreign_debug_strings.c`, `foreign_debug.c`, `foreign_link_lanes.c`):** Specialized `.debug_str` hashing for <= 16 and <= 64 bytes, replaced `vpgather` with 16-ahead prefetch + scalar lookup, and moved `foreign_debug_resolve` into lane scheduling (`foreign_debug_resolve_lanes`).

## Contents

- `summary.md`: Full benchmark, fresh-file, phase, `perf`, identity, and sanitizer summary.
- `scripts/`: Exact harnesses used on `benchpress` (`verify-identity-wave2.sh`, `run-wave2-own.sh`, `wave2-fresh.py`, `run-wave2-phases-perf.sh`, `run-wave2-sanitize.sh`).
- `results/wave2-own/`: Raw per-run `.tsv` timings and `summary.txt` / `summary-all.txt` across 10 workloads x `{1t, mt}`.
- `results/wave2-fresh/`: Uncached fresh-output `.tsv` and `.summary.txt` (`synth_g.mt`, `synthcpp_g.mt`).
- `results/wave2-phases/`: `--time` phase logs (`5` runs per configuration).
- `results/wave2-perf/`: `perf report` `--sort symbol` and `--sort symbol,srcline` text tables (`.perf.data*` excluded).
- `results/wave2-sanitize/`: ASan+UBSan and TSan Release build + test logs.
- `results/wave2-tests.log`: Output from `check-call-graph`, `-Wall -Werror` self-check, 20/20 byte-identity verification, and 9 Release test suites.
