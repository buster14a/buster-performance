# Wavefront #5562 GNU `__real__`/`__imag__` operators 1% gate (9700X, 2026-12-21)

- **Issue:** [buster14a/buster#5562](https://github.com/buster14a/buster/issues/5562); follow-up to #5782
- **Base (`e0cf9cfc5`, `origin/main`):** `e0cf9cfc541d8d0b99978d2b8861f818dec54f58`
- **Candidate:** `a22676d34618cee96b32ea0bce0c46662ebca480` (`opencode-deepseek-max/5562-complex-component-operators`)
- **Host:** `benchpress` — AMD Ryzen 7 9700X, CPU 2 pinned, its SMT sibling offline; per-run `~/buster-fast-bench/exclusive.sh` lock
- **Toolchain:** `clang version 23.1.4 (https://github.com/llvm/llvm-project 7a941dfb2877a0b8cf30323fefa85ad019e0b0f5)` (`clang -O3 -march=znver5 -fno-strict-aliasing -DNDEBUG`)
- **Corpora:** `sqlite3.c` (9,507,037 B) and `shell.c` (1,182,638 B) from `preprocessor-391e729af658/sqlite`, with its `sqlite3.h` (copied into the session's own inputs directory).
- **Method:** `wf_bench --cpu 2 --reps 49 --repeat 2 --sibling-max 1 --raw ... --pair`, 49 paired rounds per cell, placements `WF_PAD_BYTES=0/512/1024`, orders `aa/ab/ba`; `gate_check.py` computes 95% bootstrap intervals over round ratios (2,500 resamples). Base and candidate each compile `/home/david/.cache/buster/benchpress-clang/efdd1dbd.../bin/clang` at `-O3 -march=znver5 -fno-strict-aliasing -DNDEBUG`; candidate source is the measured commit's tree (`src/buster/compiler/c_wavefront_intern.c` matches `a22676d34`).
- **Source identity:** `base-sha.txt` and `head-sha.txt` hold the compared revisions.

## Gate verdict

```text
sqlite3 A/A lower -0.144% upper +0.124% within gate
sqlite3 A/B & B/A lower +0.156% upper +0.547% within gate
shell A/A lower -0.175% upper +0.225% within gate
shell A/B & B/A lower +0.225% upper +0.919% within gate
gate_check.py exit 0
```

All 18 `wf_bench` runs (`outcomes.tsv`) exited 0. The gate requires the bootstrap upper bound below +1.0% for A/B and B/A, and the A/A lower bound above -1.0%, at every placement and order.

## Paired wall-time medians (49 rounds)

| corpus | pad | order | state | base ms | candidate ms | median % | 95% lo % | 95% hi % |
|---|---:|---|---|---:|---:|---:|---:|---:|
| sqlite3 | 0 | ab | self | 9.351 | 9.370 | +0.228 | +0.162 | +0.272 |
| sqlite3 | 0 | ab | other | 9.454 | 9.472 | +0.260 | +0.156 | +0.314 |
| sqlite3 | 0 | ba | self | 9.341 | 9.366 | +0.228 | +0.171 | +0.281 |
| sqlite3 | 0 | ba | other | 9.450 | 9.470 | +0.204 | +0.164 | +0.294 |
| sqlite3 | 512 | ab | self | 9.320 | 9.354 | +0.382 | +0.302 | +0.469 |
| sqlite3 | 512 | ab | other | 9.407 | 9.444 | +0.363 | +0.332 | +0.464 |
| sqlite3 | 512 | ba | self | 9.312 | 9.344 | +0.332 | +0.283 | +0.401 |
| sqlite3 | 512 | ba | other | 9.391 | 9.433 | +0.457 | +0.326 | +0.488 |
| sqlite3 | 1024 | ab | self | 9.319 | 9.357 | +0.353 | +0.240 | +0.450 |
| sqlite3 | 1024 | ab | other | 9.405 | 9.441 | +0.281 | +0.240 | +0.415 |
| sqlite3 | 1024 | ba | self | 9.315 | 9.352 | +0.445 | +0.382 | +0.547 |
| sqlite3 | 1024 | ba | other | 9.400 | 9.440 | +0.427 | +0.365 | +0.513 |
| shell | 0 | ab | self | 3.363 | 3.388 | +0.758 | +0.642 | +0.891 |
| shell | 0 | ab | other | 3.425 | 3.451 | +0.806 | +0.693 | +0.919 |
| shell | 0 | ba | self | 3.362 | 3.388 | +0.779 | +0.695 | +0.809 |
| shell | 0 | ba | other | 3.425 | 3.448 | +0.670 | +0.586 | +0.764 |
| shell | 512 | ab | self | 3.364 | 3.378 | +0.430 | +0.361 | +0.487 |
| shell | 512 | ab | other | 3.414 | 3.428 | +0.415 | +0.295 | +0.487 |
| shell | 512 | ba | self | 3.364 | 3.381 | +0.392 | +0.309 | +0.522 |
| shell | 512 | ba | other | 3.416 | 3.429 | +0.304 | +0.225 | +0.415 |
| shell | 1024 | ab | self | 3.356 | 3.377 | +0.578 | +0.497 | +0.676 |
| shell | 1024 | ab | other | 3.405 | 3.424 | +0.507 | +0.403 | +0.623 |
| shell | 1024 | ba | self | 3.360 | 3.379 | +0.594 | +0.527 | +0.636 |
| shell | 1024 | ba | other | 3.409 | 3.426 | +0.505 | +0.443 | +0.575 |

## A/A controls

| corpus | pad | state | median % | 95% lo % | 95% hi % |
|---|---:|---|---:|---:|---:|
| sqlite3 | 0 | self | -0.017 | -0.108 | +0.024 |
| sqlite3 | 0 | other | +0.019 | -0.033 | +0.056 |
| sqlite3 | 512 | self | -0.071 | -0.144 | +0.020 |
| sqlite3 | 512 | other | +0.047 | +0.001 | +0.124 |
| sqlite3 | 1024 | self | -0.044 | -0.130 | +0.037 |
| sqlite3 | 1024 | other | -0.020 | -0.126 | +0.083 |
| shell | 0 | self | +0.054 | -0.141 | +0.225 |
| shell | 0 | other | +0.028 | -0.045 | +0.151 |
| shell | 512 | self | +0.022 | -0.027 | +0.145 |
| shell | 512 | other | -0.053 | -0.124 | +0.037 |
| shell | 1024 | self | -0.094 | -0.175 | +0.008 |
| shell | 1024 | other | +0.016 | -0.047 | +0.116 |

## Files

- `measure.sh`, `gate_check.py`, `toolchain.txt`, `outcomes.tsv`, `finished`: gate harness and receipt.
- `gate-summary.tsv`: all 72 computed rows (18 cells × 4 corpus/state/order groups); `gate-check.out`: verdict lines.
- `sqlite3-*.raw`, `shell-*.raw`: raw per-round wall times; `*.log`: per-run logs; `build-*.log`, `link-*.log`, `pad-*.log`: build/link logs.
- `wf_gates.log`: all nine `wf_gates` gates (build, self, tile, ctest, sqlite, lua, musl, rad, san) passed on the candidate tree on the same host (`ALL PASS`, 35.90 s).
