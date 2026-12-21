# Wavefront: the 9700X's cycles per removed register save, restore or reload (#5746)

Experiment for [buster#5746](https://github.com/buster14a/buster/issues/5746), part of #4961, after the
state-placement study `wavefront-state-placement-2026-12-21`. The arms differ only in the clang calling-convention
attributes of `src/buster/compiler/c_wavefront*.c`, plus `-mllvm -enable-ipra`; the trampoline fix
(`wf_cc_start_glibc` calls the naked `wf_cc_enter_glibc` through a volatile pointer) is in every arm. Host:
`benchpress` (Ryzen 7 9700X), kernel 6.18.50-2-lts, CPU 2 (its SMT sibling offline), CI clang 23.1.4
(`efdd1db…`), one `exclusive.sh` grant per build, perf run and pair run.

Base tree: buster `9a758c7f4` (origin/main at session start), with `tools/wavefront/wf_cc_start.c`'s trampoline
fix applied to all arms. Corpus: `/var/lib/buster-9700x/corpora/preprocessor-391e729af658` (SQLite 3.53.2,
musl 1.2.5); the musl batch is the 1,336-unit `wavefront` corpus command. Inputs are the `9700x.yml` wavefront
commands (`sqlite3.c` and `shell.c` with `-w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I…/sqlite`;
the musl batch with `-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700` and the corpus include paths).
The absolute instruction counts therefore differ from #5687's hermetic-header trace (103.9 M against 96.1 M on
`sqlite3.c`); the arm deltas are the same 1–4%.

## Arms and builds

| arm | what it is |
|---|---|
| `today` | base tree, no calling-convention changes, no IPRA |
| `ipra` | base tree + `-mllvm -enable-ipra` (and the trampoline fix) |
| `none` | `ipra` + `preserve_none` on the ten warm/hot section macros and the four declaration groups of `blunt-preserve-none.diff` |
| `cut` | `ipra` + `preserve_none` on the 197 functions selected by the study's per-register min-cut (`mark.py`, 8 driver/start functions left alone) |
| `most` | `ipra` + `preserve_most` on the same ten macros as `none` |
| `none2`, `cut2`, `most2` | repeat arms with the four `.text.wf_hot_be` functions (`wf_eval_expr`, `wf_eval_direct_call_hot`, `wf_lower_function_body_fast`, `wf_lower_function`) left out of the attribute change |

All arms were built from source copies of the same tree with the same compile line:
`clang -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -DBUSTER_WF_HOT_PAD_BYTES=$pad -Isrc`
(`-S`, then reorder, then `-c`) and linked `clang -static -Wl,--wrap=__register_frame_info
-Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start`. The three placements of #5237 are
`BUSTER_WF_HOT_PAD_BYTES = 0, 16, 1040` with no `wf_pad.o`. `scripts/reorder.py` restores the baseline function
order in clang's `-S` output because `-enable-ipra` emits functions in call-graph-bottom-up order; all function
symbols have the same section, address and size as a direct non-IPRA compile (checked on `today` p1040: all
sections except `.strtab`/`.symtab` and every symbol address/size equal). `wf_bench --check-placements` passed
for every arm's 0/16/1040 triplet (5/5 hot symbols have three distinct low-12 bits). The five arms' compiled
objects on `sqlite3.c`, `shell.c` and musl `vfprintf.c` are byte-identical to the baseline's:
`sqlite3.o 37e3f810…`, `shell.o 781387ec…`, `vfprintf.o 95915682…`.

## Method

Each measurement cell is one `perf stat -j -r 51` on a fresh copy of the arm's executable:

```text
cycles:u, instructions:u, branch-misses:u,
ic_tag_hit_miss.instruction_cache_miss:u, op_cache_hit_miss.op_cache_miss:u
```

All five events run at 100% without multiplexing. Copies are separate files on btrfs, collapsed into 2 MiB
folios with `MADV_COLLAPSE` (record #5789's protocol); each arm/placement has eight copies (two sets of four:
raw tags `h` and `j` in `results/`). The JSON files hold the mean over 51 same-binary runs; the tables below are
means over the eight copies. Lock grants were per cell, as the shared host rules ask. `wf_bench --pair` (five
arms, 21 rounds after warm-up, two runs an arm in a row, `after-itself` medians) and the repeat arms `k`
(four copies each) use the same builds. `scripts/` holds the harness as run; `patches/` holds the diffs.
All nine gates on the landed tree pass on `benchpress` with clang 23.1.4 (`scripts/gates_final.sh`,
`logs/gates/*.log`): build, self, tile, ctest 220/220, sqlite, lua 33, musl 1,336/1,336, rad 5/5 + 8/8, san
ASan+UBSan+labels. `style check` and `single_return check` also pass.
The unconfounded baseline's `.text.wf_hot_be` order equals today's, but the arm's code sizes and therefore its
in-section offsets differ; the L1I check below and the `none2`/`most2`/`cut2` repeat bound that effect.

