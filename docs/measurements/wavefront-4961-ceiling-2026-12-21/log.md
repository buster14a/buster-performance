# Working notes (#4961 ceiling research, session 01TiDLnw)
## 2026-12-21 census (build/ceiling/out/census_*.txt)
- sqlite body: 542,541 toks, 250,224 expr nodes (0.461/tok): 137 K leaves, 113 K operators; heights: h1 57.8K h2 29.8K h3 13.8K h4 6.7K h5+ 4.9K.
- operator extents > 64 tokens: 29 of 79 K; group > 64: 11. raddbg/lnk: ~4% > 64 (macro parens), 0.6-1% > 128.
- FUNC_BODY 21.8 M cycles / 113 K operators = 193 cycles per operator.
## Design E ("SIMD pre-parse -> RPN bytecode -> threaded executor on the engine's own state")
- S1 class masks, S2 NSV of binding powers, S3 RPN ranks by histogram+prefix sum, S4 op records {op,dst,tok,lref,rref,data}; operand refs are byte offsets of binds[id] / imm / val[ord], so scope semantics stay sequential.
- executor: replicated indirect dispatch; handlers branch-free on the common path; cold paths = existing wf_* functions; unsupported statements -> scalar statement code between ops.
## Design A (kind-partitioned): same front half, then (height,kind) partition. More complex: order-dependent state (slots, labels, rodata, relocs).
## 2026-12-21 dispatch experiment (9700X, src/dispatch.c, replicated computed goto, 26-insn handlers, op stream known in advance)
- one cold pass: sqlite 182,571 ops: 26.8 cycles/op, 0.637 mispredicts/op (=34 cycles each); raddbg 0.344, lua 0.619, shell 0.509, musl 0.537. Merged classes: no better (0.646).
- online longest-context predictor bound (src/entropy.c): sqlite 0.533 miss/op, raddbg 0.245, lua 0.502, shell 0.428, musl 0.452.
- => entropy barrier: any per-op dispatch costs >= ~0.5 mispredict/op. Design E executor alone = 4.9 M cycles on sqlite. Refutes threaded dispatch as the end point (also bounds #5725/#5736).
## 2026-12-21 E1 data-parallel parse (src/e2.c + src/wfb2.h), 9700X, sqlite bodies, 547,629 toks
- exact vs scalar reference: sqlite 2,345 / shell 447 / lua 926 / musl 1,826 / lnk 1,031 / raddbg 1,271 plain functions, 0 mismatches (after functions with handed-over constructs the depth can desync: needs a per-function restart).
- v1 (one compare+kmov per class): 13.1 c/tok, 42.4 insn/tok. v2 (GF2 bit-planes, LUT by (group,context)): 7.2 c/tok, 25.8 insn/tok, 15 mispredicts/Ktok.
  v2 phases c/tok: planes .13, typedefs .31, grammar 2.14 (36% of its insns are GPR spills), extents .59, calls .74, ranks 1.53, heights .87, sort 1.58.
- v3 plan: grammar logic on 8 words per zmm (512 tokens), lists emitted after extents with ends and classes compressed alongside, prefix/infix reducers in separate lists: ~14 insn/tok, ~3.8 c/tok.
## Design A integration (decided 2026-12-21)
P1 SIMD parse -> W1 exact sequential state walk per function (params, declarators, scope ends, call-argument leafness and temp slots, strings, symbol interning; unusual statements run through the scalar statement code with mops captured) -> W2 control walk (labels, jumps) -> attr (top-down: value-stack slot, root, dst) -> heights/sort -> K kernels per (height,class): inline fast path, cold forms call the existing wf_* helper with eng->mops/mop_count pointed at an arena -> commit: compress slots into the mop ring per function, prologue/epilogue as wf_lower_function.
- Exactness target: byte-identical .o. Real frame offsets are known in W1 because temps come only from calls with >=2 non-leaf args and index spills.
- Value in RAX/RCX/RDX pushed as a left operand needs MOV sreg: the producer's last slot is always free then.
- SETCC -> JCC fusion: consumer overwrites the producer's last slot.
- `for` step: its slots are copied to the arena at the loop's close, originals zeroed.

## Design A (kind-partitioned kernels) integrated and refuted as built (2026-12-21)
- Exact: 0 differing functions of the 2,317 it takes on sqlite/shell/lua; whole objects byte-identical with the path on.
- Same 1,641 sqlite functions (170 K tokens), 9700X stage counters: scalar 7.43 M cycles / 16.18 M insns / 131 K misses;
  batch 15.73 M / 31.32 M / 275 K (8 K-token batches), 15.59 M / 32.01 M / 262 K (32 K).
- Where: 60% of the batch path's misses are in the serial passes (walk, control, links, attributes); kernels 57..130
  cycles a node, L1D misses 67 K -> 767 K (each node touches 6-8 lines of a 700 KB batch: L2 latency), schedule
  buckets short.
- Lesson: L1 residence beats kind partition; the parse is the part worth keeping. Fusion (bpe.c): 43+64 handlers cut
  misses only 14% on sqlite (0.533 -> 0.459 per op), 18% raddbg, 15% lua.

## Design E' (predecoded evaluator behind wf_eval_expr) integrated and refuted (2026-12-21)
- Exact: 0 differing functions of the 3,709 it takes (sqlite 2,353 of 2,543 functions, 73% of tokens; lua 910/1,069;
  shell 446/546), Lua and shell objects byte-identical; sqlite.o differs only in dropped callee-save pushes of 2 functions.
- sqlite FUNC_BODY 21.92 M -> 28.00 M cycles, 49.7 -> 59.5 M insns, 372 K -> 429 K misses.
- The evaluator itself: scalar 5.95 M / 13.56 M / 96.5 K on the covered part, predecoded 6.34 M / 12.60 M / 105 K.
  Precedence climbing is already at the entropy floor: the token stream and the operation stream carry the same bits,
  and one mispredict resolves the same number of them. The parse (ranks 2.15, grammar 1.12, words .72, extents .38,
  rest .5 M) is then pure overhead.
- wf_eval_expr is 8.4 of FUNC_BODY's 21.9 M; the statement loop 3.8 M; calls about 3 M; declarations 1.5 M; the rest is
  a long tail of small functions.

## Learned statement templates (memo census, 2026-12-21; memo_census.h, inside the engine)
- Share of statement units / tokens / mops whose key was lowered before in the same compile, sqlite: kinds only 73/56/46%
  (same operations for only 51% of units); + leaf form and type 54/41/30; + member types 53/40/30 (50% same); + constants
  47/32/23. Lua 61/46/37, shell 59/63/49 (a few long repeated initializers). Hit/miss changes .36-.41 per unit.
- Ceiling about 4 M of sqlite's 21.8 M after probes and misses: not the way past the entropy floor.

## Mispredict shadow (shade.c, 9700X, 2026-12-21): vector work queued before unpredictable jumps is half free
- One pass over the real op stream, one indirect jump per op, 24-insn handlers: 26.1 cycles/op sqlite, 18.1 raddbg, 25.8 lua.
- A 31-insn 64-byte lexing step alone: 7.75 cycles (IPC 4.0, port-bound). Put before each jump it adds 3.9 / 2.35 / 3.2
  cycles; two steps add 9.2 / 7.0 / 8.7 against 15.5 alone. Cost in the shadow = dispatch slots (1/8 cycle per insn).
- Rule: in mispredict-bound code an instruction with ILP costs 1/8 cycle, in port-bound code 1/4; one mispredict = 200+ insns.

## Encoder trailing the lowering, and a branch-free encoder group (designS/trailing-encoder.diff, 2026-12-21)
- Objects identical (sqlite, shell, lua). 9700X stage sums (M cycles), base / branch-free group batched / trailing one
  group per statement: sqlite 45.66 / 45.49 / 46.01; shell 15.56 / 15.46 / 15.59; raddbg 151.0 / 151.1 / 151.9.
- The branch-free group cuts ENCODE's misses 14.4 K -> 4.0 K (raddbg 30 -> 4.6 K) and saves nothing: misses inside
  port-bound vector code were hidden already. Group = 317 insns, 99 cycles, FP1/FP2 bound.
- Trailing costs the full 99 cycles a group in FUNC_BODY plus 16 K new misses there. The shadow effect of shade.c needs
  a small kernel (31 insns); a 2 KB one is limited by the front end it is meant to hide behind.

## Skipped #if groups by demanded state (integrated, exact; 2026-12-21)
- Old scan: comment, quote and line state for every byte, 42 cycles and 0.6 misses a 64-byte block. New: find '#', drop
  what cannot name a conditional (following byte, name), and only then look backwards for the nearest comment delimiter.
- sqlite 57,388 blocks, 9,675 '#', 5,231 candidates, 13,310 blocks looked back; LEX 9.67 -> 8.61 M, stage sum -1.1..-1.2 M
  (-2.4%); cold total -1.5% sqlite, -0.7..-1.2% shell, 0..-0.5% lua. Objects identical (sqlite, shell, lua).
- Folding the name chain into one word compare: no fewer misses, slightly slower on shell and lua: dropped.
- Fuzz against an exact phase 2-3 reference (3.2 M cases): right on 99.95%, main 93.8% (main refuses `/* c */ #endif`).

## Evaluator misses by source line (9700X, wf_eval_expr, sqlite): flat; no line above 4%.
- A vector filter on the byte after '#' (v3): more instructions (LEX 17.97 vs 17.88 M sqlite, 9.71 vs 9.63 shell), same misses: dropped.

## Design C (cleaning pass before the lexer): refuted by its upper bound (2026-12-21)
- src/strip.c writes sqlite3.c with comments and splices out (9.51 -> 5.30 MB), and also blanks and empty lines (4.38 MB).
- LEX on the cleaned text, new skipper: sqlite 8.60 -> 6.48 -> 6.11 M; shell 4.56 -> 4.47 -> 4.41 M. So a free pass is
  worth at most 2.1-2.5 M of 44.4 M on sqlite and 0.1 M on shell; the pass costs 1-2 M at 0.1-0.2 cycles a byte.

## How long mispredicted branches take to resolve (IBS, sqlite, 134,920 op samples, 918 mispredicted; 2026-12-21)
- Dispatch to completion of a mispredicted branch: wf_eval_expr p10 6, median 12, p90 17; body loop 6/11/18; direct calls
  6/11/17. The minimum (a load, a compare, the branch) is 6. So resolving earlier can save at most ~5 of the ~30 cycles a
  miss costs in the lowering code (<= 1.3 M of sqlite's 44 M); the rest is refill, a fixed cost of the core.
- In the front end the branch waits for vector work: lex core median 30, expansion 34, interner 41, encoder 24, old skipper 18.

## Where FUNC_BODY's slots go (sqlite, warm; perf-stages pass 3; 2026-12-22)
- 22.17 M cycles = 177 M slots: 44.0 retire, 102.0 no ops from the front end, 7.1 back-end stalls, 24 wrong path.
- After retirement (5.5 M cycles at 8 a cycle) and stalls (0.9 M) 15.8 M are left over 378 K misses: 42 cycles a miss, against
  34 in an ideal dispatch loop. So the code footprint (90% of the samples in 47 KB; 3.7 M op-cache and 208 K L1I misses)
  costs at most ~3 M there; whole compile 5-7 M. IRPGO + splitting cut L1I misses 13-21% and op-cache misses 9-12% but
  raised mispredicts 1-5% and gained 0.6% (#5248), so layout alone does not get it back.
- LEX 44, PP 46, INTERN 52, FILE_SCOPE 41 cycles a miss by the same count.

## Function-typedef search gated on the parsed type (2026-12-22): #5740's walk over every declaration's specifiers
- raddbg FILE_SCOPE 16.3 -> 15.6 M, all stages -3.4 M instructions; cold: musl 0.989, lnk 0.991, radbin 0.990 of the skip build.

## Dispatch skeleton (#5725, #5735) on the 9700X (2026-12-22): no-go for both
- Syntax misses a token, sqlite / raddbg / lua: cascade .420/.190/.322; central .443/.233/.363; threaded .406/.206/.326.
  Cycles a token: 39.3/34.5/37.6; 39.1/35.3/37.4; 38.2/33.9/36.5. The model's 0.31 is not collected by Zen 5.
- Five warm passes over the same stream: .399 / .389: capacity, not cold start.
- Call script: .089 misses, one bp_de_redirect a token, no clears from 800 tokens ahead on; 41.3-42.0 cycles (64 KB ring), 40.8
  (fresh memory) against 38.2 threaded. Op-cache misses 2.5 -> 7.9-12.9 a token: after a decode redirect the handler comes
  through the decoders. Steering all in ~10.4-11.6 cycles a token (a miss costs 24.7 here).

## Drift of main over 2026-12-21 (611c174 .. f6e6788, 55 merges, sqlite3.c, pinned clang, each tree's own flags; 2026-12-22)
- 102.30 -> 103.53 M instructions, 648 -> 661 K mispredicts, 45.12 -> 45.87 M user cycles: +1.7%, no step above 0.4 M.
- The records' 95.4 M instructions / 41.13 M cycles at 611c174 are another setup: do not compare with them.
- Trees before 6929515 crash when built with -mllvm -enable-ipra: build each commit with its own guide's flags.
- PRs: buster#5816 (skipped groups, #5264; review found a quadratic case in long comments, fixed in 8b12b3c), buster#5818
  (function-typedef gate, #5817).

## Interner: misses deferred out of the T1S loop (branch-free hit loop, misses resolved after it): refuted (2026-12-22)
- sqlite INTERN 3.84 -> 4.07 M cycles, 10.65 -> 12.31 M instructions, mispredicts 35 -> 33 K only: the resolver's own branches
  miss instead. raddbg +0.2 M. Objects identical. Reverted.
## Build flags (combined tree, same objects; pinned clang, 4 copies, 3 placements, 7 corpora)
- phi-node-folding-threshold 8 / two-entry 16, ext-tsp placement, inline-threshold 100: mean 0.996 over 21 cells, 19 at or
  under 1.000. Alone each 0.3-0.6%; -O2, no-vectorize, function/block alignment, lower inline limits: level or worse.
## Lexer: the next block classified one iteration ahead, so that its special-byte branch finds its mask ready (2026-12-22): refuted
- That branch has 16.5 K misses on sqlite and takes 36 cycles from dispatch to completion. With the mask ready: LEX 8.68 -> 8.64 M
  (sqlite, +0.52 M instructions), 26.15 -> 26.03 M (raddbg, +2.6 M). Expected -0.43 M from the resolve time alone.
- Reading: the wait overlaps the previous block's port-bound work; an earlier redirect refills behind the same work. So the
  front end's long resolve times (28-61 cycles) are not recoverable cycles. Same as the encoder's branch-free group.
