# Wavefront #5615 ordinary C `.eh_frame` 1% gate (9700X, 2026-12-21)

- **Issue:** [buster14a/buster#5615](https://github.com/buster14a/buster/issues/5615)
- **Base (`origin/main`):** `0c82cfdfd6739c6c5960cb978c8c896ba35ecdc8`
- **Candidate:** `262a37849280b7d462569a9db29f1ebbfd4dbb97` (`opencode-deepseek-max/5615-unwind-interoperability`)
- **Host:** `benchpress` — AMD Ryzen 7 9700X, CPU 2 pinned, SMT sibling offline, per-run `~/buster-fast-bench/exclusive.sh` lock
- **Toolchain:** `clang version 23.1.4 (https://github.com/llvm/llvm-project 7a941dfb2877a0b8cf30323fefa85ad019e0b0f5)` (`clang -O3 -march=znver5 -fno-strict-aliasing -DNDEBUG`)
- **Method:** `wf_bench --cpu 2 --reps 49 --repeat 2 --sibling-max 1 --raw ... --pair`, 49 paired rounds per cell, placements `WF_PAD_BYTES=0/512/1024`, orders `aa/ab/ba`, corpora `sqlite3.c` and `shell.c`; `gate_check.py` takes the 95% bootstrap interval over round ratios (2,500 resamples).
- **Source identity:** the gate runner wrote `36cd9c082acc76ed04d7be5d6f9d999f3358a4eb`; the final head amends it with a `docs/commands/wavefront.md`-only wording fix. `git diff 36cd9c08 262a378 -- src tools` is empty, so the measured compiler sources are from this head's source tree.

## Gate verdict

```text
sqlite3 A/A lower -0.220% upper +0.142% within gate
sqlite3 A/B & B/A lower +0.057% upper +0.935% within gate
shell A/A lower -0.325% upper +0.151% within gate
shell A/B & B/A lower -0.047% upper +0.640% within gate
gate_check.py exit 0
```

## Paired wall-time medians (after-itself state; 49 rounds)

| corpus | pad | order | base ms | candidate ms | median % | 95% lo % | 95% hi % |
|---|---:|---|---:|---:|---:|---:|---:|
| sqlite3 | 0 | ab | 9.206 | 9.233 | +0.305 | +0.224 | +0.428 |
| sqlite3 | 0 | ba | 9.202 | 9.236 | +0.316 | +0.226 | +0.434 |
| sqlite3 | 512 | ab | 9.162 | 9.240 | +0.822 | +0.714 | +0.867 |
| sqlite3 | 512 | ba | 9.174 | 9.244 | +0.821 | +0.696 | +0.896 |
| sqlite3 | 1024 | ab | 9.187 | 9.254 | +0.720 | +0.678 | +0.817 |
| sqlite3 | 1024 | ba | 9.172 | 9.246 | +0.816 | +0.679 | +0.935 |
| shell | 0 | ab | 3.319 | 3.323 | +0.036 | -0.047 | +0.243 |
| shell | 0 | ba | 3.317 | 3.320 | +0.117 | +0.024 | +0.197 |
| shell | 512 | ab | 3.309 | 3.323 | +0.286 | +0.226 | +0.370 |
| shell | 512 | ba | 3.311 | 3.325 | +0.452 | +0.346 | +0.607 |
| shell | 1024 | ab | 3.309 | 3.322 | +0.360 | +0.297 | +0.444 |
| shell | 1024 | ba | 3.307 | 3.322 | +0.498 | +0.365 | +0.587 |

## A/A controls

| corpus | pad | order | state | median % | 95% lo % | 95% hi % |
|---|---:|---|---|---:|---:|---:|
| sqlite3 | 0 | aa | self | -0.004 | -0.107 | +0.142 |
| sqlite3 | 0 | aa | other | -0.062 | -0.160 | +0.103 |
| sqlite3 | 512 | aa | self | -0.089 | -0.220 | +0.056 |
| sqlite3 | 512 | aa | other | -0.136 | -0.185 | +0.004 |
| sqlite3 | 1024 | aa | self | -0.016 | -0.112 | +0.103 |
| sqlite3 | 1024 | aa | other | -0.049 | -0.136 | +0.055 |
| shell | 0 | aa | self | +0.000 | -0.325 | +0.151 |
| shell | 0 | aa | other | +0.010 | -0.186 | +0.128 |
| shell | 512 | aa | self | -0.144 | -0.242 | +0.004 |
| shell | 512 | aa | other | -0.040 | -0.119 | +0.084 |
| shell | 1024 | aa | self | -0.088 | -0.206 | -0.001 |
| shell | 1024 | aa | other | -0.023 | -0.142 | +0.076 |

## Object-size and layout effects

- Emitted `.eh_frame` + `.rela.eh_frame` add one CIE plus a 28/28/32/32/36/36-byte FDE and a 24-byte `R_X86_64_PC32` relocation per ordinary function: `shell.o` 583,936 -> 615,632 B (+31,696 B); `sqlite3.o` 1,463,440 -> 1,612,992 B (+149,552 B).
- Hot addresses (`wf_lower_function_body_fast`, `wf_eval_expr`, `wf_encode_flush`, `wf_pp_expand_raw_to_tile`, `wf_lex_tile_core`) and `.bss` are identical between base `a-0` and candidate `b-0`; FDE templates/constants live in `.rodata.wf_eh` and helpers in `.text.wf_eh`.
- Passed local `wf_gates --only self` (build + value fixtures including `unwind.c`/`unwind_main.cpp`, `readelf --debug-dump=frames`, driver fixtures), `style check`, `single_return check`, and DCO audit.

## Files

- `measure.sh`, `gate_check.py`, `toolchain.txt`, `outcomes.tsv`, `finished`: exact gate harness and receipt.
- `gate-summary.tsv`: all 72 computed rows (18 cells x 4 corpus/state/order combinations).
- `*.raw`, `*.log`: raw per-sample wall times and per-run logs; `base-sha.txt` / `head-sha.txt`: compared revisions.