## Results

Cycles less 30 cycles per mispredicted branch (`adj`) is the quantity fitted against `instructions:u` over
`ipra`, `none` and `most`. Tables show means over eight copies per cell.

### `sqlite3.c`

| placement | arm | instructions M | user cycles M | branch misses K | adj cycles M | L1I misses M | Op-Cache misses M |
|---|---:|---:|---:|---:|---:|---:|---:|
| p0 | today | 103.897 | 45.956 | 658.4 | 26.204 | 3.351 | 6.348 |
| p0 | ipra | 103.485 | 45.680 | 655.8 | 26.007 | 3.240 | 6.206 |
| p0 | none | 102.787 | 45.801 | 655.4 | 26.138 | 3.360 | 6.352 |
| p0 | cut | 102.852 | 45.938 | 658.8 | 26.174 | 3.445 | 6.284 |
| p0 | most | 107.190 | 46.477 | 657.8 | 26.741 | 3.273 | 6.193 |
| p0 | **slope** | | | | **0.157** | | |
| p16 | today | 103.897 | 46.190 | 663.8 | 26.275 | 3.459 | 6.129 |
| p16 | ipra | 103.485 | 45.706 | 654.1 | 26.085 | 3.349 | 6.114 |
| p16 | none | 102.787 | 45.957 | 655.8 | 26.284 | 3.459 | 6.378 |
| p16 | cut | 102.852 | 45.861 | 659.6 | 26.074 | 3.473 | 6.422 |
| p16 | most | 107.190 | 46.378 | 652.4 | 26.805 | 3.263 | 6.207 |
| p16 | **slope** | | | | **0.144** | | |
| p1040 | today | 103.897 | 46.042 | 656.8 | 26.338 | 3.464 | 6.092 |
| p1040 | ipra | 103.485 | 45.907 | 656.8 | 26.204 | 3.485 | 6.093 |
| p1040 | none | 102.787 | 46.034 | 656.2 | 26.350 | 3.552 | 6.364 |
| p1040 | cut | 102.852 | 46.055 | 659.5 | 26.270 | 3.635 | 6.412 |
| p1040 | most | 107.190 | 46.655 | 654.6 | 27.017 | 3.534 | 6.263 |
| p1040 | **slope** | | | | **0.174** | | |

Overall slope (three placements pooled): **0.158**.

### `shell.c`

| placement | arm | instructions M | user cycles M | branch misses K | adj cycles M | L1I misses M | Op-Cache misses M |
|---|---:|---:|---:|---:|---:|---:|---:|
| p0 | today | 37.179 | 16.052 | 218.0 | 9.512 | 1.641 | 2.681 |
| p0 | ipra | 36.975 | 15.987 | 217.6 | 9.458 | 1.591 | 2.661 |
| p0 | none | 36.706 | 15.976 | 217.0 | 9.465 | 1.665 | 2.690 |
| p0 | cut | 36.720 | 16.004 | 218.1 | 9.463 | 1.678 | 2.689 |
| p0 | most | 38.368 | 16.262 | 218.0 | 9.723 | 1.611 | 2.723 |
| p0 | **slope** | | | | **0.167** | | |
| p16 | today | 37.179 | 16.092 | 219.3 | 9.513 | 1.681 | 2.626 |
| p16 | ipra | 36.975 | 15.941 | 216.5 | 9.445 | 1.663 | 2.602 |
| p16 | none | 36.706 | 16.005 | 217.2 | 9.488 | 1.688 | 2.678 |
| p16 | cut | 36.720 | 16.029 | 219.3 | 9.451 | 1.698 | 2.737 |
| p16 | most | 38.368 | 16.213 | 216.3 | 9.724 | 1.590 | 2.677 |
| p16 | **slope** | | | | **0.161** | | |
| p1040 | today | 37.179 | 16.033 | 216.9 | 9.527 | 1.662 | 2.618 |
| p1040 | ipra | 36.975 | 15.951 | 216.9 | 9.444 | 1.631 | 2.600 |
| p1040 | none | 36.706 | 16.030 | 216.8 | 9.525 | 1.738 | 2.685 |
| p1040 | cut | 36.720 | 16.066 | 218.8 | 9.502 | 1.773 | 2.736 |
| p1040 | most | 38.368 | 16.306 | 217.2 | 9.788 | 1.681 | 2.688 |
| p1040 | **slope** | | | | **0.188** | | |

Overall slope: **0.172**.

### musl batch (1,336 units)

