# Wavefront #5615 ordinary C `.eh_frame` 1% gate (9700X, 2026-12-21)

- **Issue:** [buster14a/buster#5615](https://github.com/buster14a/buster/issues/5615)
- **Base (`origin/main`):** `a836567588e7a731d50165dfbaa16e4723c20c08`
- **Candidate:** `954f369c1bcb049e14ef5cb50d7cc6fa37b69f0b` (`opencode-deepseek-max/5615-unwind-interoperability`)
- **Host:** `benchpress` — AMD Ryzen 7 9700X, CPU 2 pinned, SMT sibling offline, per-run `~/buster-fast-bench/exclusive.sh` lock
- **Toolchain:** `clang version 23.1.4 (https://github.com/llvm/llvm-project 7a941dfb2877a0b8cf30323fefa85ad019e0b0f5)` (`clang -O3 -march=znver5 -fno-strict-aliasing -DNDEBUG`)
- **Method:** `wf_bench --cpu 2 --reps 49 --repeat 2 --sibling-max 1 --raw ... --pair`, 49 paired rounds per cell, placements `WF_PAD_BYTES=0/512/1024`, orders `aa/ab/ba`, corpora `sqlite3.c` and `shell.c`; `gate_check.py` takes the 95% bootstrap interval over round ratios (2,500 resamples).

## Gate verdict

```text
sqlite3 A/A lower -0.162% upper +0.118% within gate
sqlite3 A/B & B/A lower -0.037% upper +0.729% within gate
shell A/A lower -0.292% upper +0.278% within gate
shell A/B & B/A lower -0.221% upper +0.653% within gate
gate_check.py exit 0
```

## Paired wall-time medians (after-itself state; 49 rounds)

| corpus | pad | order | base ms | candidate ms | median % | 95% lo % | 95% hi % |
|---|---:|---|---:|---:|---:|---:|---:|
| sqlite3 | 0 | ab | 9.175 | 9.217 | +0.457 | +0.425 | +0.550 |
| sqlite3 | 0 | ba | 9.215 | 9.270 | +0.552 | +0.358 | +0.729 |
| sqlite3 | 512 | ab | 9.194 | 9.233 | +0.354 | +0.287 | +0.537 |
| sqlite3 | 512 | ba | 9.193 | 9.229 | +0.473 | +0.353 | +0.577 |
| sqlite3 | 1024 | ab | 9.164 | 9.198 | +0.406 | +0.362 | +0.460 |
| sqlite3 | 1024 | ba | 9.155 | 9.201 | +0.540 | +0.438 | +0.628 |
| shell | 0 | ab | 3.305 | 3.321 | +0.543 | +0.400 | +0.631 |
| shell | 0 | ba | 3.308 | 3.323 | +0.477 | +0.343 | +0.653 |
| shell | 512 | ab | 3.310 | 3.316 | +0.170 | +0.054 | +0.226 |
| shell | 512 | ba | 3.310 | 3.319 | +0.303 | +0.166 | +0.467 |
| shell | 1024 | ab | 3.308 | 3.308 | -0.018 | -0.152 | +0.041 |
| shell | 1024 | ba | 3.307 | 3.308 | +0.080 | -0.017 | +0.158 |

## A/A controls

| corpus | pad | order | state | median % | 95% lo % | 95% hi % |
|---|---:|---|---|---:|---:|---:|
| sqlite3 | 0 | aa | self | +0.009 | -0.093 | +0.118 |
| sqlite3 | 0 | aa | other | +0.021 | -0.103 | +0.109 |
| sqlite3 | 512 | aa | self | -0.001 | -0.109 | +0.060 |
| sqlite3 | 512 | aa | other | -0.112 | -0.162 | -0.024 |
| sqlite3 | 1024 | aa | self | -0.083 | -0.144 | +0.103 |
| sqlite3 | 1024 | aa | other | +0.010 | -0.114 | +0.103 |
| shell | 0 | aa | self | -0.123 | -0.292 | +0.120 |
| shell | 0 | aa | other | +0.128 | -0.058 | +0.278 |
| shell | 512 | aa | self | -0.084 | -0.201 | +0.033 |
| shell | 512 | aa | other | -0.091 | -0.207 | +0.061 |
| shell | 1024 | aa | self | -0.036 | -0.124 | +0.080 |
| shell | 1024 | aa | other | +0.067 | -0.033 | +0.167 |

## Object-size and layout effects

- Emitted `.eh_frame` + `.rela.eh_frame` add one CIE plus a 28/28/32/32/36/36-byte FDE and a 24-byte `R_X86_64_PC32` relocation per ordinary function: `shell.o` 583,936 -> 615,632 B (+31,696 B); `sqlite3.o` 1,463,440 -> 1,612,992 B (+149,552 B).
- Hot addresses (`wf_lower_function_body_fast`, `wf_eval_expr`, `wf_encode_flush`, `wf_pp_expand_raw_to_tile`, `wf_lex_tile_core`) and `.bss` are identical between base `a-0` and candidate `b-0`; FDE templates/constants live in `.rodata.wf_eh` and helpers in `.text.wf_eh`.
- Passed local `wf_gates --only self` (build + value fixtures including `unwind.c`/`unwind_main.cpp`, `readelf --debug-dump=frames`, driver fixtures), `style check`, `single_return check`, and DCO audit.

## Files

- `measure.sh`, `gate_check.py`, `toolchain.txt`, `outcomes.tsv`, `finished`: exact gate harness and receipt.
- `gate-summary.tsv`: all 72 computed rows (18 cells x 4 corpus/state/order combinations).
- `*.raw`, `*.log`: raw per-sample wall times and per-run logs; `base-sha.txt` / `head-sha.txt`: compared revisions.
