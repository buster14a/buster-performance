# link-foreign Wave 5 measurements (#4273)

- **Date:** 2026-12-08
- **Host:** Ryzen 7 9700X (`benchpress`), Linux x86-64, all builds, tests, timings, `perf`, and sanitizer runs gated per hold under `~/buster-fast-bench/exclusive.sh` with `sleep 1` between holds.
- **Base revision:** `8731bf63bb7a6d43cbe2727106a468a644eccd00` (`compiler-base`)
- **Wave 5 branch:** `antigravity/linker-redesign-wave5` (stacked on Wave 4 `eb1791be7597b29316025e59e24086c2da607757`)

## Binaries measured

- `compiler-wave5`:
  - Timed Release build (used for `wave5-own`, `wave5-fresh`, `wave5-phases`, `wave5-perf`): `SHA-256 94db28558cbe9440516104b642091b39c1e2471e1c5d3f9ff343f52f018776a4`
  - Final Release build (with `(const char*)` alignment-safe casts on `foreign_unwind.c` lines 623 and 664; identical code/data/bss section sizes, verified ASan+UBSan & TSan clean, `EXIT=0`, and `40/40` byte-identical): `SHA-256 bc48d92f2108f4754e34a8bcf96ee6502b6252195122dbe7aacdbaa5fc94bfb3`
  - `size`: `text 84,746,208`, `data 41,076`, `bss 228,629,397` (`dec 313,416,681`, `214M` w/ debug info)
- `buster-ld-wave5`:
  - Timed Release build: `SHA-256 ece57896f2dbc2fb2bd393e9f1dfa663f4aa29f19dfe409213841b68614aacb7`
  - Final Release build (post-UBSan-cast): `SHA-256 7a6110c2046662f4afdcaece67d7d4cd325b6664be5d8c15a7628b4282b4bac6`
  - `size`: `text 1,634,215`, `data 360,932`, `bss 4,257,124` (`dec 6,252,271`, `3.9M`)

## Contents

- `summary.md`: Full Wave 5 cold-link optimization summary, documented negative findings (`MADV_DONTNEED` removal in `executable_chunks`, `import_vector_groups` 3-stage batching, sequential `Elf64_Shdr` prefetches, and UBSan archive alignment fix), benchmark tables, `wave5-fresh`, `wave5-phases`, `wave5-perf`, identity, and sanitizer receipts.
- `scripts/`:
  - `verify-identity-wave5.sh`: Verifies all 40 `(workload x mode x binary)` outputs for `compiler-wave5` and `buster-ld-wave5` byte-for-byte against `compiler-base`.
  - `run-wave5-tests.sh`: `check-call-graph`, `-fsyntax-only -Wall -Werror` on `main.c` and `buster_ld.c`, 9 Release test suites, and 40/40 byte-identity.
  - `run-wave5-own.sh`, `time-one.sh`, `summarize.py`, `wave5-fresh.py`: 10-workload x `{1t, mt}` `linkbench` comparisons (`bald`, `wild`, `mold`, `lld`, `base`, `wave3`, `wave4`, `wave5`, `buster_ld`) and fresh-output comparisons (`wave5-fresh`). Executed across small `exclusive.sh`-gated batches using the exact `time-one.sh` parameters.
  - `phases-wave4.sh`, `summarize-phases.py`, `run-wave5-phases-perf.sh`, `perf-one.sh`: `--time` phase medians (`base`, `wave4`, `wave5`, `buster_ld`) and `perf record` symbol/line reports (`-F 20000 -g`). All `.perf.data*` files removed after report generation.
  - `run-wave5-sanitize.sh`: ASan+UBSan and TSan builds for both `compiler` and `buster-ld`, `test-link`, `test-executable`, `test-foreign --cross-check`, and `synth_g.mt` under sanitized `buster-ld`.
- `results/`:
  - `wave5-tests.log`, `wave5-final-verify.log`, `wave5-identity.log`
  - `wave5-own/`: per-workload `.tsv`, `.err`, `.env`, `summary.txt`, `summary-all.txt`
  - `wave5-fresh/`: `synth_g.mt.{tsv,summary.txt}`, `synthcpp_g.mt.{tsv,summary.txt}`
  - `wave5-phases/`: `--time` outputs and `summary.txt`
  - `wave5-perf/`: `--stdio` symbol and source-line `perf` reports (0 `.perf.data*` retained)
  - `wave5-sanitize/`: ASan+UBSan and TSan build, test-suite, and `synth_g.mt` `buster-ld` verification logs