| placement | arm | instructions M | user cycles M | branch misses K | adj cycles M | L1I misses M | Op-Cache misses M |
|---|---:|---:|---:|---:|---:|---:|---:|
| p0 | today | 324.148 | 116.491 | 1063.6 | 84.585 | 15.302 | 22.750 |
| p0 | ipra | 322.920 | 116.676 | 1062.5 | 84.800 | 15.259 | 24.064 |
| p0 | none | 321.132 | 116.846 | 1069.8 | 84.752 | 15.770 | 23.330 |
| p0 | cut | 321.100 | 116.775 | 1060.4 | 84.964 | 15.649 | 23.177 |
| p0 | most | 330.523 | 117.653 | 1049.5 | 86.169 | 15.312 | 23.402 |
| p0 | **slope** | | | | **0.160** | | |
| p16 | today | 324.148 | 116.912 | 1077.9 | 84.575 | 15.572 | 22.869 |
| p16 | ipra | 322.920 | 116.354 | 1056.3 | 84.665 | 15.418 | 23.884 |
| p16 | none | 321.132 | 116.928 | 1076.0 | 84.649 | 15.852 | 23.558 |
| p16 | cut | 321.100 | 116.459 | 1063.8 | 84.547 | 15.533 | 23.021 |
| p16 | most | 330.523 | 118.276 | 1054.3 | 86.648 | 15.154 | 23.762 |
| p16 | **slope** | | | | **0.227** | | |
| p1040 | today | 324.148 | 116.574 | 1060.6 | 84.755 | 15.470 | 22.682 |
| p1040 | ipra | 322.920 | 116.828 | 1070.9 | 84.702 | 15.526 | 23.938 |
| p1040 | none | 321.132 | 116.868 | 1072.0 | 84.707 | 15.930 | 23.504 |
| p1040 | cut | 321.100 | 116.466 | 1059.8 | 84.672 | 15.614 | 22.960 |
| p1040 | most | 330.523 | 118.713 | 1059.7 | 86.922 | 15.552 | 23.827 |
| p1040 | **slope** | | | | **0.252** | | |

Overall slope: **0.213**.

## Slopes, order and the acceptance gates

| input | p0 slope | p16 slope | p1040 slope | pooled slope |
|---|---:|---:|---:|---:|
| `sqlite3.c` | 0.157 | 0.144 | 0.174 | **0.158** |
| `shell.c` | 0.167 | 0.161 | 0.188 | **0.172** |
| musl batch | 0.160 | 0.227 | 0.252 | **0.213** |

