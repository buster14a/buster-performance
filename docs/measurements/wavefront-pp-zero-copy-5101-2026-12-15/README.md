# Wavefront zero-copy segmented PP (#5101) — 9700X measurements

- **Host:** `benchpress` (AMD Ryzen 7 9700X, CPU 2, SMT sibling offline, pinned under `exclusive.sh`)
- **Toolchain:** staged `clang` 23.1.4 (`-O3 -march=znver5 -fno-strict-aliasing`)
- **Baseline:** `origin/main` at `7e7f9305d` (after #5174)
- **Head:** `4768ba38d` (wavefront: zero-copy segmented PP expansion to tile (#5101))
- **Verification:** `wf_gates` **9/9 PASS** on the committed tree (`final_wf_gates.txt`, 38.51s: build, self, tile, ctest 220/220, sqlite sys0+cli14, lua 33u, musl 1336/1336, rad 5/5 + 8/8, san ASan+UBSan+labels). Bit-identical `.o` vs base on `sqlite3.c`, `shell.c`, `raddbg_main.c`, `radbin_main.c`, `lnk.c`, and head `--wf-pipe` == base on `sqlite3.c`.

## What landed

Single-pass raw→tile expansion replaces Phase 1 compaction + Phase 2 whole-tail double-buffer copy + Phase 3 swap/copyback:

- Lex/intern into a 4K-token L1D raw sub-tile (`tile->buf1_*`), expand directly into `tile->kind/data[fill..]` (`wf_pp_expand_raw_to_tile`, 4,172 B). Deferred unclosed invocations stay in the raw buffer and resume without re-lexing; spill overflow goes to `pp_spill` as before.
- Hot lanes from one 8-byte `mac_fast` load (tags 1–7): empty/single, func-empty, func_d1b, object-flat, plus new tag-7 1-param 2-token prefix burst. `inv_soff` resolution and deferred-line bookkeeping are slow-path only; `cached_gen == 0` short-circuits plan revalidation.
- Deleted `wf_pp_expand_tile_slow_cold` (13,140 B in the final build; 12,759 B at issue profiling) and `wf_pp_expand_tile_phase2_cold` (was 13,007 B at profiling; 5,381 B after the direct-to-tile intermediate). Remaining large PP functions are unchanged: `wf_pp_expand_stream_cold` 15,078 B, `wf_pp_phase2_slow_stop_cold` 13,842 B, `wf_pp_try_flatten_func_cold` 9,400 B, `wf_pp_exec_paste_template_cold` 6,608 B (`nm -S`, `final_nm.txt`).

## Census (base, `--census`)

| Unit | Stops | empty | single | obj_plain | obj_flat | func_empty | burst | d1b | d2_plain | flat7 | flat8 | paste9 | slow |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3.c` | 27,209 | 849 | 12,614 | 242 | 1,752 | 2,251 | 0 | 5,407 | 1,769 | 562 | 552 | 893 | 191 |
| `shell.c` | 4,678 | 589 | 1,768 | 90 | 973 | 50 | 12 | 1 | 511 | 1 | 307 | 235 | 141 |
| `raddbg_main.c` | 299,128 | 1,385 | 79,029 | 983 | 26,360 | 77 | 146,844 | 1,129 | 32,059 | 1,112 | 6,000 | 1,946 | 2,204 |
| `radbin_main.c` | 20,616 | 466 | 4,170 | 755 | 6,269 | 63 | 12 | 462 | 3,769 | 291 | 2,468 | 1,093 | 798 |
| `lnk.c` | 24,963 | 473 | 5,822 | 777 | 6,513 | 63 | 14 | 887 | 4,859 | 426 | 3,010 | 1,036 | 1,079 |
| Lua (33u) | 9,235 | 240 | 1,351 | 563 | 1,653 | 39 | 0 | 450 | 833 | 289 | 1,535 | 311 | 641 |

Diagnostic probe (base): `sqlite3.c` Phase 2 processed 624,037 input tokens with 27,788 loop iterations (first-macro distribution 0:926, 1–8:11,544, 9–32:9,469, 33–63:3,169, 64:2,680); Phase 3 copyback moved 440,877 tokens in 230 calls. `raddbg_main.c`: 1,333,714 input tokens, copyback 1,115,293 tokens in 902 calls; `slow_stop` 46,549 calls of which ultra-fast 1/2-param lane 29,567 and Case E 2,204 (252,778 output tokens).

## 3-Placement Paired Cold `buster-wf-cc` (`wf_bench`, arm2e)

Interleaved round-by-round in fresh processes, medians of the round ratios (`final_paired.txt`):

| Corpus | Rounds | `p0` | `p1040` | `p2096` | Mean |
| --- | ---: | ---: | ---: | ---: | ---: |
| `sqlite3.c` | 15 | 0.9988 | 0.9942 | 0.9998 | **-0.24%** |
| `raddbg_main.c` | 5 | 0.9919 | 0.9927 | 0.9906 | **-0.83%** |
| `radbin_main.c` | 7 | 0.9914 | 0.9944 | 0.9927 | **-0.72%** |

## Stage counters (`--perf-stages`, arm2b PP code)

`sqlite3.c` (5 reps, 11,138 transitions): PP cycles `6.129 M -> 5.972 M` (-2.6%), PP L1D load misses `213.21 K -> 156.92 K` (**-26.4%**), PP instructions `12.689 M -> 12.614 M`. Total `LEX+INTERN+PP` cycles `19.787 M -> 19.767 M` (flat; the PP win is offset by stage-switch accounting).

`raddbg_main.c` (3 reps): PP cycles `32.678 M -> 33.165 M` (+1.5%), PP instructions `117.936 M -> 124.043 M`, PP L1D misses `958.05 K -> 858.54 K` (-10.4%). Cold paired compiles above still win on RAD (-0.83%): the raw sub-tile caps fault counts (base 4,484–4,486 → head 4,164–4,167 faults per process) and stage counters alone overstate the cost.

## Honest scope vs the issue targets

The whole-tile copy and the 50 KB four-function tile engine are gone, and sqlite PP L1D misses fall by a quarter. The issue's PP cycle targets (`sqlite3.c` 6.52 M → ≤2.5–3.0 M, `raddbg_main.c` 33.16 M → ≤15–18 M) are **not** met: the remaining hot cost is `wf_pp_expand_stream_cold` (Prosser, Case E segments: 191 stops / 3,914 tokens on sqlite, 2,204 / 252,778 on raddbg), `wf_pp_phase2_slow_stop_cold` dispatch, and `wf_pp_try_flatten_func_cold` first-use classification. Replacing those with the proposed <6 KB template-bytecode engine remains open under #5101; this PR is Part of #5101, not its completion. Sub-tiling to 4K raw tokens is included (larger caps regress RAD cold compiles by +1–3.7% with more faults and no stage win; see `final_notes.txt`).

## Refuted directions measured on the 9700X

1. **Direct-to-tile snapshot only (`rem_in <= split_w`) without sub-tiling:** sqlite PP stages flat (+2.7% cycles, +23.8 K branch misses), RAD PP -1.3% cycles but +34.6 K misses. The Phase 3 copyback it removes (440 K / 1.1 M tokens) was mostly L2-hot and cheaper than the extra dispatch it kept. Sub-tiling is what pays.
2. **4K sub-tiles without shrinking the raw kind-buffer populate:** raddbg cold +3.1 to +3.7% (faults 4,921 vs base 4,484). Shrinking the populate to the 4K staging actually touched (head faults 4,164) turns it into -0.8%.
3. **Speculative whole-64-token stores with in-block macro handling:** sqlite PP branch misses +23.8 K. Restoring one speculative store per 64-token group with commit-only-prefix fixed it.
4. **Per-stop tag-7 inline without a register burst loop:** raddbg PP +4.1 M cycles. The outlined `wf_pp_tag7_burst_cold` (gap bridging over ≤8 plain/single tokens, as Phase 1 did) recovers it.

## Files

- `final_wf_gates.txt`: 9/9 `wf_gates` run log on committed head `4768ba38d`
- `final_paired.txt`: 3-placement paired cold `wf_bench` (sqlite3, raddbg, radbin)
- `final_perf_stages.txt`: `--perf-stages` base vs head (sqlite3, raddbg)
- `final_nm.txt`: `nm -S` PP function sizes, base vs head
- `final_notes.txt`: census, probe and refuted-direction details
