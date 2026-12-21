# Edge hoist, tail merge and rare-call sink census on B2's machine ops (buster#5681)

The census that [buster#5681](https://github.com/buster14a/buster/issues/5681) asks for before building any of its three
transforms. The input is the allocated machine ops (`WfOptPhysMop`) that main's B2 engine
(`c_wavefront_opt_b2_soa.c`) makes from the frozen `WFIRBIN1` dumps of `sqlite3`, `lvm` and `raddbg`. This is a
count only: no transform was built, and nothing runs the generated code. 2026-12-21.

## Result

| | `sqlite3.wfir` | `lvm.wfir` | `raddbg.wfir` |
|---|---:|---:|---:|
| Ops: block ops + edge ops + stub `jmp`s | 236,801 + 17,253 + 1,366 | 15,557 + 855 + 96 | 757,168 + 33,049 + 2,281 |
| Estimated bytes (size model, below) | 981 K | 58 K | 3.44 M |
| Edges with moves: at the source's end / at the target's head / critical (a stub) | 8,977 / 0 / 1,366 | 363 / 0 / 96 | 21,400 / 0 / 2,281 |
| Ops on critical edges | 1,972 (11.4% of edge ops) | 106 (12.4%) | 3,878 (11.7%) |
| **1. Edge hoist** | | | |
| Critical edges out of a two-way branch | 1,330 | 96 | 2,214 |
| ... register-only, flag-free ops | 648 | 61 | 942 |
| ... and the registers they write are dead on the other side | 583 | 61 | 858 |
| ... and the flag setter does not read them (moves go before the `cmp`, fusion kept) | **378** (407 moves) | **57** (58 moves) | **415** (463 moves) |
| Loop-weighted `jmp`s saved / `mov`s added on the other side, share of `w_mops` | 0.175% / 0.168% | 0.381% / 0.381% | 0.012% / 0.014% |
| Same with #5680's fan-out-scaled weights | 0.193% / 0.196% | 0.480% / 0.477% | 0.012% / 0.014% |
| Hoists whose other side is colder (strictly fewer weighted ops) | 39, net 0.016% of `w_mops` | 2, net 0.0001% | 46, net 0.0003% |
| Hoists at equal weight on both sides (one `jmp` against one `mov`) | 326 | 55 | 297 |
| **2. Tail merge** | | | |
| Shared tails of two ops or more, ops saved | **6,957 (2.72%)** | **1,562 (9.46%)** | **38,187 (4.82%)** |
| ... estimated bytes saved | 29.3 K (2.99%) | 5.1 K (8.85%) | 127.4 K (3.70%) |
| ... of which in return tails | 2,416 ops | 91 ops | 7,962 ops |
| ... between blocks at the same loop depth | 6,777 ops | 1,540 ops | 37,944 ops |
| Shared ops that are edge moves / spill or reload / constant materializations | 3,135 / 2,611 / 858 | 240 / 68 / 133 | 2,096 / 1,145 / 9,973 |
| **3. Rare-call sink** | | | |
| In-loop triangles: a branch to a block that calls and rejoins the other side | 574 | 100 | 1,544 |
| ... with the call on the equal or zero side | 163 | 3 | 538 |
| Loop weight of the branching blocks, share of `w_mops` (all / equal side) | 0.556% / 0.222% | 0.657% / 0.001% | 0.282% / 0.083% |
| In-loop branches to a block with no successor (return, `ud2`) | 665 | 12 | 1,228 |

The census build reproduces the B2 record's quality line exactly on all three dumps (`pmops`, `edge`, `crit_stubs`,
`w_mops`, `w_edge`), and so does main's `wf_opt_b2_test --verify`: main's K-RA output equals the record's.

1. **Edge hoist: drop.** Edge moves need a block of their own only on critical edges: a block with one successor
   takes its moves at its end, and no edge with moves goes into a block with one predecessor. Those critical edges
   carry about 12% of the edge ops on every corpus. On 378, 57 and 415 of them the moves could go before the branch.
   Almost all of those edges are at the same loop depth as the branch's other side, so the hoist trades one `jmp` on
   one side for one `mov` on the other. Under loop weights, with or without the fan-out scaling, the saved `jmp`s and
   the added `mov`s cancel. The edges where the other side is colder add up to 0.016% of `sqlite3`'s weighted ops and
   less elsewhere. Even counting each saved `jmp` as free and each added `mov` as zero cost, the ceiling is 0.175%,
   0.381% and 0.012% of weighted ops. The bytes saved are the stub `jmp`s: at most 756, 114 and 830 B. Forge's
   finding that hoisting before a latch branch cost +0.2% to +0.6% instructions agrees with this: these edges have no
   cold side to put the moves on.
