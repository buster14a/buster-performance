# Which optimization families make up clang's lead over Wavefront (SQLite, Lua, RAD, Track 2), 2026-12-21

Question: which optimization families account for most of clang -O2's generated-program advantage over Wavefront
(`buster-wf-cc`), how do they interact, and what is the smallest portfolio that closes 80%, 90% and 95% of the gap?

Method in one line: clang 23.1.8 used as an instrument. Its `default<O2>` pipeline is split into families by pass
(P, S, C, G, I, L, V in the mid-end; K, R, M in the back end), every needed subset is built on the same unoptimized IR,
every build's output is verified, and every program runs on the 9700X under the lock (CPU 2, user cycles, 3 to 17
interleaved rounds). Wavefront's own lowering is measured separately, by rewriting its objects.

## Answer

All numbers are user cycles on the 9700X (medians). The gap is Wavefront minus clang -O2: SQLite (speedtest1, mix1,
size 5) 1,385.7 → 619.0 M (2.24×), Lua (five scripts) 1,733.4 → 889.6 M (1.95×), RAD (radbin converting raddbg's
DWARF) 3,486.8 → 802.5 M (4.35×).

| part of the gap (path order; shares of the wf to clang -O2 gap) | SQLite | Lua | RAD |
| --- | ---: | ---: | ---: |
| Wavefront's -O0 lowering vs clang-quality -O0 IR (`0.0`, no family) | 0.292 | -0.006 | 0.397 |
| — of which linear `switch` chains (measured by rewrite) | 0.280 | 0.012 | 0.025 |
| — of which frame/copy lowering (`%rsp` addressing, `rep movsb`; rewrite, on top of the tables) | 0.018 | -0.027 | 0.085 |
| — of which helpers clang inlines for `always_inline` (sampled, estimate) | 0.005 | — | ≈0.20 |
| P+K+R+M: promotion, global register allocation, selection, machine passes | 0.479 | 0.831 | 0.277 |
| I: inlining and unit IPA | 0.171 | 0.091 | 0.216 |
| C: control-flow simplification | 0.033 | 0.016 | 0.024 |
| S: local scalar folding | 0.027 | 0.038 | 0.080 |
| G + L + V: global redundancy, loop passes, vectorizers | 0.005 | 0.029 | 0.007 |