- **Accept slope >= 0.15 on at least two inputs:** met on all three inputs pooled (0.158, 0.172, 0.213) and at
  every placement on at least two inputs (p0 and p1040 on all three; p16 `shell.c` and musl). The measured
  exchange rate is 0.16–0.25 cycles per removed instruction, a little below the 0.21–0.27 front-end prediction
  and still above the 0.15 gate. On `sqlite3.c` the reachable 3 M instructions are worth ~0.47 M cycles (1.1%
  of 41.1 M at the #5687 baseline's scale, or 0.45 M) and the whole 14.2 M pool ~2.2 M (>=2.1 M).
- **L1I/Op-Cache confound:** across the three placements the mean L1I miss ratios between `ipra`, `none` and
  `most` are 1.03–1.04 (`sqlite3.c`), 1.04 (`shell.c`) and 1.03 (musl), Op-Cache 1.01–1.03; individual cells
  reach 1.06 on L1I, so the repeat with the four hot-back-end functions left out (`none2`, `cut2`, `most2`) was
  run. Its pooled slopes are **0.173** (`sqlite3.c`), **0.163** (`shell.c`) and **0.218** (musl); per-placement
  slopes are 0.183/0.158/0.178, 0.165/0.144/0.178 and 0.203/0.211/0.239. The slope survives the repeat; mean
  L1I ratios stay within 3.5% and Op-Cache within 3%. See `results/k-*.json`.
- **The three arms' order:** raw user cycles order `ipra < none < most` at all three placements on `sqlite3.c`
  and the musl batch; `shell.c` has `none` 0.011 M cycles below `ipra` at p0 (inside the copies' 0.067 M
  spread) and `ipra < none` at p16/p1040. After the 30-cycle misprediction subtraction the order is
  `ipra < none < most` at all three placements on `sqlite3.c` and `shell.c`; on musl `none` and `ipra` tie
  within 0.05 M cycles (0.02–0.06% of 84.8 M) with small flips by placement. `most` is uniformly 1.2–2.8%
  slower than `ipra`, and `none` is 0.1–0.4% slower than `ipra` on `sqlite3.c` despite 0.70 M fewer
  instructions (0.67%), so the `preserve_none` macro arm does not itself realize the predicted -0.15 M cycle
  gain on this tree: its removal of warm callee saves is offset by caller spills in the hot loops (the study's
  own losers list). The regression remains positive because `most` adds 3.7 M instructions at ~0.2 cycles each;
  `cut` selects the cheaper half of the pool.
- **`cut` holds on the 9700X:** `cut` removes 1.01% instructions on `sqlite3.c`, 1.23% on `shell.c` and 0.94%
  on the musl batch against `today`. `wf_bench --pair` after-itself wall ratios to `today` (five arms, 21
  rounds, same three placements):

| input | p0 | p16 | p1040 | mean |
|---|---:|---:|---:|---:|
| `sqlite3.c` | 0.9971 | 0.9924 | 0.9996 | **0.9964** |
| `shell.c` | 0.9959 | 0.9959 | 1.0009 | **0.9976** |
| musl batch | 0.9998 | 0.9981 | 1.0026 | **1.0002** |

  Perf adjusted cycles `cut` against `today` are -0.11%, -0.77%, -0.26% on `sqlite3.c` and -0.52%, -0.64%,
  -0.26% on `shell.c` at p0/p16/p1040; the musl batch is neutral within its 0.8 M copy spread (+0.45%, -0.03%,
  -0.10%). The same comparison with the **production** natural IPRA order (no assembly reorder) reads `cut /
  today` 1.0023, 0.9898, 0.9977 on `sqlite3.c`, 0.9989, 0.9910, 0.9967 on `shell.c` and 1.0012, 0.9951,
  1.0013 on musl (`natpairs/`): the improvement does not depend on the restored order, though the reordered
  builds are the ones the study's arms above measured. The trampoline fix is required for the IPRA builds;
  without it clang's IPRA assumes `wf_cc_enter_glibc` clobbers nothing and the first glibc call (e.g. `strtod`)
  miscompiles.

## Natural-order IPRA-only control (review follow-up on PR #5800)

The review asked for a natural-order control because the restored `ipra -> cut` wall pair was slower on
`sqlite3.c` (8.879 -> 8.898 ms etc.). The control was built from the same trees without `reorder.py`:
`base` (common tree, no IPRA), `ipra` (common + trampoline fix + `-mllvm -enable-ipra`, no annotations), and
`head` (the 197-annotation cut tree + IPRA). `wf_bench --pair` at 0/16/1040, 31 rounds (`scripts/pair_nat3.sh`,
`nat3pairs/`):

| input | `ipra/base` p0/p16/p1040 (mean) | `head/base` p0/p16/p1040 (mean) | `head/ipra` p0/p16/p1040 (mean) |
|---|---|---|---|
| `sqlite3.c` | 0.9991 / 0.9921 / 1.0004 (0.9972) | 0.9996 / 0.9894 / 1.0017 (0.9969) | 1.0004 / 0.9973 / 1.0012 (**0.9997**) |
| `shell.c` | 0.9985 / 0.9900 / 1.0021 (0.9969) | 0.9942 / 0.9885 / 1.0058 (0.9962) | 0.9958 / 0.9985 / 1.0036 (**0.9993**) |
| musl batch | 0.9965 / 0.9895 / 1.0095 (0.9985) | 1.0020 / 0.9921 / 1.0033 (0.9991) | 1.0055 / 1.0027 / 0.9939 (**1.0007**) |

The 197 annotations do not win over IPRA alone in natural order: head/ipra averages 0.9997, 0.9993 and
1.0007 (a +/-0.07% tie with mixed signs at the three placements). They were therefore **split out** of the
landed PR; the PR keeps the trampoline fix and `-mllvm -enable-ipra` only. `ipra/base` averages -0.28%, -0.31%
and -0.15% (mixed at p1040), so IPRA stays as the measured build flag. The annotation patches remain in
`patches/` for a future retry after the census/selection is revisited.

## Files

- `results/h-*.json`, `results/j-*.json`: eight-copy main arms; `results/k-*.json`: four-copy repeat arms.
- `pairs/*.txt`: five-arm `wf_bench --pair` summaries; `natpairs/*.txt`: natural-order cut against today;
  `nat3pairs/*.txt/.raw`: natural-order base/ipra/head control.
- `scripts/`: `build_hot_one.sh`, `reorder.py`, `perf_cell.sh`, `make_copies6.sh`, `make_copies8.sh`,
  `make_copies7.sh`, `run_pair.sh`, `pair_nat.sh`, `pair_nat3.sh`, `collapse.c`, `compile_units.sh`,
  `measure_vf_path.sh`, `gates_final.sh`, `lock.sh`.
- `patches/`: `ipra-trampoline.diff`, `blunt-preserve-none.diff`, `selected-by-cut.txt`, `mark.py`, and the
  `cut`/`none`/`most`/`cut2`/`none2`/`most2` source diffs against the common tree.
- `meta/binaries.sha256`, `meta/commits.txt`; gates logs in `logs/`.

---
Agent session: ses_d666e139cffeB7j32yFgwMfLeX (OpenCode session ID; no share URL is exposed)
Model: opencode-go / deepseek-v4.1-flash
