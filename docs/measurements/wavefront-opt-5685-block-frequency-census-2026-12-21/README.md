# Static block-frequency rules against counted execution (buster#5685)

- **Issue:** [buster14a/buster#5685](https://github.com/buster14a/buster/issues/5685) (part of
  [#5520](https://github.com/buster14a/buster/issues/5520) `M2`, Sweeps 2 and 3; extends
  [#5680](https://github.com/buster14a/buster/issues/5680)'s weight column).
- **Date:** 2026-12-21. **Revision:** buster `main` `e5323c4` with `patches/census.patch` (census-only: it changes no
  `.wfir` byte, checked with `cmp` for both units). `raddbg.wfir` came from B1 at `61e506226c9f` (the
  [B2 record](../wavefront-opt-b2-5523-2026-12-20/README.md)'s base) on `benchpress`, because current `main`'s B1
  refuses `raddbg_main.c` (`_Complex types are not supported`, from #5562), there as here.
- **Where:** a cloud container (Xeon, AVX-512; clang/llvm-cov 23.1.8). Nothing here is a timing: the 9700X ran one
  `raddbg.wfir` dump under `exclusive.sh` (`scripts/radrun-9700x.sh`).
- **Verdict: drop the rules.** No static rule set gets near the issue's kill criterion. On `sqlite3VdbeExec`, laying
  out by counts takes the blocks that run 1,000 times or more from 490 to 360 lines (Cuik's trace placement), or to 339
  (#3894's hot-first). The best static rule set saves 12 lines (9% of 130), and the full set saves none. On
  `luaV_execute` the best saves 16 of 75 (21%), and the full set adds 6. Rank correlation with the counts is 0.08 to 0.26
  on SQLite (0.23 to 0.29 over executed blocks) and −0.21 to 0.11 on Lua. #5680's fan-out rule on its own never lays out better than depth alone. Whether
  its K-RA weights help is #5680's own `w_spills` measurement; this census gives no reason to expect a gain.

## Method

1. **Counts.** speedtest1 (`--shrink-memory --reprepare --stats --journal wal --size 5 --testset mix1`, #3894's run
   without `--heap`, which needs MEMSYS5) and Lua 5.4.8's five scripts (`tests/wavefront/lua`), built `-O0` with clang's
   source coverage (`-fprofile-instr-generate -fcoverage-mapping`) from **`clang -E -P` output** of `sqlite3.c` and
   `lvm.c`. Preprocessed, every token a macro expanded has its own line and column, so a block inside a macro body
   (Lua's `vmfetch`, `Protect`, `checkGC`) reads its own region's count, not the macro call's. speedtest1 completed
   all of mix1 (exit 0, `meta/speedtest1-tail.txt`). It needs `-DSQLITE_ENABLE_RTREE`, which the `.wfir` lacks;
   `sqlite3VdbeExec`'s tokens are the same either way (aligned 99.99%).
2. **Block → token.** `patches/census.patch` gives B1 a token cursor (`BUSTER_WF_CENSUS`, never in a product). The
   statement loop, each expression atom, each operator push and the operator token before reductions all update
   it. Each SSA draft instruction takes the cursor active when it was emitted, and a block keeps the tag of its first
   non-phi instruction. `wf_opt_b1_test --census-out` writes every block's body-relative token and the body's token
   kinds.
3. **Token → count.** `scripts/wf_freq_census.c` aligns the wavefront's body tokens to clang's `-dump-tokens` of the
   preprocessed file: kinds only, adjacent string literals collapsed, greedy alignment with 8-token
   resynchronisation. 28,589 of 28,593 tokens align for `sqlite3VdbeExec`, 43,370 of 43,370 for `luaV_execute`. A
   block's count is the `llvm-cov export` segment count at its token's line and column, with three corrections:
   - a block tagged with the token right after an `if`/`while`/`switch` condition's `)` is read at the `)`. B1 runs the
     condition's last reduction (and materialises its loads lazily) on that next token, which llvm-cov counts inside
     the branch. This moves 377 / 133 blocks;
   - a glue block (phis and one `br`), or a block B1 synthesises at the body's end (the shared computed-goto
     `indirect_br` of `luaV_execute`, the final return), takes the sum of its predecessor edges: an edge from a
     one-successor block counts the whole block, an edge of a two-way branch counts the block minus the other arm.
     Such blocks are tagged with a label, `case` or `}` token, whose count includes every `goto`. This applies to 506 / 88 blocks.
   - **residual error:** after these, 33 of 1,821 (`sqlite3VdbeExec`) and 14 of 947 (`luaV_execute`) blocks still count
     above their predecessors' sum, mostly lazily materialised right operands of `&&`. Every result is given twice:
     raw, and with each block clamped to its predecessors' sum in one RPO pass (125 / 40 blocks change). The verdict
     is the same in both.
4. **Rules** (`fc_analyze`): loops are natural loops by dominators, as `wf_b2_compute_exact_loop_depth` finds them,
   and the depth is the number of loops containing the block.
   - `D`: `10^min(depth, 4)`, today's `K-RA` weight (`wf_b2_soa_ra_ensure_weights`).
   - `F` (#5680): a single-predecessor block inherits `pred × 1/n` through an `n`-way `br_table`/`indirect_br`.
   - `P`: a single-predecessor block inherits `pred × 0.5` through a two-way branch.
   - `X`: a two-way branch with one target leaving the innermost loop gives 0.1 to that target and 0.9 to the other.
     Blocks whose every path returns get ×0.1 if inside a loop, and blocks whose every path ends in `unreachable` or a
     noreturn call get ×1e-4. Each factor applies once, where such a path begins.
   - `Cuik`: `tb_compute_synthetic_loop_freq` literally: `8^depth`, a single-predecessor block inherits pred × 0.5,
     a block ending in `ret` 0.1, one ending in a trap or unreachable 1e-4, all absolute
     ([Cuik `loop.h`](https://github.com/RealNeGate/Cuik/blob/23339ab6a084bcdf3907869524ed4e3ce8dc3812/tb/opt/loop.h#L1189-L1236)).
     The census takes the rules, not code.
5. **Layouts.** "plain" is B1's block order. "counted trace" and every "static" row use Cuik's trace placement
   ([`bb_placement.h`](https://github.com/RealNeGate/Cuik/blob/23339ab6a084bcdf3907869524ed4e3ce8dc3812/tb/opt/bb_placement.h)):
   edges sorted by frequency, joined along non-back edges (RPO index), traces placed entry first, then by their head's
   frequency. For counts, an edge's frequency is the source's count if the source has one successor, the target's if
   the target has one predecessor, else the smaller of the two. "counted hot-first" is #3894's: blocks counted at
   least T first, in plain order. A block's bytes are B2's `WFMOP1` ops (its pmops plus the edge moves on its
   out-edges) × B. Lines are the distinct 64-byte lines that blocks counted ≥ T touch, with blocks laid end to end
   and no jumps added.

## 1–2. Correlation and lines on the two dispatch functions

Blocks: `sqlite3VdbeExec` 1,823 reachable, of which 957 run once or more and 718 a thousand times or more (depth
histogram 0:247, 1:1,334, 2:242; entry count 77,633). `luaV_execute` 948 reachable, 370 and 333 run (depth 0:2, 1:3, 2:43,
3:887, 4:13). With nearly every block at one depth, today's `D` cannot tell a rare handler from a hot one. The B1
record's `loops=` field counts something else: B2's natural-loop search finds 31 and 7 loops here.

Spearman rank correlation of each rule's weight with the count (raw counts; `out/*.summary.txt` has the clamped
variant):

| Rule | `sqlite3VdbeExec` all / executed | `luaV_execute` all / executed |
| --- | --- | --- |
| `D` (today) | 0.176 / 0.227 | −0.207 / −0.064 |
| `D+F` | 0.076 / 0.267 | −0.081 / −0.036 |
| `D+X` | 0.199 / 0.289 | −0.181 / −0.046 |
| `D+P+X` | 0.258 / 0.263 | 0.113 / 0.024 |
| `D+F+P+X` (all) | 0.216 / 0.289 | 0.046 / 0.007 |
| `Cuik` | 0.212 / 0.280 | 0.114 / 0.028 |

64-byte lines that the blocks run ≥ 1,000 times occupy, at B = 4 bytes per op (B = 3 and 5 and T = 1 are in
`out/*.summary.txt`; they order the same):

| Layout | `sqlite3VdbeExec` raw | clamped | `luaV_execute` raw | clamped |
| --- | --- | --- | --- | --- |
| plain (B1 order) | 490 | 458 | 442 | 440 |
| counted, trace placement | **360 (−130)** | 332 (−126) | **367 (−75)** | 353 (−87) |
| counted, hot-first (#3894) | 339 (−151) | 319 (−139) | 358 (−84) | 353 (−87) |
| static `D` | 478 (−12) | 449 (−9) | 426 (−16) | 424 (−16) |
| static `D+F` | 492 (+2) | 463 (+5) | 447 (+5) | 443 (+3) |
| static `D+X` | 486 (−4) | 451 (−7) | 426 (−16) | 424 (−16) |
| static `D+P+X` | 488 (−2) | 458 (0) | 440 (−2) | 435 (−5) |
| static `D+F+P+X` (all) | 490 (0) | 460 (+2) | 448 (+6) | 443 (+3) |
| static `Cuik` | 494 (+4) | 461 (+3) | 449 (+7) | 445 (+5) |

The plain row is the size #3894 found on Tier 1's code (489 lines for its 787 blocks run ≥ 1,000 times); here
it is 490 lines for B1's 718 such blocks, sized from B2 op counts. **Kill criterion** (static recovers ≥ half of the counted order's reduction: 65 lines on
SQLite, 38 on Lua): no rule set reaches it. The best static rows are `D` and `D+X`: 12 of 130 lines on SQLite (#3894's
loop-first rule had 20 of 183) and 16 of 75 on Lua. The full set gains nothing.

**Why the rules fail here:** what is hot is a few opcodes, not a CFG shape. In `sqlite3VdbeExec` 5 of the switch's
148 single-predecessor arms take 60.5% of the arms' 5.55 M runs (10: 72.9%, 20: 83.8%), and 44 never run. In
`luaV_execute` 10 of 83 take 69.8% (20: 91.5%), and 35 never run. `F` gives every arm the same 1/n. `P` and `X` rank
paths inside an arm, but the error and return paths they push down already sit outside the natural loop, at
`10^0` (see below). (Counted from `out/*.blocks.list`, the arms being the blocks whose only predecessor is the dispatch
block, bb13 and bb93; the command is in "Reproducing".)

## 3. Blocks each rule touches (`out/touch.txt`)

| | `sqlite3.wfir` | `lvm.wfir` | `raddbg.wfir` |
| --- | --- | --- | --- |
| functions / reachable blocks | 2,544 / 42,012 | 32 / 1,408 | 3,359 / 86,781 |
| blocks in a loop / loops | 14,866 / 1,529 | 1,060 / 14 | 51,216 / 5,766 |
| multiway branches; their single-pred arms | 89; 1,058 | 4; 104 | 733; 9,034 |
| single-pred arms of two-way branches | 23,915 | 778 | 40,696 |
| loop-exit edges | 2,688 | 26 | 8,440 |
| ret-bound blocks inside a loop | **0** | **0** | **0** |
| trap-bound blocks (`unreachable` terminators; blocks calling a noreturn function) | 0 (0; 0) | 14 (0; 14) | 1,150 (201; 730) |
| blocks whose weight differs from `D`: `D+F` / `D+X` / `D+P+X` / all / `Cuik` | 5,061 / 5,943 / 23,374 / 24,064 / 32,901 | 315 / 83 / 786 / 876 / 1,291 | 18,042 / 17,497 / 42,988 / 49,203 / 71,979 |

- **The return rule touches nothing** as the issue states it ("path ends in `RET` without rejoining its loop"). A
  block whose every path returns cannot reach a back edge, so it lies outside every natural loop, and `D` already gives
  it `10^0`. Only Cuik's absolute form (every block ending in `ret` = 0.1) changes weights, and it lays out no better
  (table above).
- **`noreturn` does not reach `WfOptIr`.** The opt front end records `BUSTER_WF_OPT_ATTR_NORETURN`
  (`c_wavefront_opt.c`), but B1 ends no block after such a call. It emits `unreachable` only for `__builtin_trap` and
  for label blocks that nothing reaches (`c_wavefront_opt_b1_common.c`, `c_wavefront_opt_b1_sink.c`). The census found
  noreturn callees by name from clang's AST (`meta/*.noreturn`): SQLite marks none of its own functions noreturn,
  Lua marks its `luaG_*` errors and `luaD_throw`, and RAD has only libc's.
- **`__builtin_expect` does not reach `WfOptIr` either:** the B1 sink returns its first argument and drops the hint
  (`c_wavefront_opt_b1_sink.c`, `WF_TOK_KW_BUILTIN_EXPECT`).

## Compile cost

Not priced: the census builds no column. As the issue estimated, the rules would cost one multiply per block in an
existing sweep, plus an edge sort for the layout, but they buy nothing on these inputs.

## What this leaves open

- Profile-guided layout still works where #3894 measured it (−0.84% to −1.08% cycles). The census shows that no
  profile-free stand-in for it, built from these CFG rules, comes close on the two dispatch functions. A layout lever
  would need a profile input (#3894's conclusion) or rules about which opcode is hot, which the CFG doesn't carry.
- `luaV_execute`'s count correlation is weak to negative for every rule, so depth weights also misorder its blocks for
  `K-RA`. #5680's spill measurement is the place to see whether that costs spills.

## Files

- `patches/census.patch`: the B1 cursor and `--census-out` (against `e5323c4`).
- `scripts/wf_freq_census.c`: the census tool (`fn` and `touch` modes; `FC_LIST=1` lists every block's token, count and
  edges; `FC_DEBUG=1` the blocks above their predecessors' sum). `scripts/run.sh` reproduces every file in `out/` from
  a clean directory; rerun in a second directory, it matched them byte for byte. `scripts/radrun-9700x.sh`: the
  `raddbg.wfir` dump.
- `out/{sqlite3VdbeExec,luaV_execute}.summary.txt` (all tables, both count variants, B = 3/4/5, T = 1/1,000),
  `out/*.blocks.tsv` (per block: RPO, depth, terminator, successor and predecessor counts, ret/trap-bound, ops,
  token, count, each rule's weight), `out/*.blocks.list` (`FC_LIST` output), `out/touch.txt`.
- `meta/sha256-and-versions.txt` (inputs, `.wfir`/`WFMOP1`, profiles, token dumps, binaries), `meta/*.noreturn`,
  `meta/speedtest1-tail.txt`. The `.wfir` (12.2 MB, 0.68 MB, 39.1 MB), `WFMOP1`, the profiles and the token dumps are
  left out for size; `run.sh` remakes all of them except `raddbg.wfir`.

## Reproducing

```sh
LLVMBIN=/usr/lib/llvm-23/bin bash scripts/run.sh /path/to/buster /path/to/workdir
# raddbg.wfir: B1 at 61e506226c9f, scripts/radrun-9700x.sh on the 9700X, then put it at workdir/dumps/raddbg.wfir
# arm concentration, e.g. sqlite3VdbeExec (dispatch block 13; luaV_execute's is 93):
FC_LIST=1 bin/wf_freq_census fn ... sqlite3VdbeExec out/x 2> list
awk '{split($0,a," preds: "); split(a[2],b," succs:"); n=split(b[1],p," "); if (n==1 && p[1]==13) {match($0,/cnt=[-0-9]+/); print substr($0,RSTART+4,RLENGTH-4)}}' list | sort -rn
```

---
Agent session: [private session](https://claude.ai/code/session_01TiDLntCZqASgJ2Z9TFQBVE)
Model: Anthropic / claude-opus-5-5