1. **Two families make up the majority on every program: promotion with global register allocation (P with R,
   which only work together) and inlining (I).** Shapley values over the mid-end on the full back end give I
   0.137 / 0.102 / 0.241; C 0.065 / 0.035 / 0.062; S 0.018 / 0.007 / 0.030; G 0.007 / 0.021 / 0.001; L and V
   ≤ 0.008. Over the back-end foundation, R carries P: P without R is *worse than no optimization* (P.0: 2.33× /
   5.01× / 3.04× of -O2; Lua's `luaV_execute` grows from 8,289 to 14,440 instructions of phi copies through the stack),
   and the P×R interaction is −0.44 / −0.80 / −0.16 in ln(cycles), the largest effect in the study.
2. **The rest of the gap on SQLite and RAD is Wavefront's own -O0 lowering, not optimization.** On SQLite, clang's
   lattice origin (`0.0`: unoptimized IR, FastISel, fast register allocator) is already 0.29 of the way to -O2. A
   rewrite of Wavefront's objects that turns its linear `cmp`/`je` switch chains into jump tables gets 0.28 of it
   (−15.0% cycles, −22% instructions, mispredicts unchanged). On RAD the origin is 0.40 ahead: `%rsp`-relative
   frame addressing, struct copies and calls to helpers clang inlines because they are `always_inline`.
3. **Smallest portfolios** (worst of the three programs; every family on top of the full back end unless the name
   says otherwise):
   - **80%: `PI`** = promotion + inlining + full back end: 0.942 / 0.917 / 0.890.
   - **90%: `PCI`** (0.975 / 0.933 / 0.914), or `PSCI.RM` with FastISel-class selection (0.956 / 0.921 / 0.932).
   - **95%: `PSCI`** (1.003 / 0.970 / 0.994). G, L and V add ≤ 0.03 on these programs; LLVM spends 33% of its -O2
     time on them (proxy below).
   - With a cheaper back end: basic allocator `PSCI.KbM` 0.974 / 0.884 / 0.980; no machine passes but block layout
     `PSCI.KR+layout` 0.967 / 0.900 / 0.974.
4. **Interactions:** P and R are complements (above). C and I are substitutes on SQLite and Lua (CI +0.043, +0.024
   in ln: inlining removes the branches C would have cleaned). On RAD, S, C and I are strongly complementary (SI
   −0.115, SC −0.114, CI −0.102): RAD's reader helpers fold only after inlining. In the back end, M pays only with R
   (P.M is 2.15× / 2.07× / 3.17× of -O2), and layout pays only as a group: block placement, branch folding and tail
   duplication each removed alone cost ≤ 4%, all three 15–17% on SQLite and Lua.
5. **Track 2 is a different portfolio.** P+R alone takes T1 from 3.5–9.9× to 1.1–2.0× of -O2; P.KRM is within 1.0–1.32×
   everywhere; L finishes the compact and FIR kernels and makes T4's lookups 0.75–0.90× of -O2 until V undoes it;
   T5 (CRC, a latency chain) is 1.00× under every configuration. The array loops need V (core19 30.8× → P.KRM 14.4× →
   PV 3.6× → PLV 1.28×). M0's hand AVX-512 references stay 3–223× faster than clang -O2, outside any clang portfolio.

## Bottom-up Zen 5 arithmetic (what the gap is made of)

| counter (millions) | SQLite wf | SQLite -O2 | Lua wf | Lua -O2 | RAD wf | RAD -O2 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| user cycles | 1,385.7 | 619.0 | 1,733.4 | 889.6 | 3,486.8 | 802.5 |
| retired instructions | 5,580.3 | 1,961.5 | 8,843.5 | 4,221.6 | 12,800.3 | 2,843.3 |
| IPC | 4.03 | 3.17 | 5.10 | 4.75 | 3.67 | 3.54 |
| branch mispredicts (retired) | 3.42 | 2.84 | 3.32 | 2.61 | 6.83 | 3.23 |
| loads / stores dispatched | 1,404 / 792 | 646 / 307 | 2,620 / 1,501 | 1,099 / 584 | 4,063 / 3,480 | 712 / 473 |
| store-to-load forwards | 692 | 168 | 1,615 | 396 | 2,736 | 242 |
| L1D misses | 15.8 | 12.3 | 3.5 | 4.0 | 6.4 | 5.9 |
| L1I misses | 222 | 137 | 212 | 124 | 146 | 35 |
| ops from the decoders (not the op cache) | 1,095 | 383 | 318 | 25 | 931 | 8 |
| kernel cycles | 105.2 | 101.4 | 15.6 | 15.3 | 41.1 | 38.7 |

- **The gap is retired work, not stalls.** Wavefront's code runs at a higher IPC than -O2's; going from wf to -O2
  removes 3,619 / 4,622 / 9,957 M instructions at 0.21 / 0.18 / 0.27 cycles each (IPC 3.7–5.4 for the removed work).
- **Mispredicts are 2–5% of each gap:** Δ 0.58 / 0.71 / 3.60 M × 25.6–35 cycles = 15–20 / 18–25 / 92–126 M cycles.
- **Memory is L1-resident**: L1D and L2 misses are flat across the builds; the extra loads and stores are frame
  traffic forwarded store-to-load (692 vs 168 M on SQLite), exactly what P+R removes (P.KRM: 782 / 392 / 242 M).
- **Code footprint is not a lever at this size:** reassembling Wavefront's objects with GNU as shrinks SQLite's text
  by 14% (shorter encodings) and L1I misses by 3.5%, for 0.6% fewer cycles (`wf-id`).
- **Kernel time is outside the gap** (flat within 1–4 M cycles for every configuration).
- Per Shapley over the foundation, R is the family that removes the frame traffic (SQLite: R 0.346, M 0.125, K 0.050,
  P −0.045 alone); I removes calls (SQLite returns 74 M → 32 M; RAD 206 M → 64 M) and the prologue, epilogue and
  argument traffic around them.

## Wavefront's own -O0 lowering (binary rewrites of its objects)

`tool/wfreasm.py` turns each Wavefront object back into assembly (text, relocations, data; Wavefront emits no jump
tables or computed jumps), optionally rewrites it, and GNU as reassembles it. Every variant's outputs match.

| variant (rounds; medians of per-round sums, so `wf`'s Lua differs from the table above by 0.2%) | SQLite | Lua | RAD | SQLite instructions |
| --- | ---: | ---: | ---: | ---: |
| `wf` (17) | 1,385.7 | 1,736.3 | 3,486.8 | 5,580.3 |
| `wf-id`: reassembled, no change (9) | 1,377.4 | 1,728.0 | 3,466.4 | 5,580.3 |
| `wf-id+sw`: switch chains of ≥ 4 cases, ≥ 10% dense → jump table (3) | **1,171.4** | 1,726.2 | 3,419.2 | **4,349.0** |
| `wf-rsp`: every `D(%rbp)` → `D+K(%rsp)`, frame pointer kept (6) | 1,375.6 | 1,745.7 | **3,230.1** | 5,580.3 |
| `wf-nofp`: as `wf-rsp`, no frame pointer (3) | 1,372.0 | 1,708.1 | 3,174.1 | 5,511.4 |
| `wf-id+cp`: `rep movsb` copies of 16–256 B → 16-byte moves (3) | 1,388.7 | 1,714.4 | 3,397.8 | 5,580.3 |
| `wf-rsp+sw+cp` (3) | 1,157.6 | 1,748.7 | 3,190.1 | 4,349.0 |
| `0.0` (lattice origin, 8) | 1,162.1 | 1,741.7 | 2,420.1 | 3,771.4 |

- **Switch chains:** Wavefront lowers every `switch` as `cmp $v,%eax; je` in case order
  (`wf_emit_switch_dispatch_cold`, `c_wavefront_lower.c`). In sqlite3.o, 66 chains with 1,300 cases qualify;
  `sqlite3VdbeExec` (185 cases) and `yy_reduce` (348) hold 10% of speedtest1's samples in their chains. Jump tables
  remove 1,231 M instructions and 206 M cycles (0.17 cycles per removed instruction: the chains retire at the
  machine's width, so the saving is throughput, not prediction); mispredicts stay at 3.7–3.8 M. The rewrite's
  rule (≥ 4 cases, range ≤ 10 × cases) converted 182 chains (3,767 cases) across all three programs; text grew 0.5 KB.
- **Frame addressing:** on clang -O0's code, `%rsp`-relative locals instead of `%rbp`-relative (same instructions)
  cut SQLite by 14.1%, Lua 7.8%, RAD 11.4% (`clang-O0-rspaddr`). The counters name the mechanism: retire-time
  resyncs fall from 2.2 M to 0.3 M on SQLite and from 2.2 to 0.1 M on RAD (~100–170 cycles each), and on SQLite
  `stli_other` load replays from 18.3 to 9.8 M; reloading `%rbp` after calls (`clang-O0-remat`) recovers only 0.8–3.5%. **Wavefront's
  code does not pay this on SQLite and Lua** (0.2 M and 0.0 M resyncs; `wf-rsp` −0.1% and +1.0%); RAD gains 6.8%
  through a mechanism the counters do not show (resyncs 1.4 → 1.3 M).
- **Struct copies:** replacing RAD's 470 `rep movsb` copies with 16-byte moves saves 935 M retired ops but only 2.0%
  of cycles, because 16-byte loads of structs just written with 8-byte stores fail store forwarding (`stli_other`
  52 → 80 M). #5287's vector copies should keep the store width of the source or measure this.
- **`always_inline`:** Wavefront parses it but calls the function. 15.3% of Wavefront's RAD samples are in functions
  that do not exist in `0.0`'s radbin because clang inlines them (`_mm512_setzero_si512` alone 4.4%, XXH3 helpers):
  about 535 M cycles, 0.20 of RAD's gap. This is a sample count, not a rewrite measurement.

## What each portfolio costs to compile (the information it needs)

LLVM's own time on sqlite3.c in this container (best of 3; a relative proxy, not a 9700X timing and not Buster's
cost): `0.0` 2.89 s; `P.KRM` 6.35 s; `PI` 10.66 s; `PCI` 10.59 s; `PSCI` 12.91 s; `PSCI.RM` 10.49 s; full `-O2`
19.18 s (`results/compile_cost.tsv`). The 95% portfolio costs 67% of -O2's LLVM time; G, L and V are 33% of it for
≤ 3% of the runtime gap on these programs. InstCombine alone is 21% of -O2's mid-end time and buys S's 0.02–0.08.

Information each item needs, and what Buster has measured for it on sqlite3.c (542,731 body tokens; -O0 budget
46.61 M cycles in #5520):

| item | information | Buster status and cost |
| --- | --- | --- |
| jump tables | the case values and labels (already in `eng->switch_cases` when the dispatch is emitted after the body), each label's offset at the function's flush | implemented as chains; the table needs min/max over the cases and one int32 per value in range: ~1,300 cases, ~2,600 fewer mops than today |
| P (promotion) | def-use and SSA over the function | prototype B1 (#5523): 74.17 M cycles:u, gate ≤ 24.42 M — fails |
| R (global allocation) + K (selection) | liveness, interference or coloring order, block frequencies for dispatch loops (#5680) | prototype B2 Sweeps 2+3: 48.16 M cycles:u, gate 31.0 M — fails |
| capture for I | the whole unit's bodies | M1a (#5522, merged): 4.22 M cycles |
| I (inlining) | call graph, callee sizes, one more copy of every inlined body through Sweeps 2–3 | proposed (#5520 M3, bake-off B3) |
| C, S | CFG, value numbering | proposed (#5520 M2 Sweep 1) |
| G, L, V | memory SSA / alias, loop nest, dependence | proposed (#5520 M2/M3, T1–T5 #4967–#4971) |

So today's prototypes for the P+R part alone (capture + B1 + B2 = 126.6 M cycles) cost 2.7× the -O0 budget before
any inlining; `P.KRM`, the part they would deliver, closes 0.77 / 0.83 / 0.67 of the gap.

## Status of the work this touches

- **Implemented (main `da64b940`):** Wavefront -O0: scalars homed in callee-saved registers (#5300), dead callee-save
  pushes trimmed (#5302), `switch` as linear chains, struct copies of 1–32 B as 8-byte moves and `rep movsb` above,
  `%rbp` frames with a ≥ 256-byte floor, `always_inline` parsed and not honored.
- **Experimental prototypes (merged, no executable optimized code):** M1a capture (#5522), B1 IR builder and B2
  Sweeps 2+3 (#5523/#5620, both failing their gates), WfOptIr interpreter and verifier (#5524 partly).
- **Proposed designs:** #5520 M2 (Sweep 1 scalar list, selector, RA with phi coalescing, layout), M3 (unit IPA and
  inlining bake-off B3, loop engine), M4; #5287 vector struct copies; #5683 frame splitting; #5680 dispatch-loop
  weights for K-RA; #5677 region table; B4 encoder (#5525).
- **Historical:** the legacy Tier 0 / Tier 1 / IR middle-end, deleted in #5156, and its records: the Tier 1 ladder
  (`tier1-quality-138-2026-11-12`: speedtest1 and Lua, one removal at a time around -O2), #1217 (address arithmetic
  and jump tables 15–18% of Tier 1's gap), #3894 hot-first layout (cycle-neutral to −1%), #5321 4-mop peephole (NO-GO).

## What is new against the backlog

- The full interaction lattice (every subset of S C G I L V, 16 back-end corners, 147 builds) on three programs, with
  Shapley values and pairwise effects; the 2026-11-12 ladder removed one family at a time from -O2 on Tier 1 and could
  not see the P×R complementarity or the RAD S×C×I synergy.
- Switch chains cost 0.28 of SQLite's whole gap and need no optimizer. Jump tables were investigated for the deleted
  Tier 1 (#1217); no Wavefront issue covers them, and the new evidence is a measurement of Wavefront's current code.
- The `%rbp` cost of clang -O0 is retire-time resyncs, and Wavefront's code does not have it on SQLite or Lua: frame
  pointer removal is not worth Wavefront's time there.
- Ordering for #5520: P only with R; I second; C and S third; G, L and V last (or for Track 2 only).

## The experiment: dense jump tables in Wavefront's switch dispatch

Filed as [buster#5744](https://github.com/buster14a/buster/issues/5744).

**Change.** In `wf_emit_switch_dispatch_cold` (`c_wavefront_lower.c`), when a switch has ≥ 4 cases and its value
range is ≤ 10 × its case count (`case a ... b` ranges count their span), emit
`lea -lo(%rax),%eax; cmp $(hi-lo),%eax; ja default; lea table(%rip),%r11; movslq (%r11,%rax,4),%rax; add %r11,%rax;
jmp *%rax` instead of the chain, and a table of int32 differences `label − table` (no relocations if the table sits in
`.text` after the dispatch; resolved where the encoder resolves rel32 label fixups). 64-bit selectors subtract at full
width first. Keep the chain for sparse or small switches.

**Prediction (from `wf-id+sw`, 3 rounds on the 9700X).** speedtest1 user cycles −15.0% (1,375–1,380 → 1,169–1,172 M),
retired instructions −22.0%, mispredicts unchanged; RAD −1.4%; Lua 0. Compile throughput unchanged or better: the
dispatch shrinks by ~2,600 mops in sqlite3.c (of 277 K emitted instructions) and the table costs a min/max over the
case list that the engine already holds.

**Acceptance (9700X, Release builds of `main` and the change, 5 interleaved rounds, CPU 2, outputs verified):**
1. speedtest1 user cycles ≤ 0.88 × main's, and retired instructions ≤ 0.80 × main's.
2. speedtest1 retired mispredicts ≤ main's + 0.3 M.
3. Lua (five scripts) and radbin user cycles ≤ 1.005 × main's.
4. Compile cycles of sqlite3.c and raddbg (`wf_bench`) ≤ 1.003 × main's; `wf_gates` pass; speedtest1's verify hash,
   Lua's outputs and radbin's output identical.

**Engineering cost.** About 1–2 days: the dispatch emitter and density rule (~80 lines), a table fixup kind in the
encoder's label resolution (~60 lines), tests through `wf_gates` and the existing switch fixtures, and one A/B of about
ten minutes of lock time in short holds.

**Abandon if** speedtest1 improves by less than 8% with the tables in place (then the rewrite's gain came from
something else, though `wf-id` already isolates assembler encoding and layout at 0.6%); or mispredicts rise by more
than 2 M (the indirect-branch predictor losing what the chain's direct branches predicted, 60 M cycles at 30 each);
or compile cost rises by more than 0.3% (the table work is not as free as the case list suggests).

What it would not settle: everything from P, R, K, M and I, which is still 0.65–0.95 of each program's gap and needs
#5520's optimizing path within its budget. Lattice-derived runtime gates for those slices: a P+R slice must reach the
`P.KbM` row (0.78 / 0.74 / 0.68) or `P.RM` (0.74 / 0.60 / 0.61) without K; with inlining the `PI` row (0.94 / 0.92 /
0.89); with C and S the `PSCI` row (1.00 / 0.97 / 0.99).

## Method details

- **Revisions:** `buster14a/buster` `da64b94016ebf1955bc159c2084f91431dac440a` (`buster-wf-cc` sha256 `8aac9f43…ca74`),
  `buster14a/buster-performance` `398f74009120a3d57822fafc90c2a373207d22b0` at the start. clang/opt 23.1.8 (Ubuntu
  `8bd1f7f0e771`). SQLite 3.53.2 (amalgamation from buster's corpus), speedtest1.c sha256 `b5eaf4bb…`; Lua 5.4.8;
  RAD Debugger `5b0d5f6` (radbin, single unit, `-U__clang__ -U__SSE2__` as Wavefront sees it; input `raddbg_c0g`,
  sha256 `224962d0…`); Track 2 and array loops from buster's `tests/wavefront`.
- **Families** (`tool/cfg.py`): P = sroa, mem2reg; S = instcombine, early-cse, reassociate, sccp, bdce, adce,
  constraint-elimination, correlated-propagation, …; C = simplifycfg, jump-threading, speculative-execution,
  tailcallelim, …; G = gvn, dse, memcpyopt, mldst-motion, loop-load-elim; I = inline, function-attrs, ipsccp,
  globalopt, deadargelim, called-value-propagation; L = licm, loop-rotate, unswitch, indvars, idiom, deletion,
  unroll, interchange, distribute, sink; V = loop-vectorize, slp-vectorizer, vector-combine. K = SelectionDAG (off:
  FastISel); R = greedy allocation (off: fast; `b`: basic); M = CGP, LSR, machine CSE/LICM/sink, peephole, tail
  duplication, branch folding, block placement, shrink wrapping, … `always-inline` and `lower-expect` stay in every
  pipeline, so I's share excludes mandatory inlining. Front end: `clang -O2 -Xclang -disable-llvm-passes
  -march=znver5`; passes keep their -O2 positions.
- **Fidelity:** `PSCGILV` reproduces clang -O2 (identical lvm.c text; speedtest1 text 1,349,676 vs 1,350,172; cycles
  within 1%); `0.0+fe0+be0` reproduces clang -O0 (sqlite3.o text 1,080,768 vs 1,080,807, same cycles).
- **Verification** (`results/verify.tsv`, 146 builds): speedtest1 `--verify` hash `1248168 a7fa3957…`, Lua outputs
  `8fc66d786a435d16`, radbin output `ecc7c46a90792c2e`, Track 2 T1–T5 PASS; array-loop digests differ only where FMA
  is absent (Wavefront and its variants, the x86-64 builds).
- **9700X protocol** (`bp/`): `queue_v1.sh` takes one `exclusive.sh` hold per plan line; `run_chunk_v1.sh` runs each
  configuration's programs under `perf stat` pinned to CPU 2 with outputs on `/dev/shm`; groups of five events (the
  NMI watchdog holds a sixth counter). Rounds 1–5 cover all 136 lattice and reference builds (5 rounds for 131 of them,
  3 for five); rounds 41–43, 51–53,
  61–63, 71 and 81–89 the frame-pointer and rewrite variants, interleaved in rotated orders. 0 failed runs
  (`results/status.tsv`).
- **Analysis:** `tool/aggregate.py` (medians over rounds; `runs.tsv` has every run), `tool/analyze.py` (shares,
  Shapley values, factorial main and pairwise effects in ln(cycles), portfolios, greedy path, counter tables),
  `tool/profile.py` (cycle samples joined with disassembly), `tool/compile_cost.py`.
- **Caveats:** the lattice measures LLVM's implementations, and a Buster family can be stronger or weaker; shares are
  path-dependent, so both the greedy path and Shapley values are given; RAD is one workload; Lua's gap is five scripts
  summed; the rewrites approximate compiler changes (frame sizes and register use unchanged); the `always_inline`
  estimate is a sample count.

## Files

- `results/tables/analysis.md`: every table above and more (foundation, mid-end, portfolios, layout, cheap back ends,
  counter paths, Track 2 and array loops with per-kernel Shapley values); `all-configs.md`: every configuration;
  `counters.md`: every counter of every run.
- `results/runs.tsv`, `prog.tsv`, `mech.tsv`, `t2.tsv`, `al.tsv`: the 9700X data; `build.tsv`, `verify.tsv`,
  `compile_cost.tsv`, `profile.md`, `o2_pipeline.txt`, `SHA256SUMS-binaries.txt`.
- `tool/`: build, verification, rewrite and analysis scripts (run from a study directory; see each file's header).
- `bp/`: the scripts and plans run on the 9700X.
- `raw-9700x-out.tar.xz`: every `perf stat` CSV and harness output (archived; see `ARCHIVED.tsv`).
