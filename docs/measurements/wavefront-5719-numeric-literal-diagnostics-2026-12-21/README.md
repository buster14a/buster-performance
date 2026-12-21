# Wavefront #5719 malformed numeric constant diagnostics 1% gate (9700X, 2026-12-21)

- **Issue:** [buster14a/buster#5719](https://github.com/buster14a/buster/issues/5719)
- **Base (`origin/main`):** `e8d332a4c4926e5f6db429779c2aad059569d676`
- **Candidate:** `b48db278af01c3c5a3bca5768a017618b0ff70aa` (`opencode-deepseek-max/5719-numeric-diagnostics`, review follow-up after `7a7a64eb4` and merge of current `origin/main`)
- **Host:** `benchpress` — AMD Ryzen 7 9700X, CPU 2 pinned, SMT sibling offline, per-run `~/buster-fast-bench/exclusive.sh` lock
- **Toolchain:** `clang version 23.1.4 (https://github.com/llvm/llvm-project 7a941dfb2877a0b8cf30323fefa85ad019e0b0f5)` (`clang -O3 -march=znver5 -fno-strict-aliasing -DNDEBUG`)
- **Method:** `wf_bench --cpu 2 --reps 49 --repeat 2 --sibling-max 1 --raw ... --pair`, 49 paired rounds per cell, placements `WF_PAD_BYTES=0/512/1024`, orders `aa/ab/ba`, corpora `sqlite3.c` and `shell.c`; `gate_check.py` takes the 95% bootstrap interval over round ratios (2,500 resamples).
- **Source identity:** candidate `b48db278a` is the merged review candidate measured; `base-sha.txt` and `head-sha.txt` hold the compared revisions. Earlier gate runs for `7a7a64eb4` and `ff0d7098b` were superseded.

## Gate verdict

```text
sqlite3 A/A lower -0.366% upper +0.129% within gate
sqlite3 A/B & B/A lower -1.428% upper +0.484% within gate
shell A/A lower -0.280% upper +0.197% within gate
shell A/B & B/A lower -1.156% upper +0.227% within gate
gate_check.py exit 0
```

## Paired wall-time medians (after-itself state; 49 rounds)

| corpus | pad | order | base ms | candidate ms | median % | 95% lo % | 95% hi % |
|---|---:|---|---:|---:|---:|---:|---:|
| sqlite3 | 0 | ab | 9.215 | 9.227 | +0.161 | +0.016 | +0.310 |
| sqlite3 | 0 | ba | 9.229 | 9.258 | +0.298 | +0.032 | +0.484 |
| sqlite3 | 512 | ab | 9.225 | 9.254 | +0.301 | +0.238 | +0.420 |
| sqlite3 | 512 | ba | 9.216 | 9.236 | +0.227 | +0.107 | +0.326 |
| sqlite3 | 1024 | ab | 9.331 | 9.213 | -1.234 | -1.330 | -1.128 |
| sqlite3 | 1024 | ba | 9.330 | 9.214 | -1.279 | -1.395 | -1.217 |
| shell | 0 | ab | 3.322 | 3.321 | -0.070 | -0.189 | +0.127 |
| shell | 0 | ba | 3.322 | 3.321 | -0.021 | -0.077 | +0.043 |
| shell | 512 | ab | 3.327 | 3.330 | +0.008 | -0.035 | +0.098 |
| shell | 512 | ba | 3.327 | 3.329 | +0.091 | -0.097 | +0.186 |
| shell | 1024 | ab | 3.359 | 3.326 | -0.927 | -1.156 | -0.756 |
| shell | 1024 | ba | 3.354 | 3.323 | -0.931 | -1.062 | -0.831 |

## A/A controls

| corpus | pad | order | state | median % | 95% lo % | 95% hi % |
|---|---:|---|---|---:|---:|---:|
| sqlite3 | 0 | aa | self | -0.023 | -0.171 | +0.088 |
| sqlite3 | 0 | aa | other | -0.035 | -0.217 | +0.071 |
| sqlite3 | 512 | aa | self | -0.039 | -0.124 | +0.129 |
| sqlite3 | 512 | aa | other | -0.238 | -0.366 | -0.081 |
| sqlite3 | 1024 | aa | self | -0.030 | -0.155 | -0.010 |
| sqlite3 | 1024 | aa | other | +0.021 | -0.099 | +0.098 |
| shell | 0 | aa | self | -0.095 | -0.195 | +0.031 |
| shell | 0 | aa | other | -0.040 | -0.118 | +0.065 |
| shell | 512 | aa | self | -0.028 | -0.280 | +0.130 |
| shell | 512 | aa | other | -0.030 | -0.172 | +0.197 |
| shell | 1024 | aa | self | -0.057 | -0.168 | +0.031 |
| shell | 1024 | aa | other | -0.050 | -0.140 | +0.125 |

## Files

- `measure.sh`, `gate_check.py`, `toolchain.txt`, `outcomes.tsv`, `finished`: exact gate harness and receipt.
- `gate-summary.tsv`: all 72 computed rows (18 cells x 4 corpus/state/order combinations); `gate-check.out`: verdict lines.
- `*.raw`, `*.log`: raw per-sample wall times and per-run logs; `base-sha.txt` / `head-sha.txt`: compared revisions.
