# Wavefront #5321 & #5287 Pre-Build Codegen Census (2026-12-17)

Measurement-only pre-build census on `benchpress` (AMD Ryzen 7 9700X, CPU 2 pinned, SMT sibling `cpu10` offline, per-command `exclusive.sh`, zero sysfs changes) against `buster14a/buster` `origin/main` at commit `e994f0063e567c44ce8ab0da8df041ca8ed90134` (post-#5356 `rep stosq` for `>= 512 B` local zero-inits). Zero production files in `buster14a/buster` were modified; all probes ran from a disposable copy under `~/buster-fast-bench/census-5321-5287/` and produced **100% SHA-256 byte-identical `.o` outputs** vs stock `main` on all 7 corpora (`1,374` TUs) plus `sqlite3_st`, with **100.00% `perf` running share** on all 16 `perf stat` captures and **0-byte `.text` reconciliation** between the exact `WfMop` stream and emitted `.text` bytes across every single unit.

- Issues: [buster14a/buster#5321](https://github.com/buster14a/buster/issues/5321), [buster14a/buster#5287](https://github.com/buster14a/buster/issues/5287)
- All tables below are generated directly from `raw/` by [`scripts/wf_census_tables.c`](scripts/wf_census_tables.c) (`./wf_census_tables raw/`).

---

## Executive Verdicts

| Issue | Proposal | Decision Gate | Measured Result (All 7 Corpora + Hot Loops) | Verdict |
| --- | --- | --- | --- | --- |
| **#5321** | Zero-IR 4-mop sliding peephole + 16-entry BB frame-slot cache in `wf_encode_flush` | **GO** iff residual (post-#5239/#5300/#5302) eliminable mops `>= 8%` on `>= 2` corpora, OR `>= 10%` in SQLite/Lua hot loops | **0 / 7** corpora reach `>= 8%`: Win4 direct `1.44%–2.14%` (`1.63%` total); BB16 direct `2.36%–4.01%` (`3.07%` total); BB16+chained `2.52%–4.93%` (`3.75%` total); static loops `2.77%–4.99%`. Dynamic `perf` cycles: SQLite `speedtest1` `2.58%` (`sqlite3VdbeExec` `1.14%`); Lua 5-script suite `4.31%` (`luaV_execute` `5.42%`) | **NO-GO** |
| **#5287** | Host-native `-march=znver5` AVX-512 codegen for 16–511 B struct copies & local zero-inits (post-#5356) | **GO** iff 16–511 B copies + zero-inits are `>= 3%` of `.text` OR `>= 2%` of total mops on `>= 2` corpora | **4 / 7** corpora pass **BOTH** gates: `raddbg` `12.18%m / 13.46%B`, `lnk` `10.53%m / 11.16%B`, `radbin` `9.75%m / 10.71%B`, `musl` `3.21%m / 3.16%B` (`8.08%m / 9.14%B` across 7 corpora; `sqlite3`/`shell`/`lua` `0.06%–0.17%`). **Hybrid SSE2 (`16–24 B`) + AVX-512 (`25–64 B` copies, `25–511 B` zero-inits) + `rep movsb` (`>64 B` copies)** outperforms pure AVX-512 on both `.text` (`-6.05%` vs `-5.28%` on `raddbg`) and 8B-lane mops (`-5.58%` vs `-1.12%`) | **GO (hybrid design)** |

---

## Part A (#5321): Mop-Stream Redundancy Census (`wf_encode_flush`)

### Methodology & Exact Invalidation Rules

`scripts/probe.patch` adds an inert `-DBUSTER_WF_CENSUS_5321_5287=1` WFC1 binary recorder (zero glibc dependencies, raw syscalls compatible with `buster-wf-cc`'s `-static -Wl,-e,wf_cc_start`) that snapshots every flushed `WfMop` batch in `wf_encode_flush`, all function/local-slot metadata (`addr_taken`, nested/`for`-paren scope, stock callee-saved promotion, buffered prologue `#5302` state), and all raw/reloc bytes (suppressing speculative preamble captures around `c_wavefront.c:5938`). `scripts/wf_census_analyze.c` asserts exact **0-byte `.text` reconciliation** on every unit and evaluates:

1. **Rule 1 (`STORE_DISP [rbp-k], r -> LOAD_DISP r', [rbp-k]`):** Strictly invalidated at `WF_MOP_LABEL`, `WF_MOP_CALL_*`, `WF_MOP_RET`/`LEAVE_RET`, `WF_MOP_JMP`/`JCC`, any `RAW` mop, any non-`rbp` store (`STORE_DISP` with `base != rbp`, `STORE_RIP`, `ADD_MI8` with `base != rbp`), any overlapping `[rbp-k]` store, or any clobber of `r` (or `rbp`). Same-register (`r' == r`) reloads eliminate 1 mop directly; different-register (`r' != r`) reloads downgrade to `MOV_RR r', r` (0 mops directly, 4 B saved pre-#5239) and are only counted as mop-eliminating in the `BB16 + chained` column when `r'` is immediately copy-propagated into a single consumer and dead thereafter. Also compared `BB16-LRU` vs `BB16-DM` (direct-mapped) vs unlimited BB cache, plus an alias-oracle sensitivity check (invalidating only `addr_taken` slots on non-`rbp` stores) and bonus `LOAD -> LOAD` hits.
2. **Rule 2 (Self-moves):** Distinguishes strictly dead 64-bit `MOV_RR r, r` (`sz=3`) from intentional 32-to-64 zero-extension `MOV_RR r32, r32` (`sz=2`, emitted in `c_wavefront_lower.c:5952`, `c_wavefront_c17_cold.c:516,913`), separately counting `sz=2` self-moves proven redundant by a preceding 32-bit zero-extending def in the same BB.
3. **Rule 3 (Short-chain copy propagation):** Forward copy-prop (`MOV_RR tmp, src` -> single-use ALU/STORE/CMP with `tmp` proven dead before BB end), backward producer retarget (`op tmp, ...; MOV_RR dst, tmp` with `tmp` dead), and `MOV_RR + ADD_RI -> LEA`.
4. **Rule 4 (Dead back-to-back `STORE_DISP [rbp-k]`):** Two writes to identical `[rbp-k]` in the same BB with no intervening read, call, label, or non-`rbp` aliasing memory op; separately flags stores originating from local zero-init (`#5275`/`#5287` overlap).
5. **Rule 5 (Overlap & Residual Accounting):** Computes exact disjoint unions (each mop counted at most once) both **gross** and **residual** excluding `#5300` (nested/`for` scalar locals promotable to remaining callee-saved registers, `resid_cap`), `#5302` (unused buffered callee-saved prologue/epilogue slots), and `#5239` (short encodings: `xor r32,r32`, `mov r32,imm32`, `test r,r`, `disp0`/`disp8`, `imm8`, bare REX, `rel8`).

### Table A1: #5321 Disjoint Gross vs Residual (Post-#5239/#5300/#5302) Decision Gate

| Corpus | TUs | Funcs | Total mops | `.text` B | Win4 gross | Win4 resid | BB16 gross | BB16 resid | BB16+chain resid | BB16 opt ceil | Static loops (BB16+ch) | `.text` saved (BB16 dir: stock / #5239) | Gate (>=8%) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| sqlite3 | 1 | 2544 | 303876 | 1537189 | 4561 (1.50%) | 4528 (1.49%) | 7202 (2.37%) | 7167 (2.36%) | 7665 (2.52%) | 12045 (3.96%) | 2.77% | 2.03% / 2.39% | NO-GO |
| raddbg | 1 | 2515 | 940489 | 5271848 | 13702 (1.46%) | 13575 (1.44%) | 28470 (3.03%) | 28243 (3.00%) | 37054 (3.94%) | 64669 (6.88%) | 3.72% | 2.62% / 2.92% | NO-GO |
| radbin | 1 | 662 | 235988 | 1270535 | 4174 (1.77%) | 4147 (1.76%) | 9500 (4.03%) | 9471 (4.01%) | 11633 (4.93%) | 19010 (8.06%) | 4.99% | 3.55% / 3.98% | NO-GO |
| lnk | 1 | 1720 | 353606 | 1879800 | 6069 (1.72%) | 6025 (1.70%) | 12553 (3.55%) | 12504 (3.54%) | 16171 (4.57%) | 26915 (7.61%) | 4.07% | 3.16% / 3.51% | NO-GO |
| shell | 1 | 546 | 85986 | 440753 | 1396 (1.62%) | 1390 (1.62%) | 2177 (2.53%) | 2171 (2.52%) | 2216 (2.58%) | 3740 (4.35%) | 3.06% | 1.96% / 2.30% | NO-GO |
| lua | 33 | 1088 | 86536 | 406580 | 1590 (1.84%) | 1570 (1.81%) | 2572 (2.97%) | 2541 (2.94%) | 2820 (3.26%) | 3916 (4.53%) | 4.27% | 2.49% / 2.78% | NO-GO |
| musl | 1336 | 2924 | 274670 | 1198584 | 5896 (2.15%) | 5883 (2.14%) | 7870 (2.87%) | 7857 (2.86%) | 8021 (2.92%) | 9912 (3.61%) | 2.79% | 2.83% / 2.93% | NO-GO |
| **7-corpus total** | 1374 | 11999 | 2281151 | 12005289 | 37388 (1.64%) | 37118 (1.63%) | 70344 (3.08%) | 69954 (3.07%) | 85580 (3.75%) | 140207 (6.15%) | 3.80% | 2.72% / 3.04% | - |

`#5321` corpora `>= 8%`: `direct = 0/7`, `chained = 0/7`. Even under the unrealistic optimistic ceiling (`BB16 opt ceil`, pretending every different-register reload vanishes completely), only `1/7` corpora (`radbin` `8.06%`) crosses `8%`.

### Table A2: #5321 Rule 1 `STORE_DISP -> LOAD_DISP` by Distance (Same-Reg Elide / Diff-Reg Downgrade)

| Corpus | d=1 same/diff | d=2 same/diff | d=3 same/diff | d>3 BB16-LRU same/diff | d>3 BB16-DM same | d>3 Unlim same | Chained elide (BB16) | Alias-oracle extra | Load->Load BB16 (same) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| sqlite3 | 294 / 1760 | 170 / 816 | 431 / 1162 | 1542 / 1324 | 1542 | 1542 | 542 (0.18%) | 261 (0.086%) | 1253 (534) |
| raddbg | 909 / 4713 | 2379 / 16300 | 1764 / 8523 | 6523 / 7201 | 6507 | 6532 | 8851 (0.94%) | 155 (0.016%) | 2620 (1207) |
| radbin | 334 / 1194 | 1161 / 4389 | 298 / 2216 | 1958 / 1793 | 1956 | 1958 | 2173 (0.92%) | 49 (0.021%) | 902 (395) |
| lnk | 573 / 2027 | 921 / 5427 | 615 / 3267 | 2504 / 3797 | 2501 | 2504 | 3677 (1.04%) | 145 (0.041%) | 1409 (697) |
| shell | 65 / 558 | 14 / 268 | 71 / 361 | 359 / 415 | 359 | 359 | 47 (0.05%) | 159 (0.185%) | 197 (61) |
| lua | 46 / 413 | 24 / 357 | 40 / 473 | 550 / 285 | 550 | 550 | 335 (0.39%) | 132 (0.153%) | 240 (77) |
| musl | 953 / 706 | 173 / 274 | 122 / 521 | 898 / 585 | 897 | 898 | 167 (0.06%) | 100 (0.036%) | 428 (132) |
| **Total** | 3174 / 11371 | 4842 / 27831 | 3341 / 16523 | 14334 / 15400 | 14312 | 14343 | 15792 (0.69%) | 1001 (0.044%) | 7049 (3103) |

### Table A3: #5321 Rules 2, 3, 4 and Rule 5 Overlaps (#5239 / #5300 / #5302)

| Corpus | self64 | self32 (red/tot) | fwd-cp (w4/bb/unp) | bwd-rt (w4/bb/unp) | lea | dead-st (d1/d2-3/>3/zero) | #5239 B saved | #5300 cap mops | #5302 dead mops |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| sqlite3 | 1 | 177/181 | 3012/3831/7099 | 188/653/2627 | 323 | 0/2/28/28 | 24.00% | 2323 (0.76%) | 7718 (2.54%) |
| raddbg | 10 | 340/439 | 6426/12746/8239 | 1085/2005/8354 | 466 | 15/700/1222/1770 | 13.79% | 7691 (0.82%) | 10376 (1.10%) |
| radbin | 0 | 219/294 | 1606/4506/2897 | 155/428/2100 | 294 | 4/158/275/422 | 14.33% | 1600 (0.68%) | 2720 (1.15%) |
| lnk | 0 | 436/524 | 2616/5559/4529 | 231/769/2939 | 470 | 6/232/676/880 | 15.55% | 2897 (0.82%) | 6994 (1.98%) |
| shell | 0 | 6/6 | 1140/1454/1698 | 86/286/855 | 66 | 0/1/30/30 | 21.46% | 464 (0.54%) | 1622 (1.89%) |
| lua | 0 | 30/30 | 1224/1633/2360 | 144/339/876 | 102 | 0/0/0/0 | 23.20% | 1059 (1.22%) | 4112 (4.75%) |
| musl | 1 | 117/125 | 3723/4398/5545 | 203/492/2297 | 400 | 0/224/236/458 | 18.53% | 464 (0.17%) | 10090 (3.67%) |
| **Total** | 12 | 1325/1599 | 19747/34127/32367 | 2092/4972/20048 | 2121 | 25/1317/2467/3588 | 16.51% | 16498 (0.72%) | 43632 (1.91%) |

### Table A4: #5321 Hot-Loop Static & Dynamic (`perf cycles:u @ 8 kHz`) IP-to-Mop Join

`speedtest1 --size 15 --memdb` (`2.32B` cycles:u, `8.94B` insns:u, IPC `3.85`, `100.00%` running share; `90.6%` of cycles matched to `sqlite3.c` mops) and Lua 5.4.8 5-script suite ×400 (`2.52B` cycles:u, `13.37B` insns:u, IPC `5.30`, `100.00%` running share; `94.8%` of cycles matched to Lua 33u mops), with cycle-period weighting matching `perf report`:

| Workload / Focus Function | Matched Cycles | Static Loop (BB16+ch) | Dynamic Win4 resid | Dynamic BB16 direct | Dynamic BB16+chain | Dynamic BB16 diff-reload | Dynamic #5302 | Gate (>=10%) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| SQLite `speedtest1 --size 15 --memdb` (all `sqlite3.c`) | 2101621911 | 2.85% | 1.70% | 2.35% | 2.58% | 1.98% | 3.46% | NO-GO |
| SQLite `sqlite3VdbeExec` alone (26.4% of cycles) | 602367505 | 2.23% | 0.92% | 0.92% | 1.14% | 1.59% | 0.00% | NO-GO |
| Lua 5.4.8 5-script suite x400 (all 33 units) | 2392785732 | 4.27% | 2.57% | 2.77% | 4.31% | 1.99% | 4.71% | NO-GO |
| Lua `luaV_execute` (`lvm.c`) alone (45.6% of cycles) | 1157571445 | 5.57% | 2.83% | 2.95% | 5.42% | 2.88% | 0.00% | NO-GO |

### Why #5321 Is a Clear NO-GO

1. **Stateless 4-mop window (`1.63%` total) and +BB16 cache (`3.07%` direct, `3.75%` chained) fall well short of the `8%` gate on every corpus (`0/7`).** Adding the 16-entry BB cache roughly doubles Rule 1 hits vs Win4 (and 16 entries captures `99.94%` of unlimited BB: `14,334` LRU / `14,312` DM vs `14,343` unlimited), yet still tops out at `4.93%` (`radbin`).
2. **Different-register reloads outnumber same-register reloads `2.77×`** (`71,125` = `3.12%` of mops vs `25,691` = `1.13%` of mops). Lowering stores from `rax`/scratch and reloads into call-arg or ALU registers; turning `LOAD_DISP` into `MOV_RR` saves 4 B (1–4 B post-#5239) but `0` mops unless chained (`0.69%`). Alias-oracle sensitivity adds only `0.044%` (`1,001` mops), proving conservative non-`rbp` store invalidation is not hiding a hidden win.
3. **Self-moves and non-zero-init dead stores are negligible:** Strictly dead 64-bit `MOV_RR r, r` occurs **`12` times across `2,281,151` mops (`0.0005%`)**. Of `3,809` dead `[rbp-k]` stores (`0.17%`), **`3,588` (`94.2%`)** are local zero-inits immediately overwritten by struct-field initializers (`#5275`/`#5287`); only `221` general dead frame stores exist across all 7 corpora.
4. **Hot loops do NOT rescue #5321:** In `sqlite3VdbeExec` (`26.4%` of `speedtest1` cycles), dynamic residual eliminable cycles are **`0.92%`** (Win4/BB16 direct) and **`1.14%`** (BB16+chained; static `1.10%`/`1.95%`/`2.28%`). In `luaV_execute` (`45.6%` of Lua cycles), dynamic residual eliminable cycles are **`2.83%`** (Win4), **`2.95%`** (BB16 direct), and **`5.42%`** (BB16+chained; static `4.13%`/`4.86%`/`5.56%`) — half the `10%` gate.
5. **#5239 and #5302 deliver far more for far less complexity:** Pure encoding short forms (`#5239`) save **`16.51%`** of `.text` across the 7 corpora (`24.00%` on `sqlite3`, `23.20%` on `lua`). Dead callee-saved push/pop trimming (`#5302`) alone cuts **`3.46%`** of dynamic `speedtest1` cycles and **`4.71%`** of dynamic Lua cycles — beating all of `#5321` combined without needing `volatile` tracking (note: `c_wavefront_lower.c` currently discards `volatile` qualifiers, a soundness prerequisite before any frame-slot load/store elision could safely land).

---

## Part B (#5287): 16–511 B Struct Copy & Local Zero-Init Census (Post-#5356)

### Instrumentation Coverage

Code audit of `c_wavefront_lower.c` and `c_wavefront_c17_cold.c` revealed **four** struct-copy emission sites (not just `wf_emit_rep_movsb_cold`):
1. `wf_emit_rep_movsb_cold` (12..32 B inline 8 B scalar pairs when `rbp`-based, `rep movsb` otherwise — `va_copy`, `va_arg`, `call_stk`, `call_arg`, `assign`, `init_mem`, `decl_loop`, `local_st`, `sret`),
2. `wf_emit_assign_agg_cold` (`c_wavefront_lower.c:5172` inline 8 B / 16 B fast path),
3. `wf_stmt_local_struct_init_cold` (`c_wavefront_lower.c:16045` inline 8 B / 16 B fast path),
4. `wf_emit_call_full_cold` (`c_wavefront_c17_cold.c:4143` inline 8 B / 16 B fast path).

All four sites plus both local zero-init sites (`wf_emit_zero_slot_cold`, post-#5356 `BUSTER_WF_ZERO_REP_THRESHOLD = 512u`) were instrumented; `long double` / `__int128` 16 B copies are tracked separately. Exact byte cost is modeled for:
- **AVX-512 EVEX** (`vmovdqu64` / `vpxorq` on `zmm16`/`ymm16`/`xmm16` using EVEX compressed `disp8*N` when displacement is aligned to VL and fits `[-128*VL, 127*VL]`, else 10 B `disp32` — which overflows wavefront's 8 B/lane encoder into 3 raw mops!), and
- **Baseline x86-64 SSE2** (`movups xmm15` / `xorps xmm15, xmm15`, fitting natively in wavefront's `WF_FMT_0F_DS` 8 B/lane format with **1 mop** and **zero `-march=znver5` gating**).

### Table B1: #5287 16–511 B Struct Copies + Local Zero-Inits (Post-#5356) Decision Gate

| Corpus | 16-511B Cnt (copy/zero) | Today mops (%m) | Today `.text` B (%B) | AVX-512 insns (d%m) | AVX-512 8B-lane mops (d%m) | AVX-512 B (d%B) | AVX disp32 ovf | SSE2 `movups` mops (d%m) | SSE2 B (d%B) | Gate (>=3%B or >=2%m) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| sqlite3 | 76 (67/9) | 525 (0.17%) | 2625 (0.17%) | 255 (-0.09%) | 497 (-0.01%) | 2102 (-0.03%) | 121 | 454 (-0.02%) | 3596 (+0.06%) | NO-GO |
| raddbg | 21381 (19194/2187) | 114565 (12.18%) | 709701 (13.46%) | 50708 (-6.79%) | 104012 (-1.12%) | 431523 (-5.28%) | 26652 | 69638 (-4.78%) | 551985 (-2.99%) | PASS |
| radbin | 4205 (3812/393) | 23004 (9.75%) | 136086 (10.71%) | 9122 (-5.88%) | 17838 (-2.19%) | 76384 (-4.70%) | 4358 | 11887 (-4.71%) | 94236 (-3.29%) | PASS |
| lnk | 6310 (5527/783) | 37225 (10.53%) | 209694 (11.16%) | 14764 (-6.35%) | 26292 (-3.09%) | 119439 (-4.80%) | 5764 | 19852 (-4.91%) | 157163 (-2.79%) | PASS |
| shell | 11 (4/7) | 98 (0.11%) | 502 (0.11%) | 46 (-0.06%) | 104 (+0.01%) | 402 (-0.02%) | 29 | 104 (+0.01%) | 804 (+0.07%) | NO-GO |
| lua | 9 (9/0) | 52 (0.06%) | 364 (0.09%) | 34 (-0.02%) | 66 (+0.02%) | 275 (-0.02%) | 16 | 34 (-0.02%) | 272 (-0.02%) | NO-GO |
| musl | 1165 (539/626) | 8827 (3.21%) | 37884 (3.16%) | 2626 (-2.26%) | 3222 (-2.04%) | 18625 (-1.61%) | 298 | 3223 (-2.04%) | 23707 (-1.18%) | PASS |
| **7-corpus total** | 33157 (29152/4005) | 184296 (8.08%) | 1096856 (9.14%) | 77555 (-4.68%) | 152031 (-1.41%) | 648750 (-3.73%) | 37238 | 105192 (-3.47%) | 831763 (-2.21%) | - |

`#5287` corpora passing (`>= 3%` `.text` or `>= 2%` mops): **4 / 7** (`raddbg`, `lnk`, `radbin`, `musl` — all 4 pass **both** thresholds).

### Table B2: #5287 7-Corpus Combined Size Histogram (Struct Copies vs Local Zero-Inits)

| Size Bucket | Copy Cnt | Copy Mops | Copy B | Copy AVX B | Copy SSE B | Zero Cnt | Zero Mops | Zero B | Zero AVX B | Zero SSE B |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1..15 | 3144 | 6465 | 45177 | 45177 | 45177 | 338 | 676 | 3380 | 3380 | 3380 |
| 16 | 22492 | 95856 | 637875 | 374300 | 360601 | 1599 | 4797 | 27183 | 21900 | 19188 |
| 17..23 | 15 | 176 | 589 | 557 | 486 | 0 | 0 | 0 | 0 | 0 |
| 24 | 1505 | 10611 | 62892 | 54924 | 48372 | 376 | 1504 | 9024 | 8885 | 7520 |
| 25..31 | 15 | 165 | 570 | 501 | 480 | 0 | 0 | 0 | 0 | 0 |
| 32 | 3365 | 32246 | 167182 | 56189 | 109868 | 753 | 3765 | 23343 | 11181 | 15060 |
| 33..47 | 348 | 3978 | 13446 | 12529 | 16938 | 143 | 858 | 5434 | 3526 | 4004 |
| 48 | 132 | 1493 | 5085 | 4400 | 6375 | 358 | 2506 | 16110 | 8642 | 10024 |
| 49..63 | 159 | 1847 | 6192 | 8487 | 10360 | 69 | 552 | 3588 | 2352 | 2484 |
| 64 | 312 | 3581 | 12089 | 5391 | 20228 | 260 | 2340 | 15340 | 3881 | 9360 |
| 65..128 | 342 | 3904 | 13246 | 14876 | 32436 | 233 | 2897 | 19347 | 6708 | 12204 |
| 129..256 | 103 | 1184 | 4011 | 7061 | 18730 | 152 | 3356 | 22884 | 5821 | 13544 |
| 257..511 | 364 | 4157 | 14013 | 32947 | 103373 | 62 | 2523 | 17413 | 3692 | 10128 |
| >=512 | 33 | 385 | 1298 | 1298 | 1298 | 347 | 1388 | 6940 | 6940 | 6940 |
| **16..511 subtotal** | 29152 | 159198 | 937190 | 572162 | 728247 | 4005 | 25098 | 159666 | 76588 | 103516 |

### Table B3: #5287 Copy Subsites & Emission Paths (All Sizes) + Separate `ldouble`/`i128` 16 B

| Corpus | `inline_fast_8_16` | `inline12..32` | `rep_movsb` | `scalar<=8` | `init_mem` | `call_arg` | `local_st` | `assign` | `call_stk` | `sret` | `ldouble/i128` (cnt/B) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| sqlite3 | 35 | 7 | 26 | 3 | 0 | 16 | 8 | 47 | 0 | 0 | 3 (96 B) |
| raddbg | 11657 | 7242 | 1945 | 1053 | 6969 | 5023 | 4457 | 4252 | 880 | 308 | 1 (32 B) |
| radbin | 2940 | 388 | 541 | 14 | 36 | 795 | 1111 | 1520 | 343 | 75 | 1 (32 B) |
| lnk | 4074 | 616 | 1090 | 38 | 116 | 1591 | 1850 | 1445 | 657 | 155 | 3 (96 B) |
| shell | 0 | 0 | 4 | 0 | 0 | 0 | 0 | 4 | 0 | 0 | 0 (0 B) |
| lua | 87 | 8 | 0 | 0 | 0 | 0 | 1 | 94 | 0 | 0 | 0 (0 B) |
| musl | 62 | 6 | 483 | 10 | 2 | 39 | 2 | 78 | 427 | 2 | 734 (20552 B) |
| **Total** | 18855 | 8267 | 4089 | 1118 | 7123 | 7464 | 7429 | 7440 | 2307 | 540 | 742 (20808 B) |

### Table B4: #5287 Hybrid vs Pure Codegen Strategy Comparison (16–511 B, Exact from Histogram Buckets)

| Corpus | Today 16-511B mops / B | S1: Baseline SSE2 (16-32B cp, 16-64B zr) d%m / d%B | S2: Hybrid (16-24B SSE2 + 32-64B AVX cp + 32-511B AVX zr + >64B rep movsb) d%m(8B/ins) / d%B | S3: Pure AVX-512 (all 16-511B) d%m(8B/ins) / d%B |
| --- | ---: | ---: | ---: | ---: |
| sqlite3 | 525 / 2625 | -0.03% / -0.04% | -0.05% (-0.06%) / -0.05% | -0.01% (-0.09%) / -0.03% |
| raddbg | 114565 / 709701 | -5.14% / -4.72% | -5.58% (-6.59%) / -6.05% | -1.12% (-6.79%) / -5.28% |
| radbin | 23004 / 136086 | -4.58% / -3.85% | -4.93% (-5.82%) / -5.03% | -2.19% (-5.88%) / -4.70% |
| lnk | 37225 / 209694 | -4.53% / -3.68% | -5.07% (-6.10%) / -4.97% | -3.09% (-6.35%) / -4.80% |
| shell | 98 / 502 | -0.02% / -0.02% | -0.02% (-0.04%) / -0.04% | +0.01% (-0.06%) / -0.02% |
| lua | 52 / 364 | -0.02% / -0.02% | -0.02% (-0.02%) / -0.02% | +0.02% (-0.02%) / -0.02% |
| musl | 8827 / 37884 | -1.91% / -1.17% | -2.08% (-2.24%) / -1.56% | -2.04% (-2.26%) / -1.61% |
| **7-corpus total** | 184296 / 1096856 | -3.53% / -3.18% | -3.85% (-4.54%) / -4.13% | -1.41% (-4.68%) / -3.73% |

### Three Key Architectural Findings for Implementing #5287

1. **All 4 struct-copy sites must be converted (not just `wf_emit_rep_movsb_cold`):** Across the 7 corpora, `18,855 / 32,329` copies (`58.3%` — including `11,657 / 21,897` = `53.2%` in `raddbg` and `4,074 / 5,818` = `70.0%` in `lnk`) go through the inline 8/16 B fast paths in `wf_emit_assign_agg_cold`, `wf_stmt_local_struct_init_cold`, and `wf_emit_call_full_cold`. Meanwhile `16 B` struct copies alone account for **`77.2%`** of all 16–511 B copies (`22,492` sites), **`52.0%`** of all 16–511 B mops (`95,856`), and **`58.2%`** of all 16–511 B `.text` (`637,875 B`); `16 + 24 + 32 B` copies combined are **`79.1%`** (`867,949 B`). In `musl`, `427` of `539` copies are `16 B` `call_stk` stack arguments currently falling back to `rep movsb`.
2. **Baseline SSE2 (`movups xmm15` / `xorps xmm15`) beats EVEX AVX-512 at `16–24 B` and captures `78.0%` of the Hybrid `.text` win on `raddbg` (`-4.72%` vs `-6.05%`) with zero target gating:** EVEX `vmovdqu64` requires `10 B` whenever a `[rbp-k]` displacement is unaligned to `VL` or outside `disp8*N` range — causing **`37,238`** `disp32` 8B-lane overflows (each expanding to 3 raw mops in wavefront's fixed 8 B/lane encoder, cutting `raddbg` 8B-lane mop savings from `-6.79%` ideal insns down to `-1.12%`!). By contrast, SSE2 `movups xmm15` (`WF_FMT_0F_DS`) is **always `<= 8 B`** (1 mop, zero overflow, works on every x86-64 CPU, and smaller than EVEX at `16 B` and `24 B`).
3. **Keep `rep movsb` for `> 64 B` struct copies, and use AVX-512 (`ymm`/`zmm`) for `32–64 B` copies and `32–511 B` local zero-inits:** Unrolling `65–511 B` copies blows up `.text` from `31,270 B` today (`rep movsb`) to `54,884 B` (AVX-512) or `154,539 B` (SSE2), whereas `32–511 B` local zero-inits still emit unrolled 8 B scalar stores today (`123,459 B` -> `45,803 B` AVX-512, `-62.9%`). Combining baseline SSE2 for `16–24 B` with `-march=znver5` AVX-512 for `25–64 B` copies + `25–511 B` zero-inits (Strategy **S2**) achieves **`-6.05%` `.text`** and **`-5.58%` 8B-lane mops** on `raddbg` (`-4.13%` `.text` and `-3.85%` 8B-lane mops across all 7 corpora).

---

## Verification & Provenance Summary

- Full host, compiler, binary SHA-256, corpora SHA-256, `BYTE_IDENTICAL` `.o` receipts, `100.00%` `perf stat` running-share checks, and before/after host activity logs live in [`provenance.txt`](provenance.txt), [`raw/host_activity.txt`](raw/host_activity.txt), [`raw/exclusive_lock_log.txt`](raw/exclusive_lock_log.txt), and [`SHA256SUMS`](SHA256SUMS).
- Reproduction: apply `scripts/probe.patch` and copy `scripts/wf_census_schema.h` + `scripts/c_wavefront_census_5321_5287.h` to a disposable checkout of `buster` at `e994f0063e567c44ce8ab0da8df041ca8ed90134`, build `buster-wf-cc-stock` and `buster-wf-cc-census` (`-DBUSTER_WF_CENSUS_5321_5287=1`) plus `scripts/wf_census_analyze.c`, then run `scripts/run_one_corpus.sh <corpus>` for all 7 corpora and `scripts/run_hotloops.sh`.
