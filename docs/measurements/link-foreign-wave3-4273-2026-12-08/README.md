# `link-foreign` Wave 3 Cold-Link Measurements (#4273)

Measurement receipts on the Ryzen 7 9700X (`benchpress`) comparing baseline (`8731bf63bb7a6d43cbe2727106a468a644eccd00`), Wave 1 (`0a9b522bc24d22bb66c055ece1c8984ebae13a32`), Wave 2 (`af0b0faf5f02b7d4227b75cdffa570845408be6a`), Wave 3 (`antigravity/linker-redesign-wave3`), and peer linkers (`bald`, `wild`, `mold`, `ld.lld`).

## Host and Binary Versions

- **Host:** `benchpress`, AMD Ryzen 7 9700X (16 logical CPUs across 0–9, 11–15, 8 cores), 62 GiB RAM, Arch Linux (`Linux 6.18.50-2-lts`). All builds, tests, benchmarks, `perf` captures, and sanitizers ran per command under `EXCLUSIVE_OWNER=antigravity-4273 ~/buster-fast-bench/exclusive.sh`.
- **`compiler-base`:** Release build of `8731bf63bb7a6d43cbe2727106a468a644eccd00`, SHA-256 `51d062d91ee1e48f732f2fd7b82678f4a8509dd31be5c85ff2a7ec3f3deb8ee3`.
- **`compiler-wave1`:** Release build of `0a9b522bc24d22bb66c055ece1c8984ebae13a32`, SHA-256 `5d8fd38c2ac1a55d18ac7e79ad7078c40f9e14b39bd422fa1e5559c56faa73b4`.
- **`compiler-wave2`:** Release build of `af0b0faf5f02b7d4227b75cdffa570845408be6a`, SHA-256 `1937d192494dd5b1454f56f027954268bdb34f4cd56f503a8c059d87eb9689f9`.
- **`compiler-wave3`:** Release build of Wave 3 (`antigravity/linker-redesign-wave3`), SHA-256 `bd08882d3b266a6c8e8e0051bc87cd38d5228afa6f27fe5cc285bdca2bfc08ae`.
- **Peer linkers:**
  - `bald`: `bald-1.0.1` (LLD 23.1.1 compatible, `--no-incremental --cache=0`)
  - `wild`: `Wild 0.10.0`
  - `mold`: `mold 3.0.0`
  - `lld`: `LLD 23.1.1`

## What Changed in Wave 3

1. **Step 3A (`executable.c`, `executable_impl.c`):** Parallel `MAP_SHARED` output (`mapped_output`) for multi-lane (`lanes >= 2`) non-sequential outputs `>= 4 MiB` with `fstatvfs` 64 MiB free-space headroom check and `ftruncate` sizing, falling back cleanly to `pwritev`. `executable_chunk_mapped` stages, patches, and hashes directly into `mapped`, with per-part interior page-aligned `MADV_POPULATE_WRITE` before writing and `MADV_DONTNEED` afterward, plus direct `memcpy` for `.note.gnu.build-id` and `munmap` before `close`/`rename`. Eliminates kernel `pwritev` inode/folio lock contention (`osq_lock` and `rwsem_spin_on_owner`).
2. **Step 3B (`foreign.c`, `foreign_link.c`, `import.c`):** Pre-validates section headers identically in `foreign_headers_vector` and persists `classed_bits` and `sections_validated` on `ForeignObject`; `import_vector_sections` skips all-empty / all-discarded 8-section batches (`fast_skip`), skips dead-lane loads, and skips redundant validation checks.
3. **Step 3C (`foreign.c`, `link.c`, `import.c`):** Fuses symbol name NUL-length scan and chunk-0 row load in `foreign_symbols_vector` (replacing per-name `import_name_length`/`memchr` calls and `import_name_rows` rereads), uses unmasked `_mm512_loadu_si512` for full 64-byte tails in `link_hash_batch_tail`, replaces `memcmp` in `import_same_bytes` (`> 64` bytes) with inline 64-byte AVX-512 compares, and balances round-0 `foreign_parse` object header/group work across lanes via `lane_range_by_cost` over immutable input and whole-archive member sizes (`inputs[...].bytes.length` / `members[...].bytes.length + 4096`).
4. **Step 3D (`foreign_debug_strings.c`):** Accumulates full 64-byte AES chunks in `__m512i` and folds once in `foreign_debug_string_hash` (`> 64` bytes), uses unmasked 64-byte compares for full chunks in `foreign_debug_string_same`, and skips `vpcompressb` + 64-byte stores for 0 or 1 start per 64-byte block in `foreign_debug_string_work`.

## Contents

- `summary.md`: Full benchmark, fresh-file, phase, `perf`, identity, Release test, and sanitizer summary.
- `scripts/`: Harnesses used on `benchpress` (`verify-identity-wave3.sh`, `run-wave3-own.sh`, `wave3-fresh.py`, `run-wave3-phases-perf.sh`, `run-wave3-sanitize.sh`).
- `results/wave3-own/`: Raw per-run `.tsv` timings and `summary.txt` / `summary-all.txt` across 10 workloads x `{1t, mt}`.
- `results/wave3-fresh/`: Uncached fresh-output `.tsv` and `.summary.txt` (`synth_g.mt`, `synthcpp_g.mt`).
- `results/wave3-phases/`: `--time` phase logs (`5` runs per configuration for `base`, `wave2`, `wave3`).
- `results/wave3-perf/`: `perf report` `--sort symbol` and `--sort symbol,srcline` text tables (`.perf.data*` excluded).
- `results/wave3-sanitize/`: ASan+UBSan and TSan Release build + test logs (including `synth_g.mt` under TSan).
- `results/wave3-identity.log`: 20/20 byte-for-bit SHA-256 identity check output against `compiler-base`.
- `results/wave3-tests.log`: Output from the 9 Release test suites.
