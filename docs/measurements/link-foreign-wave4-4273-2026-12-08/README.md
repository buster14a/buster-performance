# link-foreign Wave 4 measurements (#4273)

- **Date:** 2026-12-08
- **Host:** Ryzen 7 9700X (`benchpress`), Linux x86-64, all builds, tests, timings, `perf`, and sanitizer runs gated per hold under `~/buster-fast-bench/exclusive.sh` with `sleep 1` between holds.
- **Base revision:** `8731bf63bb7a6d43cbe2727106a468a644eccd00` (`compiler-base`)
- **Wave 4 branch:** `antigravity/linker-redesign-wave4` (stacked on Wave 3 `1b5dce428f77b123610a12f46ee8d0238d43a229`)

## Binaries measured

- `compiler-wave4`:
  - `SHA-256`: `e28d744660cfdf0571cac0facfc508416beb7e56549730734c9d3cfecca119e3`
  - `size`: `text 84,741,872`, `data 41,076`, `bss 228,627,861` (`214M` w/ debug info)
- `buster-ld-wave4`:
  - Timed Release build (prior to ASan-only `#undef BUSTER_EXECUTABLE_UNIT` guard in `buster_ld.c`): `SHA-256 a925a4e75a5e820e4c47916ae29b6aa806901a1da0b2d6c28d461d2498cf269f`
  - Final Release build (with `#undef BUSTER_EXECUTABLE_UNIT`; identical non-ASan Release codegen, verified 40/40 byte-identical and ASan/TSan clean): `SHA-256 5afec5829bd9cea3e92b483d7f2f676b0d8e6df0e327325b5a57a33cbe82ffb2`
  - `size`: `text 1,632,079` (1.56 MiB, 51.9x smaller than `compiler-wave4`), `data 360,932`, `bss 4,259,300` (53.7x smaller than `compiler-wave4`), file size `3.9M` (vs `wild` `6.8M`, `mold` `39M`, `bald` `94M`)

## Contents

- `summary.md`: Full benchmark, fresh-file, `--time` phase, `perf` hotspot, byte-identity, test, and sanitizer summary, plus Wave 5 design implications.
- `scripts/`:
  - `verify-identity-wave4.sh`: Checks all 40 `(workload x mode x binary)` outputs for `compiler-wave4` and `buster-ld-wave4` byte-for-byte against `compiler-base`.
  - `run-wave4-tests.sh`: `check-call-graph`, `-fsyntax-only -Wall -Werror` on `main.c` and `buster_ld.c`, 9 Release test suites, and 40/40 byte-identity.
  - `run-wave4-own.sh`, `wave4-fresh.py`: `linkbench` 10-workload x `{1t, mt}` comparisons (`bald`, `wild`, `mold`, `lld`, `base`, `wave2`, `wave3`, `wave4`, `buster_ld`) and fresh-file round-robin (`wave4-fresh`). Note: due to 9700X lock contention (`claude-epic-3452`, `antigravity-perf`, `antigravity-4410`), `wave4-own` + `wave4-fresh` ran across three `exclusive.sh`-gated batches (`hello_pie`..`synth_o.1t`, Batch A `synth_o.mt`..`buster_self.mt`, Batch B `synthcpp_*` + `wave4-fresh`) using identical per-list `time-one.sh` parameters.
  - `phases-wave4.sh`, `summarize-phases.py`, `run-wave4-phases-perf.sh`: `--time` phase medians (`base`, `wave3`, `wave4`, `buster_ld`) and `perf record` symbol/line reports (`-F 20000 -g`). `phases` and `perf` ran as two consecutive batches; all `.perf.data*` files removed after report generation.
  - `run-wave4-sanitize.sh`: ASan+UBSan and TSan builds for both `compiler` and `buster-ld`, `test-link`, `test-executable`, `test-foreign --cross-check`, and `synth_g.mt` under sanitized `buster-ld`.
- `results/`:
  - `wave4-tests.log`, `wave4-identity.log`
  - `wave4-own/`: per-workload `.tsv`, `.err`, `.env` (`/proc/meminfo` & `/proc/vmstat` snapshots), `summary.txt`, `summary-all.txt`
  - `wave4-fresh/`: `synth_g.mt.{tsv,summary.txt}`, `synthcpp_g.mt.{tsv,summary.txt}`
  - `wave4-phases/`: `--time` outputs and `summary.txt`
  - `wave4-perf/`: `--stdio` symbol and source-line `perf` reports (zero `.perf.data*` retained)
  - `wave4-sanitize/`: ASan+UBSan and TSan build, unit-suite, and `synth_g.mt` `buster-ld` verification logs
