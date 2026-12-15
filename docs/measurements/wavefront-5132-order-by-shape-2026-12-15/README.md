# Wavefront #5132 before-building gate: order by shape on post-#5098 `main` (2026-12-15)

Before-building gate re-measurement for [buster14a/buster#5132](https://github.com/buster14a/buster/issues/5132) ("Wavefront: lower a tile's same-shaped statements together (order by shape)") on `main` @ `0bd3759e` (after #5098 compact op-cache-locked lowering core, #5100 vectorized lexer/directives, #5101 zero-copy segmented PP + template bytecode, #5105 direct mmap ELF emission, and #5182 single-return).

**Verdict: REFUTED on `0bd3759e`.** The before-building gate requires a gross saving of at least **6.0%** of `sqlite3.c` compile cycles and **3.0%** of `raddbg_main.c` compile cycles. On `0bd3759e`, the exact `#5132` sorted-order census measures **2.48%** (`1.109 M / 44.723 M`) on `sqlite3.c` and **0.40%** (`0.655 M / 163.203 M`) on `raddbg_main.c` — **lower** than the pre-#5098 baseline (`4.5%` and `1.0%`), not higher. Even under generous upper bounds (parser-role sort key, free contiguous pre-packing `WF_SU_PACK=1` to eliminate census-harness indirection, and `ALLOW_SLOTS=1` to include scratch frame-slot allocations), the gross saving reaches at most **4.36%** on `sqlite3.c` and **1.21%** on `raddbg_main.c`, still far short of the gate before paying any pre-test, recording, sorting, binding-restore, or micro-op stitching machinery.

## Environment and verification

- **Host:** `benchpress`, AMD Ryzen 7 9700X, Linux `6.18.50-2-lts`, pinned to CPU 2 (`taskset -c 2`, SMT sibling offline), every build and run under `~/buster-fast-bench/exclusive.sh` (`9700x/*before*.txt` / `after.txt` show load `0.11–0.33`, 0% other CPU activity).
- **Toolchain:** staged Clang `23.1.4` (`-O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror`).
- **Base:** `buster14a/buster` `main` @ `0bd3759e`.
- **Instrumentation:** `patch/sort-census-on-0bd3759e.patch` ports `#5132`'s `c_wavefront_sort_census.h` onto the post-#5098 `WfEngine` (`expr_end`, `tok_kind`/`tok_data`, `fn_used_callee`, `fn_va_save_slot`, `emitting_deferred` guard) and adds:
  - an exclusion-reason and `cls_k` breakdown (first pass only; zero effect on timed re-lowering passes);
  - extra sort keys: `r` (parser-role classes + binding classes), `w` (within-function `roles+class`, zero cross-function switches), `b` (realizable 12-bit counting-sort bucket);
  - `WF_SU_ALLOW_SLOTS=1` (upper bound also allowing units whose only extra state change is `fn_next_slot` scratch spills);
  - `WF_SU_PACK=1` (copies sorted `jobs`/`stamps` into contiguous arrays outside the counter window to separate census-harness indirection from compiler `tile`/`binds`/`member_l1` locality);
  - `WF_SU_CTR_GROUP=0|1|2` (non-multiplexed 4-event hardware counter groups matching `--perf-stages`: HW core, L1/TLB caches, and Zen 5 raw `OC_MISS`/`FE_NOOP`/`BE_STAL`/`RETOPS`).
- **Exactness:** `sqlite3.o`, `shell.o`, and `raddbg_main.o` are bit-identical between `buster-wf-plain` and `buster-wf-sort` (including `WF_SU_PACK=1 WF_SU_ALLOW_SLOTS=1 WF_SU_PASSES=r`); `0` unreliable counter reads and `0` units that failed to replay cleanly across all runs (`9700x/cmp.txt`, `9700x/hashes-and-toolchain.txt`).

## Baseline on `main` @ `0bd3759e` (`--perf-stages`)

| Corpus | `uninstrumented_ref` cycles (ms) | `FUNC_BODY` cycles | `FUNC_BODY` insns (IPC) | `FUNC_BODY` bmiss | `FUNC_BODY` L1I misses | `FUNC_BODY` OC misses |
|---|---:|---:|---:|---:|---:|---:|
| `sqlite3.c` (5 reps) | `44.723 M` (8.389 ms) | `22.057 M` | `47.285 M` (2.14) | `404.2 K` | `221.3 K` | `3.883 M` |
| `shell.c` (5 reps) | `14.833 M` (2.851 ms) | `6.193 M` | `15.046 M` (2.43) | `99.0 K` | `72.0 K` | `1.220 M` |
| `raddbg_main.c` (3 reps) | `163.203 M` (30.442 ms) | `64.069 M` | `199.961 M` (3.12) | `715.7 K` | `759.8 K` | `12.207 M` |

Compared to pre-#5098 `ff439ad1f` (`sqlite3.c` 48.986 M total / 24.964 M body / 471.8 K L1I / 6.941 M OC), `.text.wf_hot_be` is now 10.02 KB op-cache-locked, halving `FUNC_BODY` L1I misses and cutting OC misses by 44%.

## Gate 1: Strict `#5132` sorted-order census (exact original eligibility, indirect `perm[i]`)

One order per process, medians of 5 runs (`sqlite3.c`) or 3 (`shell.c`, `raddbg_main.c`). Counters cover only the re-lowering loop (`analysis/summary.txt`).

| Corpus (movable ticks share) | Pass | Cycles | Range | Insns | Bmiss | cyc / `o` | Gross saving | % of compile | % of `FUNC_BODY` | cyc / bmiss | `fn_sw` |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| **`sqlite3.c`** | `o` source order | `11.417 M` | 11.374–11.515 | `30.227 M` | `198.7 K` | 1.000 | — | — | — | — | 2,518 |
| 37,796 u (51.2%) | `h` shuffled | `13.946 M` | 13.879–14.148 | `31.053 M` | `220.4 K` | 1.222 | `-2.529 M` | `-5.65%` | `-11.47%` | — | 35,277 |
| | `s` sorted by kinds | `10.314 M` | 10.249–10.482 | `30.714 M` | `147.7 K` | 0.903 | `+1.103 M` | `+2.47%` | `+5.00%` | 21.6 | 21,933 |
| | `c` sorted kinds+class | `10.308 M` | 10.233–10.391 | `30.750 M` | `144.4 K` | 0.903 | **`+1.109 M`** | **`+2.48%`** | `+5.03%` | 20.4 | 23,339 |
| | `l` sorted length+kinds | `10.903 M` | 10.864–11.015 | `30.727 M` | `162.3 K` | 0.955 | `+0.514 M` | `+1.15%` | `+2.33%` | 14.1 | 22,386 |
| | `r` sorted roles+class | `10.192 M` | 10.065–10.218 | `30.742 M` | `141.7 K` | 0.893 | **`+1.225 M`** | **`+2.74%`** | `+5.55%` | 21.5 | 23,031 |
| | `w` within-fn roles+cls | `11.056 M` | 11.046–11.071 | `30.227 M` | `180.3 K` | 0.968 | `+0.361 M` | `+0.81%` | `+1.64%` | 19.6 | 2,518 |
| | `b` bucket 12-bit | `10.726 M` | 10.687–10.730 | `30.556 M` | `162.7 K` | 0.939 | `+0.691 M` | `+1.55%` | `+3.13%` | 19.2 | 15,558 |
| **`shell.c`** | `o` source order | `2.432 M` | 2.430–2.439 | `7.846 M` | `37.3 K` | 1.000 | — | — | — | — | 511 |
| 6,933 u (38.8%) | `h` shuffled | `2.988 M` | 2.985–2.992 | `7.990 M` | `44.1 K` | 1.229 | `-0.556 M` | `-3.75%` | `-8.98%` | — | 6,290 |
| | `c` sorted kinds+class | `2.240 M` | 2.236–2.242 | `7.930 M` | `28.3 K` | 0.921 | `+0.192 M` | `+1.29%` | `+3.10%` | 21.3 | 3,859 |
| | `r` sorted roles+class | `2.221 M` | 2.215–2.245 | `7.928 M` | `27.8 K` | 0.913 | `+0.211 M` | `+1.42%` | `+3.41%` | 22.2 | 3,796 |
| | `w` within-fn roles+cls | `2.399 M` | 2.370–2.425 | `7.846 M` | `35.0 K` | 0.986 | `+0.033 M` | `+0.22%` | `+0.53%` | 14.3 | 511 |
| | `b` bucket 12-bit | `2.301 M` | 2.301–2.314 | `7.901 M` | `30.9 K` | 0.946 | `+0.131 M` | `+0.88%` | `+2.12%` | 20.5 | 2,716 |
| **`raddbg_main.c`** | `o` source order | `11.137 M` | 11.067–11.220 | `38.054 M` | `154.4 K` | 1.000 | — | — | — | — | 3,057 |
| 35,964 u (17.1%) | `h` shuffled | `14.387 M` | 14.365–14.414 | `38.715 M` | `198.9 K` | 1.292 | `-3.250 M` | `-1.99%` | `-5.07%` | — | 29,215 |
| | `c` sorted kinds+class | `10.482 M` | 10.449–10.493 | `38.355 M` | `123.6 K` | 0.941 | **`+0.655 M`** | **`+0.40%`** | `+1.02%` | 21.3 | 15,160 |
| | `r` sorted roles+class | `10.471 M` | 10.445–10.472 | `38.349 M` | `123.1 K` | 0.940 | **`+0.666 M`** | **`+0.41%`** | `+1.04%` | 21.3 | 14,925 |
| | `w` within-fn roles+cls | `10.913 M` | 10.905–11.011 | `38.053 M` | `142.0 K` | 0.980 | `+0.224 M` | `+0.14%` | `+0.35%` | 18.1 | 3,057 |
| | `b` bucket 12-bit | `10.661 M` | 10.661–10.776 | `38.260 M` | `133.0 K` | 0.957 | `+0.476 M` | `+0.29%` | `+0.74%` | 22.2 | 11,330 |

## Upper-bound checks (`WF_SU_PACK=1` and `WF_SU_ALLOW_SLOTS=1`) and Zen 5 hardware-counter root cause

To check whether (a) census-harness random indirection through `jobs[perm[i]]`/`stamps[]` or (b) exclusion of units allocating scratch `fn_next_slot` temporaries (`17.7%` of `sqlite3.c` unit ticks, `29.9%` of `raddbg_main.c`) hid a larger saving, we measured both `WF_SU_PACK=1` (free contiguous pre-packing of sorted `jobs` and `stamps` outside the counter window) and `WF_SU_ALLOW_SLOTS=1` (raising movable coverage to `62.3%` on `sqlite3.c` and `35.4%` on `raddbg_main.c`), alongside L1/TLB and Zen 5 Op-Cache / `FE_NOOP` / `BE_STAL` counter groups:

| Corpus & mode | Pass | Cycles | Gross saving | % of compile | Bmiss | cyc / bmiss | L1D misses | L1I misses | OC misses | `FE_NOOP` | `BE_STAL` |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| **`sqlite3.c`**, strict, indirect | `o` | `11.417 M` | — | — | `198.7 K` | — | `162.6 K` | `23.5 K` | `0.882 M` | `41.21 M` | `5.41 M` |
| | `c` | `10.308 M` | `+1.109 M` | `+2.48%` | `144.4 K` | 20.4 | `278.8 K` | `19.0 K` | `0.617 M` | `29.53 M` | `11.67 M` |
| | `w` (within-fn) | `11.056 M` | `+0.361 M` | `+0.81%` | `180.3 K` | 19.6 | `168.1 K` | `23.9 K` | `0.848 M` | `38.65 M` | `7.36 M` |
| **`sqlite3.c`**, strict, `PACK=1` | `o` | `11.148 M` | — | — | `199.8 K` | — | `159.8 K` | `24.6 K` | `0.863 M` | `41.65 M` | `4.49 M` |
| | `c` | `9.507 M` | `+1.641 M` | `+3.67%` | `142.4 K` | 28.6 | `221.3 K` | `18.3 K` | `0.598 M` | `28.45 M` | `9.12 M` |
| | `r` | `9.458 M` | `+1.690 M` | `+3.78%` | `141.1 K` | 28.8 | `221.2 K` | `18.1 K` | `0.587 M` | `28.21 M` | `8.99 M` |
| **`sqlite3.c`**, `ALLOW_SLOTS=1`, `PACK=1` | `o` | `13.569 M` | — | — | `241.7 K` | — | `174.3 K` | `37.4 K` | `1.187 M` | `52.27 M` | `5.18 M` |
| 40,376 u (62.3%) | `c` | `11.618 M` | **`+1.951 M`** | **`+4.36%`** | `178.2 K` | 30.7 | `250.7 K` | `26.3 K` | `0.803 M` | `36.86 M` | `9.59 M` |
| | `r` | `11.637 M` | `+1.932 M` | `+4.32%` | `178.5 K` | 30.6 | `250.6 K` | `26.0 K` | `0.797 M` | `36.87 M` | `9.80 M` |
| **`raddbg_main.c`**, strict, indirect | `o` | `11.137 M` | — | — | `154.4 K` | — | `211.8 K` | `35.2 K` | `0.939 M` | `34.84 M` | `7.80 M` |
| | `c` | `10.482 M` | `+0.655 M` | `+0.40%` | `123.6 K` | 21.3 | `285.4 K` | `25.4 K` | `0.671 M` | `26.29 M` | `12.77 M` |
| **`raddbg_main.c`**, strict, `PACK=1` | `o` | `10.950 M` | — | — | `156.3 K` | — | `209.6 K` | `35.3 K` | `0.924 M` | `34.97 M` | `6.86 M` |
| | `c` | `10.001 M` | `+0.949 M` | `+0.58%` | `123.3 K` | 28.8 | `235.4 K` | `24.6 K` | `0.654 M` | `25.68 M` | `10.68 M` |
| | `r` | `9.937 M` | `+1.013 M` | `+0.62%` | `122.1 K` | 29.6 | `235.0 K` | `24.5 K` | `0.652 M` | `25.39 M` | `10.48 M` |
| **`raddbg_main.c`**, `ALLOW_SLOTS=1`, `PACK=1` | `o` | `23.152 M` | — | — | `255.8 K` | — | `355.7 K` | `107.5 K` | `2.708 M` | `74.70 M` | `15.05 M` |
| 43,954 u (35.4%) | `c` | `21.260 M` | `+1.892 M` | `+1.16%` | `214.4 K` | 45.7 | `410.8 K` | `58.4 K` | `1.840 M` | `55.35 M` | `21.38 M` |
| | `r` | `21.178 M` | **`+1.974 M`** | **`+1.21%`** | `211.4 K` | 44.5 | `410.1 K` | `59.7 K` | `1.831 M` | `54.97 M` | `21.44 M` |

### Three microarchitectural reasons the saving shrank after `#5098`

1. **`#5098` already eliminated the L1I/Op-Cache thrashing that sorting used to rescue.** Before `#5098`, `.text.wf_hot_be` + `.text.wf_warm_be` was ~65 KB (~2× Zen 5's 32 KB L1I), so grouping same-shaped statements rescued both branch prediction and instruction fetch (`40.5–58.5 cycles` saved per avoided mispredict). On `#5098`'s 10.02 KB op-cache-locked core, movable-unit L1I misses are already tiny (`24.6 K -> 18.3 K` on `sqlite3.c`), dropping the return per avoided mispredict to `20–21` cycles (indirect) or `28.6–29.6` cycles (`PACK=1`).
2. **Cross-function sorting destroys L1D locality and doubles backend stalls (`BE_STAL`).** Even with `WF_SU_PACK=1` (zero harness indirection), jumping across 23 K functions per tile raises compiler `L1D_ms` by `+61.5 K` (`+38.5%`, `159.8 K -> 221.3 K`) and **more than doubles** `BE_STAL` (`4.49 M -> 9.12 M`, `+4.64 M` slots) on `sqlite3.c` (and `+3.83 M` `BE_STAL` slots on `raddbg_main.c`) due to non-sequential `tile->kind`/`tile->data` reads and thrashing `binds[]`/`member_l1`. Sorting only within each function (`w`) preserves L1D locality (`162.6 K -> 168.1 K`) and zero `fn_sw` overhead, but shapes do not repeat enough inside one function (`+0.81%` on `sqlite3.c`, `+0.14%` on `raddbg_main.c`).
3. **Non-movable structural units dominate RAD and cap coverage.** On `raddbg_main.c`, `45.8%` of depth-1 unit ticks are non-movable statement heads (`29.9%` local declarations, `6.3%` `}`, `6.3%` `for` heads, `3.3%` `switch`/`case`/labels/other), plus `8.8%` `rodata` string/const literals, `5.7%` `data`/`bss`/`reloc`, `2.9%` braceless single-statement control bodies, and `1.4%` first symbol references. A realizable 12-bit counting-sort bucket (`b`) saves only `0.691 M` (`1.55%`) on `sqlite3.c` and `0.476 M` (`0.29%`) on `raddbg_main.c` — less than the estimated `~1.0–1.4 M` cycles of pre-test, snapshot, sort, restore, and stitch machinery (not counting hot-loop L1I/OC code-size cost inside `.text.wf_hot_be`).

## Synthetic 3-order benchmark on `0bd3759e` (48,000 statements, 20 shapes)

Same generator (`synth_gen.py 400 120`) as `wavefront-4961-body-shapes-2026-12-14`:

| Order | Total compile cycles (ms) | `FUNC_BODY` cycles | `FUNC_BODY` insns (IPC) | `FUNC_BODY` bmiss | `FUNC_BODY` L1I misses | `FUNC_BODY` OC misses |
|---|---:|---:|---:|---:|---:|---:|
| one shape a function (`sorted`) | `7.129 M` (1.356 ms) | `4.186 M` | `29.116 M` (6.96) | `9.48 K` | `2.45 K` | `0.194 M` |
| runs of six (`grouped`) | `7.204 M` (1.353 ms) | `4.579 M` | `29.116 M` (6.36) | `15.83 K` | `5.80 K` | `0.234 M` |
| `shuffled` | `9.808 M` (1.824 ms) | `7.015 M` | `29.116 M` (4.15) | `95.08 K` | `5.25 K` | `0.275 M` |

Note that even in the synthetic `shuffled` case, `#5098` cut `FUNC_BODY` L1I misses **8.8×** (`46.3 K -> 5.25 K`) and raised `sorted` IPC from `5.44` to `6.96`.

## Files

- `9700x/stages_{sqlite,shell,raddbg}_plain.txt`, `stages_before_after.txt`: baseline `--perf-stages` on `0bd3759e`.
- `9700x/strict.log`, `slots.log`, `l1_oc.log`, `pack.log`: verbatim per-run census outputs with `before.txt`/`after.txt` host-quietness logs.
- `9700x/synth_stages_{sorted,grouped,shuffled}.txt`, `synth_before_after.txt`: synthetic 3-order `--perf-stages 7` receipts.
- `9700x/cmp.txt`, `hashes-and-toolchain.txt`: bit-identical `.o` receipts, toolchain version, and input/binary SHA-256 hashes.
- `patch/sort-census-on-0bd3759e.patch`: exact census instrumentation patch against `0bd3759e`.
- `scripts/run_census.sh`, `scripts/run_census_v2.sh`, `scripts/analyze.py`, `analysis/summary.txt`: runner scripts and machine-verified summary tables.

---
Agent session: 4e4bf207-1e9a-4a3c-a69b-233a10430094 (Google Antigravity conversation ID; no share URL is exposed)
Model: Google Antigravity (exact model identifier not exposed to the session)
