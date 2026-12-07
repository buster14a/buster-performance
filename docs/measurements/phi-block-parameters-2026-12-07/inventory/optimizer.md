## How phi operands are read and written, by optimizer pass (read-only inventory)

All paths are under `src/buster/compiler/`. I used `grep` for `IR_PHI`, `phi`, `extra[`, `predecessor`, `ir_operand(` and `ir_unroll_extras` across the 21 files, then read every hit.

**Files with no phi-pair site:** `ir_optimize_sroa.c` has only generic operand walks and the copies it gets through unroll helpers (listed below). `ir_truth.c`, `ir_copy_pair.c`, `ir_vectorize_groups.c` and `ir_source_passes.c` have no hit at all. `ir_optimize_memory.c` mentions phis only in comments (18, 260, 292): a phi use makes a slot escape through the use list, and no pair is read. `ir_optimize_verified.c` (64) only calls ir.c's verifier. `ir_optimize_layout.c` has no phi code; its comment at 4-6 says the rewrite in `ir_optimize.c` owns phi remapping.

**Shared helpers that several sites use:**
- `ir_operand()` (ir.c:3402-3407) returns a phi operand with `.block` set to the predecessor.
- `ir_optimize_edge()` (ir_optimize.c:517-528) turns (pred, block) into a CSR successor-edge index. It is a linear scan of the predecessor's successor slice with no early exit (the last match wins).

### Site table (grouped by file)

