# Wavefront #5719 malformed numeric constant diagnostics 1% gate (9700X, 2026-12-21)

- **Issue:** [buster14a/buster#5719](https://github.com/buster14a/buster/issues/5719)
- **Base (`origin/main`):** `2f984f11673aa54055d4bb2e9d4b9d42fbac3691`
- **Candidate:** `ff0d7098b7b87301777134e063ba8fadd03d6f0d` (`opencode-deepseek-max/5719-numeric-diagnostics`, review follow-up after `7a7a64eb4`)
- **Host:** `benchpress` — AMD Ryzen 7 9700X, CPU 2 pinned, SMT sibling offline, per-run `~/buster-fast-bench/exclusive.sh` lock
- **Toolchain:** `clang version 23.1.4 (https://github.com/llvm/llvm-project 7a941dfb2877a0b8cf30323fefa85ad019e0b0f5)` (`clang -O3 -march=znver5 -fno-strict-aliasing -DNDEBUG`)
- **Method:** `wf_bench --cpu 2 --reps 49 --repeat 2 --sibling-max 1 --raw ... --pair`, 49 paired rounds per cell, placements `WF_PAD_BYTES=0/512/1024`, orders `aa/ab/ba`, corpora `sqlite3.c` and `shell.c`; `gate_check.py` takes the 95% bootstrap interval over round ratios (2,500 resamples).
- **Source identity:** candidate `ff0d7098b` is the merged review candidate measured; `base-sha.txt` and `head-sha.txt` hold the compared revisions. The prior gate run for `7a7a64eb4` was superseded because the review follow-up changed floating-constant token parsing after the 60-byte prefix.

## Gate verdict

```text
sqlite3 A/A lower -0.167% upper +0.166% within gate
sqlite3 A/B & B/A lower -0.843% upper +0.687% within gate
shell A/A lower -0.232% upper +0.139% within gate
shell A/B & B/A lower -0.488% upper +0.596% within gate
gate_check.py exit 0
```

## Paired wall-time medians (after-itself state; 49 rounds)

| corpus | pad | order | base ms | candidate ms | median % | 95% lo % | 95% hi % |
|---|---:|---|---:|---:|---:|---:|---:|
| sqlite3 | 0 | ab | 9.246 | 9.245 | -0.008 | -0.045 | +0.088 |
| sqlite3 | 0 | ba | 9.237 | 9.230 | -0.147 | -0.224 | +0.006 |
| sqlite3 | 512 | ab | 9.236 | 9.279 | +0.373 | +0.201 | +0.481 |
| sqlite3 | 512 | ba | 9.216 | 9.254 | +0.399 | +0.262 | +0.470 |
| sqlite3 | 1024 | ab | 9.252 | 9.208 | -0.493 | -0.552 | -0.403 |
| sqlite3 | 1024 | ba | 9.242 | 9.196 | -0.493 | -0.564 | -0.441 |
| shell | 0 | ab | 3.338 | 3.337 | -0.093 | -0.127 | +0.067 |
| shell | 0 | ba | 3.354 | 3.349 | -0.210 | -0.263 | -0.120 |
| shell | 512 | ab | 3.319 | 3.334 | +0.387 | +0.216 | +0.464 |
| shell | 512 | ba | 3.322 | 3.339 | +0.447 | +0.373 | +0.596 |
| shell | 1024 | ab | 3.337 | 3.322 | -0.355 | -0.478 | -0.256 |
| shell | 1024 | ba | 3.333 | 3.320 | -0.383 | -0.488 | -0.278 |

## A/A controls

| corpus | pad | order | state | median % | 95% lo % | 95% hi % |
|---|---:|---|---|---:|---:|---:|
| sqlite3 | 0 | aa | self | +0.031 | -0.061 | +0.108 |
| sqlite3 | 0 | aa | other | -0.039 | -0.130 | +0.166 |
| sqlite3 | 512 | aa | self | -0.016 | -0.091 | +0.100 |
| sqlite3 | 512 | aa | other | -0.040 | -0.107 | +0.053 |
| sqlite3 | 1024 | aa | self | -0.078 | -0.167 | +0.071 |
| sqlite3 | 1024 | aa | other | -0.067 | -0.092 | +0.006 |
| shell | 0 | aa | self | -0.036 | -0.102 | +0.003 |
| shell | 0 | aa | other | -0.084 | -0.154 | +0.059 |
| shell | 512 | aa | self | +0.043 | -0.186 | +0.132 |
| shell | 512 | aa | other | -0.011 | -0.062 | +0.139 |
| shell | 1024 | aa | self | -0.046 | -0.232 | +0.107 |
| shell | 1024 | aa | other | -0.088 | -0.139 | +0.114 |

## Files

- `measure.sh`, `gate_check.py`, `toolchain.txt`, `outcomes.tsv`, `finished`: exact gate harness and receipt.
- `gate-summary.tsv`: all 72 computed rows (18 cells x 4 corpus/state/order combinations); `gate-check.out`: verdict lines.
- `*.raw`, `*.log`: raw per-sample wall times and per-run logs; `base-sha.txt` / `head-sha.txt`: compared revisions.
