# Wavefront #5719 malformed numeric constant diagnostics 1% gate (9700X, 2026-12-21)

- **Issue:** [buster14a/buster#5719](https://github.com/buster14a/buster/issues/5719)
- **Base (`origin/main`):** `e5323c4bbd6ec59f2962a53df7563e0db8234e18`
- **Candidate:** `7a7a64eb47e141527f9c8f8e455557981dd782c8` (`opencode-deepseek-max/5719-numeric-diagnostics`, merged with `origin/main` at the base)
- **Host:** `benchpress` — AMD Ryzen 7 9700X, CPU 2 pinned, SMT sibling offline, per-run `~/buster-fast-bench/exclusive.sh` lock
- **Toolchain:** `clang version 23.1.4 (https://github.com/llvm/llvm-project 7a941dfb2877a0b8cf30323fefa85ad019e0b0f5)` (`clang -O3 -march=znver5 -fno-strict-aliasing -DNDEBUG`)
- **Method:** `wf_bench --cpu 2 --reps 49 --repeat 2 --sibling-max 1 --raw ... --pair`, 49 paired rounds per cell, placements `WF_PAD_BYTES=0/512/1024`, orders `aa/ab/ba`, corpora `sqlite3.c` and `shell.c`; `gate_check.py` takes the 95% bootstrap interval over round ratios (2,500 resamples).
- **Source identity:** candidate `7a7a64eb4` is the merged review candidate measured; `base-sha.txt` and `head-sha.txt` hold the compared revisions.

## Gate verdict

```text
sqlite3 A/A lower -0.208% upper +0.173% within gate
sqlite3 A/B & B/A lower -0.823% upper +0.446% within gate
shell A/A lower -0.346% upper +0.124% within gate
shell A/B & B/A lower -0.393% upper +0.662% within gate
gate_check.py exit 0
```

## Paired wall-time medians (after-itself state; 49 rounds)

| corpus | pad | order | base ms | candidate ms | median % | 95% lo % | 95% hi % |
|---|---:|---|---:|---:|---:|---:|---:|
| sqlite3 | 0 | ab | 9.210 | 9.225 | +0.188 | +0.064 | +0.292 |
| sqlite3 | 0 | ba | 9.205 | 9.228 | +0.250 | +0.132 | +0.324 |
| sqlite3 | 512 | ab | 9.262 | 9.212 | -0.588 | -0.673 | -0.508 |
| sqlite3 | 512 | ba | 9.268 | 9.218 | -0.525 | -0.584 | -0.439 |
| sqlite3 | 1024 | ab | 9.214 | 9.225 | +0.153 | +0.111 | +0.201 |
| sqlite3 | 1024 | ba | 9.205 | 9.229 | +0.230 | +0.191 | +0.311 |
| shell | 0 | ab | 3.322 | 3.331 | +0.237 | +0.186 | +0.283 |
| shell | 0 | ba | 3.322 | 3.327 | +0.157 | +0.063 | +0.242 |
| shell | 512 | ab | 3.333 | 3.323 | -0.237 | -0.335 | -0.109 |
| shell | 512 | ba | 3.330 | 3.320 | -0.288 | -0.393 | -0.208 |
| shell | 1024 | ab | 3.330 | 3.340 | +0.326 | +0.211 | +0.389 |
| shell | 1024 | ba | 3.332 | 3.352 | +0.401 | +0.306 | +0.662 |

## A/A controls

| corpus | pad | order | state | median % | 95% lo % | 95% hi % |
|---|---:|---|---|---:|---:|---:|
| sqlite3 | 0 | aa | self | +0.072 | +0.030 | +0.173 |
| sqlite3 | 0 | aa | other | -0.017 | -0.082 | +0.067 |
| sqlite3 | 512 | aa | self | -0.128 | -0.208 | -0.062 |
| sqlite3 | 512 | aa | other | -0.070 | -0.175 | +0.011 |
| sqlite3 | 1024 | aa | self | -0.003 | -0.156 | +0.098 |
| sqlite3 | 1024 | aa | other | +0.010 | -0.108 | +0.106 |
| shell | 0 | aa | self | -0.013 | -0.346 | +0.111 |
| shell | 0 | aa | other | +0.045 | -0.107 | +0.110 |
| shell | 512 | aa | self | -0.113 | -0.171 | +0.016 |
| shell | 512 | aa | other | +0.003 | -0.070 | +0.035 |
| shell | 1024 | aa | self | -0.095 | -0.207 | +0.102 |
| shell | 1024 | aa | other | +0.077 | -0.049 | +0.124 |

## Files

- `measure.sh`, `gate_check.py`, `toolchain.txt`, `outcomes.tsv`, `finished`: exact gate harness and receipt.
- `gate-summary.tsv`: all 72 computed rows (18 cells x 4 corpus/state/order combinations); `gate-check.out`: verdict lines.
- `*.raw`, `*.log`: raw per-sample wall times and per-run logs; `base-sha.txt` / `head-sha.txt`: compared revisions.