| file:line | function | pass | class | note |
|---|---|---|---|---|
| **ir_optimize.c** | | | | |
| 517-528 | ir_optimize_edge | SCCP/DCE/rewrite helper | B | linear scan of the pred's successors, O(outdeg(pred)) per pair |
| 802-818 | ir_optimize_transfer (kind 3) | SCCP | A, B | meet over all pairs; each pair calls ir_optimize_edge then checks `work->edges[edge]`; stops early on overdefined. Cost is Σ outdeg(pred) per visit. Comment at 50-51 (#1729) says re-visits used to grow P² |
| 993-1033, 1035-1049 | ir_optimize_enqueue_block / ir_optimize_mark_edge | SCCP | C, F, H | a newly executable edge into an already executable block re-queues all its leading phis. 16-lane `cmpeq IR_PHI` plus compress-store into the queue; stops at the first non-phi lane (`if (active != valid) break;`) |
| 1180-1190 | ir_optimize_sccp_worklist | SCCP | (A support) | constant phis are deferred so one visit meets a whole wave; reads rows only |
| 1437-1446 | ir_optimize_mark_operands | DCE | A, B | `executable = f->op[i] != IR_PHI \|\| work->edges[ir_optimize_edge(&work->cfg, operand.block, ...)]`; only pairs on executable edges keep their values live |
| 1511-1517 | ir_optimize_check_reachable | prepare | G | dominance is checked against `operand.block`, which for a phi is the predecessor |
| 1548-1551 | ir_optimize_prepare | prepare | F | `function->op[0] == IR_PHI` → IR_ERROR_PHI (entry phis are forbidden) |
| 1618-1628 | ir_optimize_phi_inputs | rewrite sizing | A, B | counts executable pairs |
| 1722-1747 | ir_optimize_merges | CFG merge | A, B, E, F | for a block merged into its sole predecessor, each phi (prefix loop at 1725) is scanned for its one executable pair and replaced by forwarding (`work->forward[i] = value`); about 26 lines |
| 1865 | ir_optimize_rewrite | CFG threading | F, (E avoided) | a transparent block is threaded only if `f->op[f->block_offsets[target]] != IR_PHI`, so threading never has to rewrite pairs |
| 1913-1938, 2006-2011 | ir_optimize_rewrite | rewrite | F | two phases: surviving phis first, folded-constant phis after them |
| 2080-2094 | ir_optimize_rewrite (kind 1) | CFG cleanup / layout / merge | A, B, E | pairs whose edge is not executable are dropped; pred ids are remapped with `blocks[predecessor]` into a fresh extra slice. About 15 lines here, plus 4 sizing lines and the 11-line helper above |
| **ir_optimize_simd.c** | | | | |
| 714-730 | ir_optimize_simd_transfer | SCCP (vectors) | A, B | same meet as 802-818, with ir_optimize_edge per pair |
| **ir_optimize_gvn.c** | | | | |
| 160-178 | ir_gvn_prepare_uses | GVN | H | 16-lane `cmpeq IR_PHI`; any phi clears `ordered`, which forces the wait/refinement path instead of the direct numbering |
| 292-307 | ir_gvn_phi_class | GVN | B | first tries the CFG-predecessor position (`inputs[position*2] == predecessor`), then searches linearly. **Worst case P² per phi when pairs are not in CSR predecessor order** |
| 347-351 | ir_gvn_payload | GVN | — | a phi's key is (block id, pair count) |
| 393-400 | ir_gvn_hash_payload | GVN | A | hashes inputs by walking the block's CSR predecessors and calling phi_class for each |
| 415-445, 472-480 | ir_gvn_relative_keys / ir_gvn_keys | GVN | A, H | 8-lane vector hash of the fixed fields; phi lanes go into a mask and are finished by a scalar side loop |
| 505-515 | ir_gvn_compare | GVN | A, B | compares two phis predecessor by predecessor (2 phi_class calls each) |
| 769-783 | ir_gvn_number | GVN | A | waits on each pair's unnumbered value (back-edge inputs; comment at 715) |
| 805-812, 840-845 | ir_gvn_number | GVN | A, B | hash and full compare in CSR predecessor order |
| 935-981 | ir_gvn_seed_phis | GVN | A, F | `while (limit < end && f->op[limit] == IR_PHI)` prefix walk; hash over predecessors |
| 1241-1292 | ir_gvn_distinct_phis | GVN | A, F | order-independent sum over pairs, block id included (1262-1270); uses the phi prefix |
| 1385-1387, 1394-1406, 1505-1519 | ir_gvn_compact | GVN (dead-block pruning) | E, H | special rows found by compress-store, then a scalar loop. Pairs whose pred is unreachable are dropped (`blocks[pair[0]] != NONE`) and ids remapped via `blocks[]`; about 28 lines |
| **ir_optimize_licm.c** | | | | |
| 438-442 | ir_licm_loop_pressure | LICM | G | header phis count as live-through; their incoming values are not counted ("live only to the header", 420-421) |
| 671-703 | ir_licm_copy_extra | LICM rewrite | A, H | 64-byte opcode mask finds phi rows; a scalar loop remaps values at stride 2 (`start = f->a[i] + 1`); block ids are untouched |
| **ir_optimize_inline.c** | | | | |
| 1391, 1562, 1568-1581 | ir_inline_kinds / splice_batch / splice_rebuild | inline | H | phi lanes are marked "rebuilt"; the 16-lane column splice skips their slices, which are rebuilt in a scalar loop |
| 1421-1429 | ir_inline_rebuild (IR_RET) | inline | D | each ret writes the pair `(block_base + block, value)` at `returns->written`, in callee node order |
| 1439-1447 | ir_inline_rebuild (IR_PHI) | inline | E | callee phi copied with `pred + block_base` and `inner_values[value]`; 9 lines |
| 1733-1754 | ir_inline_expand_general | inline | D, F | values are placed first because "a phi may name a later value". The result-phi slice is reserved with `shape->returns*2` words (count known up front); the result phi is the continuation's first row: PHI if returns ≥ 2, COPY if 1, UNDEF if 0 |
| 2005-2014 | ir_inline_copy_run | inline | E | caller phi pred → `block_last[pred]`, because a split block's out-edges leave its last part; 10 lines |
| **ir_optimize_sroa.c** | | | | |
| 1922-1936 | ir_sroa_scalarize | SROA | A | generic ir_operand walk (use counting), phi-agnostic |
| 1150-1153, 1749-1751, 2355-2357 | construct_view / widen / scalarize_calls | SROA | (copy) | phis copied with `ir_unroll_extras(..., blocks=NULL)`: values remapped, block ids kept |
| **ir_optimize_unroll.c** | | | | |
| 279-296 | ir_unroll_classify | unroll | H | vector check for any phi |
| 575-634 | ir_unroll_cost | unroll | A, G | a pair's value counts as an in-loop use only if its pred is inside the loop |
| 637-645 | ir_unroll_incoming | unroll | B | linear, no early exit |
| 817-843 | ir_unroll_loop | unroll | B, F | `while (f->op[phi_end] == IR_PHI)` finds the prefix; induction step from the latch value |
| 950-1003 | ir_unroll_loop (roles) | unroll | B | latch value of each header phi |
| 1162-1179 | ir_unroll_put_merge | unroll | D | a 2-pair phi `(first_block, first_value), (second_block, second_value)`, or a COPY when the first block is NONE |
| 1185-1227 | ir_unroll_extras | unroll/SROA/store motion | E | pair pred goes through the `blocks` map; NONE drops the pair; value via `map`; fresh slice; about 15 phi lines |
| 1264-1290, 1464, 1474-1476 | block_size / clone / rewrite_loop | unroll | F | header copies skip the phi prefix (`first = loop->phi_end`) |
| 1437-1450, 1545 | ir_unroll_rewrite_loop | unroll | B | latch incoming per copy per phi: factor × phis × P |
| 1482-1485 | ir_unroll_rewrite_loop | unroll | E | body copies use `blocks_map`: in-loop preds remapped to the copy, outside preds dropped |
| 1549-1609 | ir_unroll_rewrite_loop | unroll | B, D, E | MH and MX phis built with put_merge (entry, latch). Each original header phi is rebuilt into a new slice: `pred == preheader → guard_block`, plus an appended `(exit_block, combined)`; about 60 lines |
| 1670-1676 | ir_unroll_rewrite | unroll | — | extra sizing: `(b + 1) * 2` per header phi |
| **ir_thread.c** | | | | |
| 176-187 | ir_thread_backward | jump threading | A, F | treats `value >= first` (value index) as a back edge; relies on numbering |
| 224-245, 249-252 | ir_thread_shape / ir_thread_alone | jump threading | F | needs `f->op[first] == IR_PHI`; the entry is excluded ("has no phis to merge in") |
| 350-361 | ir_thread_escapes_extra | jump threading | A, G | `ir_thread_escape(work, value, pred, ...)`: a phi input is used at its predecessor |
| 426-433, 793-794 | ir_thread_escapes / ir_thread_repairable | jump threading | H | phi rows from the 16-lane escape scan go to a scalar side path; 64-byte phi mask |
| 439-454 | ir_thread_input_edge | jump threading | B | O(1) CSR edge index from the pred's br/cbr operands |
| 458-517 | ir_thread_index | jump threading | A, B | for phis with ≥ 32 pairs (when ≥ 2 conditional preds): edge → position from the first phi, plus per-phi columns. Exists to avoid P² |
| 523-556 | ir_thread_scan_incoming / ir_thread_incoming | jump threading | B | indexed for wide phis; otherwise a linear backward scan with early exit |
| 575-673 | ir_thread_evaluate | jump threading | B | each J phi's input for one pred: P × phis × P without the index |
| 677-712 | ir_thread_passed / agrees / redirectable | jump threading | B, C | sweep of the target's phis for one edge |
| 726-761 | ir_thread_decides | jump threading | A | first constant / zext-i1 pair of the tested phi |
| 878-886 | ir_thread_block | jump threading | C | each successor's phis, value along J's edge |
| 1053-1063 | ir_thread_read | jump threading | G | a phi value is read at `pred` (repair merge choice) |
| 1067-1109 | ir_thread_additions | jump threading | E | CSR of new preds per successor; 43 lines |
| 1150-1175, 1197-1209, 1246-1280 | ir_thread_rewrite | jump threading | D | repair merge phi at S: `(J, phi)` if J survives, then one pair per added pred; count known from the CSR |
| 1297-1335 | ir_thread_rewrite | jump threading | E | removes pairs for threaded and dead preds, appends pairs for new preds; 39 lines |
| **ir_if_convert.c** | | | | |
| 569-579 | ir_if_convert_incoming | if-conversion | B | linear with early exit |
| 581-589 | ir_if_convert_occurrences | if-conversion | — | counts a pred in the CFG predecessor list |
| 595-641, 644-665 | recurrence / shared | if-conversion | A | |
| 710-802 | sink / plan_pairs | if-conversion | B | true_from and false_from lookups |
| 847-858 | ir_if_convert_region | if-conversion | F | phi-prefix count; requires `f->b[i] == predecessors` and `join != 0` |
| 919-934 | ir_if_convert_region | if-conversion | B | |
| 1128-1165 | ir_if_convert_row | if-conversion | B, E | phi row rewritten in place as SELECT, BITCAST or sunk op |
| 1166-1191 | ir_if_convert_row | if-conversion | E | folded join: the two arm pairs collapse into one `(head, select)` pair; 26 lines |
| 1285-1291, 1398-1404 | ir_if_convert_rewrite | if-conversion | B | sizing; fresh selects in the head |
| **ir_switch_table.c** | | | | |
| 178-186 | ir_switch_table_incoming | switch→table | B | linear, no early exit |
| 190-204 | ir_switch_table_index_phi | switch→table | B, H | 8 pairs per 64-bit-lane load, then `_mm512_mask_i64scatter_epi32(incoming, …, blocks, values)` into a dense block-indexed array |
| 271-307 | ir_switch_table_match | switch→table | A, F | |
| 403-442 | ir_switch_table_rewrite | switch→table | E | new slice: copy the pairs, append `(dispatch, value)` or replace the dispatch's value; arm pairs are left for the optimizer; 27 lines |
| 447-456 | ir_switch_table_extra | switch→table | — | sizing |
| **ir_store_motion.c** | | | | |
| 549-557 | ir_store_motion_entry | store motion | F | first non-phi row (where the write-back goes) |
| 930-939 | ir_store_motion_copy | store motion | (copy) | ir_unroll_extras with blocks=NULL |
| 1237-1258 | ir_store_motion_rewrite | store motion | E | after an edge split, every phi of `to` × every pair: `from → new block`, in place on the fresh slice; 22 lines |
| **ir_wide.c** | | | | |
| 549-569 | ir_wide_value | I128 split | D | two phis (lo, hi) with the same pred list in the same order; count `b` known |
| 642-649 | ir_wide_copy | I128 split | (copy) | |
| **ir_vector_split.c** | | | | |
| 243-259 | ir_vector_split_value | vector split | D | one phi per piece, same pred order |
| 325-332 | ir_vector_split_copy | vector split | (copy) | |
| 352-354 | ir_vector_split_pass | vector split | G | two passes because a phi reads values from later blocks |
| **ir_vectorize_loops.c** | | | | |
| 622-630 | ir_vectorize_incoming | vectorize | B | linear, no early exit |
| 759-798, 908-912 | minmax / shape | vectorize | B | join phi (2 pairs) value per arm; latch value |
| 815, 857 | ir_vectorize_chain | vectorize | F | `header != 0` ("entry has no preheader"); the preheader must end in `br` (no preheader is created) |
| 896 | ir_vectorize_shape | vectorize | — | chain phis must have `b == 1`, except the join phi |
| 1098-1103 | ir_vectorize_induction | vectorize | B | `b == 2`; start from the preheader, increment from the latch |
| 1120-1128, 1494-1531, 1577-1581, 1892-1897 | needed / phis / rows / masked_legal | vectorize | B, F | `for (i = offsets[header]; f->op[i] == IR_PHI; …)` with no block-end bound |
| 1146, 1223, 1557, 1947, 2246-2254, 2741, 2852, 2969, 3224, 3229 | (several) | vectorize | B | positional `f->extra[f->a[i] + 1]` for a one-pair phi treated as a copy |
| 2133-2142 | ir_vectorize_pairs | vectorize | D | memcpy of a prepared pair array |
| 3170-3195 | ir_vectorize_emit | vectorize | B | seeds from the preheader's and latch's values |
| 3204-3215, 3259-3267, 3305-3315 | ir_vectorize_emit | vectorize | D | phi rows created with `b = 2` known; `a` filled at 3342-3374 |
| 3342-3386 | ir_vectorize_emit | vectorize | D, E | each original header phi rebuilt with fixed-order pairs `{entry, initial}, {latch, back}, {join, final}, {g, initial}` (3 pairs with direct_tail) |
| 3426-3441 | ir_vectorize_candidate | vectorize | A, F | treats `pred >= block` as a back edge (relies on numbering) |

### The six questions

**1. Jump threading (ir_thread.c).**
- **Plan (ir_thread_block, 845-1005).**
  - For each predecessor P of J (CSR order), it picks an action:
    - COPY if P ends in `br J`.
    - REDIRECT or COLLAPSE if P ends in a `cbr` with one edge to J. `ir_thread_evaluate` (575-673) evaluates J's chain with each J phi's input from P, found by `ir_thread_incoming(work, i, P)`.
  - Validity is checked by `ir_thread_redirectable` / `ir_thread_agrees` (689-712). Each sweeps the target's phis and takes their value from J (`ir_thread_incoming(i, block)`), mapped through `ir_thread_passed` (a J phi becomes its input from P).
- **New predecessors.** `ir_thread_additions` (1067-1109) builds a CSR per successor:
  - COPY adds P to both of J's successors.
  - REDIRECT adds P to its target.
  - COLLAPSE adds nothing, because the target already has a pair from P that `agrees` proved equal.
- **Rewrite (1297-1335), for every phi in the function:**
  - A pair is **removed** when its pred was threaded past this block (`threaded && actions[pred] != KEEP && threaded[pred] == block`) or its pred is a dead threaded block.
  - Then, for each new pred in the CSR, a pair is **appended**: `value = ir_thread_incoming(i, through)` (the successor phi's value from J). It is mapped to the pred's copied chain row if it is a J chain value, else `ir_thread_passed(through, pred, value)` (J phi → its input from the pred).
  - A J that every predecessor threaded past becomes a lone `unreachable`; its successors drop its pairs.
  - Repair merges (1246-1280) put a new phi at S with `(J, phi)` (if J survives) plus one pair per added pred.
- **How lookups are found.** A linear backward scan (523-535). For phis with ≥ 32 pairs, an edge-indexed position table (458-517, 537-556) is used instead.

**2. If-conversion (ir_if_convert.c).**
- `true_from` / `false_from` are the last arm blocks, or `head` for a triangle side (845-846). Each must occur exactly once in the join's CFG predecessor list (850), and each join phi must have `b == predecessors` (857).
- The value from each arm is `ir_if_convert_incoming(f, phi, true_from / false_from)`, a linear scan with early exit (569-579), aliased through arm-row numbering (`work->alias`).
- **Join with 2 predecessors:** each phi row becomes `select(cond, incoming_true, incoming_false)` in place (1158-1165), or a sunk op / bitcast (1128-1145).
- **Join with more predecessors (`fold`):** a new select goes into the head (1398-1404). The phi keeps its other pairs, and the two region pairs become one `(head, select)` pair (1166-1190).

**3. Inlining (ir_optimize_inline.c).**
- **Returns.** The result slice is reserved up front with `shape->returns * 2` words (1740-1744). Each `ret`, in callee node order, writes `(block_base + block, value)` and becomes `br continuation` (1421-1437). The continuation starts with a PHI of `shape->returns` pairs, a COPY for one return, or UNDEF for none (1752-1754).
- **Callee phis.** Copied by adding `block_base` to each pred id, with values through `inner_values` (1439-1447).
- **Caller phis.** Pred ids are remapped to `block_last[pred]`, because a split call block's out-edges leave its last part (2005-2014). Branch targets go to `block_first`.

**4. Unrolling and loop vectorization.**
- **ir_optimize_unroll.c.**
  - The preheader is the unique outside CFG predecessor and the latch the unique inside one (686-715).
  - Values come from `ir_unroll_incoming(f, phi, latch / preheader)`, a linear scan (637-645): 840, 978, 1445, 1545, 1558, 1591.
  - Body copies skip the header phi prefix. Each copy's header values are set directly in `map` (1437-1450): copy 0 reads the main phis, later copies read the previous copy's latch value, a computed `i + k*step` for the induction, or an accumulator.
  - Non-header phis in copies go through `ir_unroll_extras` with `blocks_map` (in-loop preds remapped, outside preds dropped).
  - MH and MX get new 2-pair phis `(entry, latch)` via `ir_unroll_put_merge`.
  - Each original header phi is rebuilt into a new slice: `preheader → guard_block` (only when the entry is conditional), plus `(exit_block, combined)` appended (1595-1608).
- **ir_vectorize_loops.c.**
  - The preheader and latch come from the shape: `predecessor_count[header] == 2` and `plan->preheader` (854-857).
  - Values come from `ir_vectorize_incoming(f, phi, preheader / latch)`, a linear scan (622-630).
  - The original rows stay. New blocks (entry, G, VB, VX, tail) get new 2-pair phis.
  - Each header phi is overwritten in place (`v->a[i]`, `v->b[i]`) with a fixed 3- or 4-pair list (3342-3386).

**5. ir_optimize.c.**
- **SCCP meet (802-818).** Every pair needs "is edge pred→block executable". `work->edges[]` is indexed by the CSR successor-edge index, and the pair's pred is turned into that index by `ir_optimize_edge`: a linear search of `cfg->successors[successor_offsets[pred] .. +1]`. There is no hash and no precomputed per-pair index. The same lookup is repeated in DCE (1441), sizing (1625), merges (1731) and emission (2087).
- **Dead-edge removal.** There is no separate pass. `ir_optimize_rewrite` (2080-2094) copies only the pairs whose edge is executable into a fresh extra slice, with remapped block ids.
- **Phis left with one predecessor.** Only blocks merged into their sole predecessor have their phis replaced, by forwarding uses to the one executable value (`ir_optimize_merges`, 1722-1747). Phis SCCP proved constant become constants (1913). I found no code that turns a one-pair phi in an unmerged block into a copy; it stays a 1-pair phi.
- **Transparent-block threading** avoids phi fix-up entirely by refusing any target that starts with a phi (1865).

**6. Layout (ir_optimize_layout.c).** `ir_optimize_layout_order` only fills `order[new] = old` (entry first; `target != 0`). `ir_optimize_rewrite` then numbers `blocks[]` in that order (1905-1911; merged chain members get their head's id) and writes each pair's block id as `candidate.extra[extra++] = blocks[predecessor]` (2089). This happens in the same rebuild that drops dead pairs. There is no separate remap pass over `extra`.

### Super-linear loops
- **GVN** `ir_gvn_phi_class` (292-307): a linear fallback for every predecessor gives P² per phi when pairs are not in CSR order (callers 398, 441, 511-512, 811, 844, 956).
- **Jump threading** `ir_thread_evaluate`, `agrees` / `redirectable`, and rewrite 1313-1317: phis × preds × P unless the wide-phi index (≥ 32) is built.
- **Unrolling** 1445: factor × phis × P.
- **Store motion** 1251-1257: per split edge, all phis × all pairs.
- **SCCP:** Σ outdeg(pred) per phi visit (802-818).

### Summary
Site counts per class, from the table rows (a row can have several classes):

| Class | A | B | C | D | E | F | G | H |
|---|---|---|---|---|---|---|---|---|
| Rows | 25 | 39 | 3 | 11 | 16 | 22 | 8 | 12 |

The three largest phi fix-up routines, measured as phi-related lines:
1. **`ir_thread.c` rewrite cluster, about 200 lines:** `ir_thread_rewrite` phi parts 1150-1175, 1246-1280 and 1297-1335 (about 100 lines), `ir_thread_additions` (43) and `ir_thread_index` with `ir_thread_incoming` (about 95).
2. **`ir_vectorize_emit` phi construction (`ir_vectorize_loops.c` 3168-3386), about 110 lines.**
3. **`ir_unroll_rewrite_loop` with `put_merge` and `extras` (`ir_optimize_unroll.c` 1162-1227 and 1549-1609), about 95 lines.**

Next in size: `ir_optimize.c`'s rewrite and merges (about 55), `ir_if_convert.c` (about 60) and `ir_switch_table.c` (about 50).

**Things I could not settle:**
- The exact class counts depend on how rows are grouped, so treat them as approximate.
- Whether `ir_optimize_edge`'s "last match" ever sees duplicate successors: the comment at ir_optimize.c:1531-1533 says the verifier's CFG deduplicates edges, but I did not read ir.c's CFG builder to confirm it.