2. **Tail merge: the largest of the three, a code-size transform, and not buildable yet.** It shares 2.7%, 9.5% and
   4.8% of the ops (about 3.0%, 8.9% and 3.7% of the bytes) at no added jump, because every block that shares a tail
   already ends in a `jmp` to the same target. Two functions show where the shared tails come from:
   - `sqlite3VdbeExec`: 2,473 of its 13,784 ops (17.9%, an estimated 23.4% of its bytes). 2,414 of those ops are edge
     moves and 2,063 are spill or reload ops, so the shared tails are the reload sequences on the opcode handlers'
     edges into the join after the `switch`. Those reloads are the slot-web question of buster#5680 (point 3): if the
     phis there kept their values in their slots, the moves would not be emitted at all, and there would be nothing
     to merge.
   - `luaV_execute`: 1,435 ops (10.4%). 60 of its pairs are one 24-op block repeated: 61 handler tails at loop depth
     3 that all end in the same sequence before the jump to the dispatch block (a reload, the instruction fetch, its
     shifts and masks: Lua's `vmfetch`). The source macros already make these equal before allocation
     (`out/show_luaV_execute.txt`). Merging them would put one copy where the handlers now jump, which a later
     tail-duplication of the dispatch jump (threaded dispatch) would have to undo.

   raddbg's shared tails are mostly constant materializations in short repeated blocks (9,973 of 38,187 ops).
   Nothing on main encodes `WfOptPhysMop` yet (buster#5525's landed slice is the EVEX fixture encoder), so neither
   the bytes nor any runtime effect can be measured. The case for it is code size: about 3–9% of the bytes.
3. **Rare-call sink: not a pass of its own.** The triangles exist (574, 100, 1,544 in loops). Their branching blocks
   are 0.56%, 0.66% and 0.28% of the weighted ops (0.22%, 0.001% and 0.08% with the call on the equal or zero side).
   What sinking saves is one taken branch each time such a block runs, and only if the block layout would otherwise
   put the call block in the common path. That makes it a rule of Sweep 3's hot/cold layout (buster#5520): treat the
   calling side of an in-loop triangle as cold, like the side that ends in `ud2` or a return. Its value can only be
   measured once that layout and an encoder exist.

**`sqlite3VdbeExec`'s edge ops, as the issue asks.** It has 3,383 edge ops, 24.7% of its ops. 3,315 are on forward
edges and 2,800 go into blocks with eight or more predecessors. 1,944 leave blocks inside the `switch`'s arms
(fan-out scale above 1). By kind, 2,179 are reloads, 647 spill stores and 557 register moves. Only 72 of its edges with
moves are critical (92 ops). Under #5680's fan-out-scaled weights its `w_edge` falls from 346,706 to 59,518 (0.17x):
most of the weighted edge cost is the dispatch's arms. For `luaV_execute` it falls from 863,810 to 32,943 (0.04x). So
the dispatch loop accounts for most of these edge ops, and they are reloads into the join, which is #5680's
problem; edge hoisting does not reach them.

## Method

- **Engine.** `scripts/census_5681.c` includes main's `c_wavefront_opt_b2_soa.c` and runs `wf_b2_soa_run_func`
  with certificates on (`record_certs = true`, whose op stream is bit-identical to the off state, as
  `wf_opt_b2_test --verify` checks), so each reachable block's entry state (`bb_entries`, values in registers or
  slots) is available. The physical live-in registers of a block are the registers of its entries.
- **Weights.** `10^min(depth, 4)` from the engine's exact loop depths, as the B2 record's quality table. An edge
  weighs the shallower of its two blocks, and a stub `jmp` counts on critical edges, as `wf_b2_accum_stats` counts
  them. The fan-out scaling follows #5680's proposal. A block that is a direct successor of a multiway branch which
  dominates it, and that has at most two predecessors, weighs `1/D` of the branch, where `D` is the branch's count of
  distinct successors. The scale multiplies through nested switches and resets where the loop depth falls. Joins (the
  block after a `switch`) keep their full weight.
- **Edge hoist conditions** (from Forge's `edge_hoist.rs`, the conditions only). The edge is critical and leaves a
  two-way branch, so it needs a stub. All its ops are register-only and flag-free (`mov` register, `xchg`, `mov`
  immediate, `lea`, an FP constant from read-only data). The registers they write are neither live into the other
  successor nor read by the other edge's own moves. "Before the setter" also requires that the `cmp`/`test` before
  the `jcc` does not read them; the moves can then go before it, which keeps Zen 5's compare-and-branch fusion.
  Placing them between the two instead loses the fusion and allows the "between" counts (583, 61, 858). One caveat
  for the implementation, not the count: a zero `mov` immediate must stay a `mov`, not become a flag-writing `xor`.
- **Tail merge.** For each block that ends in a `jmp` (all 20,750 one-successor blocks of `sqlite3` do) or a `ret`,
  the census takes its ops before the terminator, followed by its out-edge's moves (plus the `ret`, for returns), and
  groups them by target. Within a target, the sequences are sorted by their reversed ops (full 16 B equality). Summing
  each adjacent pair's common suffix, where it is at least two ops, counts what a suffix trie would share. The `ret`
  epilogue is not in the ops, so return tails are undercounted.
- **Rare-call sink.** The shape is a block at loop depth 1 or more, ending in a `jcc`, with a successor S of one
  predecessor and one successor. S contains a `call` and its successor is the branch's other side. "Equal or zero
  side" means the `jcc` is `e` and targets S, or is `ne` and targets the other side.
- **Size model.** No `WfOptPhysMop` encoder exists on main, so bytes are an estimate. A general-register op is
  opcode + ModRM, plus a REX byte for 64-bit width or `r8`–`r15`, plus `66` for 16-bit. A vector op is 4 bytes. Add
  the displacement (0, 1 or 4 bytes; 4 for RIP), a SIB byte for an index, and the immediate (1 byte for the short
  form, else 2 or 4). Fixed sizes: `mov r64, imm64` 10, `call rel32` 5, `ret` 1, a stub `jmp` 5. Op counts are exact;
  the byte shares are the model's.
- **Sanity checks**, printed with each total. Every `jcc` follows a flag setter and targets one of its block's two
  successors. Every one-successor block ends in a `jmp`, except one block in raddbg.

## Inputs

The dumps had been deleted from the 9700X, so they were regenerated there under the lock with `wf_opt_b1_test` built
from buster `61e506226c9f`, the B2 record's base, with the B1 record's flags (`scripts/5681-dumps.sh`,
`logs/dumps-run.log`). `sqlite3.wfir` and `lvm.wfir` are byte-identical to the B2 record's. `raddbg.wfir` has the
record's 3,359 functions and 939,445 rows but another hash, as every regeneration so far has had. Hashes are in
`meta/env.txt`.

## Reproduce

```bash
# on the 9700X, under exclusive.sh, with wf_opt_b1_test built static for znver5 from buster 61e506226c9f
./scripts/5681-dumps.sh
```

```bash
# anywhere with the host ISA, from buster 52cba9610ffd (or any main whose K-RA output still matches the record)
clang -std=c17 -O2 -march=native -fno-strict-aliasing -Wno-unused-function -Isrc -Itools/wavefront census_5681.c -o census_5681
./census_5681 sqlite3.wfir sqlite3VdbeExec yy_reduce > out/census_sqlite3.txt
./census_5681 lvm.wfir luaV_execute > out/census_lvm.txt
./census_5681 raddbg.wfir rd_frame > out/census_raddbg.txt
CENSUS_SHOW=luaV_execute ./census_5681 lvm.wfir | grep SHOW > out/show_luaV_execute.txt
```

## Files

- `scripts/census_5681.c`: the census (counting only; not for merging).
- `scripts/5681-dumps.sh`: the dump regeneration on the 9700X.
- `out/census_*.txt`: per-corpus totals and the named functions. The fields are labelled; `hoist`, `hoist_ok` and
  `hoist_w` are transform 1, `tail` transform 2, `callsink` transform 3.
- `out/show_luaV_execute.txt`: `luaV_execute`'s shared tails of 17 ops or more, as op codes (`e` marks an edge move).
- `logs/dumps-*.log`: B1's output for each dump; `logs/dumps-run.log`: the locked run.
- `meta/env.txt`: tools, flags and hashes.
