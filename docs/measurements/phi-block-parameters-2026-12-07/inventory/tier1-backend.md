# Phi operands in the Tier 1 backend: where they are read, which layout each stage uses, and where layouts are converted

I only read code; nothing was built or run. All paths below are under `src/buster/compiler/`. Line numbers are from the current tree.

Three results matter most for a block-parameter design:
- **Pairs to positional operands costs O(K·P²) per block.** The production conversion in `tier1_emit_cfg.c` (and the test adapter `tier1_cfg_ir.c`) scans all of a phi's pairs once for every predecessor. Nothing maps a predecessor to its index.
- **Edge consumers are strided.** The positional layout is phi-major. Every edge consumer reads `phi_operands[phi_operand_offsets[k] + j]` across the phis of one block, so its reads are P apart.
- **The certificate and test-only stages build edge-major copies.** The certificate builders turn the positional table into per-edge rename lists. The `tier1_problem.c` interchange format is edge-major from the start.

## Notes before the table
- **Which files run in production.**
  - `tier1_cfg_ir.c` (`tier1_cfg_from_ir`) is called only from `tier1_cfg_source_test.c`, `tier1_cfg_source_benchmark.c` and a `(void)&` in `main.c:1274`.
  - `tier1_cfg_verify` (`tier1_cfg.c:5513`) is `__attribute__((unused))`, and the header (lines 83-92) calls it a test oracle.
  - `tier1_problem.c` and `tier1_problem_intervals.c` are not included by any compiler source; only `tests/tier1-problem/{fuzz,report}.c` use them.
  - The certificate checkers run only when `options->certify` is set (`tier1_emit_cfg.c:6407`) or on the debug path (`tier1_emit.c:2263`).
- **`tier1_liveness.c` has no phi operand handling.** It only validates phi rows. All phi liveness, including `phi_sources`, is in `tier1_cfg.c`.
- **#2608 is not in the backend.** "Truth-value threading" (#2608) lives in `ir_thread.c`, the IR middle end. No `tier1_*` file threads blocks or mentions #2608.
- **No "phi of constants" special case in selection.** The only constant-related phi code is in `tier1_select_ranges.c` (constant seeds of an induction phi) and an x87 copy budget comment at `tier1_emit_cfg.c:4682`.
- **`tier1_allocate.c` never sees phis.** Its mentions (93, 99-100, 329-333, 772, 811) are comments; it only receives hints. The single mention in `tier1_certificate_oracle.c` (480) is a comment inside rename handling.

## Sites by file
Class letters: A per-phi scan, B per-edge lookup, C per-edge sweep, D layout conversion, E CFG/IR edit, G use at the predecessor's end, H AVX-512.

| file:line | function | stage | class / notes |
|---|---|---|---|
| **tier1_emit_cfg.c** (production CFG consumer) | | | |
| 669-670 | tier1_emit_cfg_problem | problem build | Counts phis and `function->b` operands (x87 phis excluded). |
| 744-753 | tier1_emit_cfg_problem | ties | A: walks back over IR pairs (value words only) marking phi operands passed to a return (#2553). |
| 1007, 1012 | tier1_emit_cfg_problem | problem build | A phi is defined at `block_starts[...]` and has 0 own uses (`use_offsets[v+1] = op != IR_PHI`). |
| 1099-1151 | tier1_emit_cfg_problem | problem build | **D, production.** IR pairs → positional `phi_operands` in predecessor-CSR order. For each phi and each predecessor `e`, all `b` pairs are scanned and the last match wins: `incoming = entry[0] == source ? entry[1] : incoming;` (1136). Cost O(K·P²) per block (**superlinear**, loop 1121/1133). Undef operands become NONE. A phi in the IR entry when an entry block is added → UNSUPPORTED (1113). F80 phis are excluded. |
| 1186-1199 | tier1_emit_cfg_problem | x87 edge flags | C on IR pairs: for each edge, each phi of the target, scan all pairs for `entry[0] == b - added`. O(K·P) per edge, O(K·P²) per block (**superlinear**, x87 functions only). |
| 1621-1660 | tier1_emit_cfg_frame | frame | G: a spilled phi's slot hull is widened to each predecessor's exit (`block_starts[pred+1]-1`). Iterates predecessors, not operands. |
| 2105-2216 | tier1_emit_cfg_moves | emission | C consumer: emits the edge's staged moves (`edge_move_offsets[e]`), then the x87 phi copies. |
| 2254-2262 | tier1_emit_cfg_dead_definition | emission | **B by linear search** of the successor's predecessor row for `j` (2255), then C over the successor's phis: `phi_operands[phi_operand_offsets[k] + j] != v` (2261). O(P+K) per successor, run per candidate definition. |
| 2368-2399, 2428, 4921-4928, 5270-5273, 5469-5471 | tier1_emit_cfg_branch / _indirect / _records_body | emission | Where moves go: `TIER1_CFG_EDGE_PREDECESSOR` before the jump, `_SUCCESSOR` at the block's start, `_SPLIT` in a stub after the branch. |
| 3396-3448 | tier1_emit_cfg_x87_phis | emission | C on IR pairs: predecessor found by binary search over `successor_offsets` (3401-3408); per F80 phi, a scan of all pairs for `source` (3428-3432). Parallel copy through the x87 stack, at most 8 per edge. |
| 4008-4024 | tier1_emit_cfg_x87_copy_records | sizing | Per edge, counts the target's F80 phis; no operand reads. |
| 4054-4072 | tier1_emit_cfg_x87_consumer | x87 transport | B by IR pair index: `extra[a + (operand-3)*2]` gives the predecessor directly. |
| 4098-4111, 4126 | tier1_emit_cfg_x87_transfers | x87 transport | A: all operands including phi pairs via `ir_operand`. A phi row is a barrier. |
| 4467-4480 | tier1_emit_cfg_carry | parameter carry | A + G: for each phi and each `j`, the operand is a late read in predecessor `j`'s state, `states[predecessors[off+j]].late`. The inner loop runs over at most 8 carried values. |
| 5780-5801 | tier1_emit_cfg_preference | callee-saved preference | A: union-find of phi webs over the positional operands. |
| 6294-6295 | tier1_emit_cfg_vector_constraints | vector constraints | Phi branch inside the effective-use loop. Validation (`tier1_liveness.c` 98/324) forces a phi's slice to be empty, so this looks unreachable for phis. Unclear. |
| 82, 111 | tier1_emit_cfg_chain | dispatch | Any phi sends the function to the CFG consumer. |
| **tier1_cfg.c** (allocator over the CFG) | | | |
| 157-163 | Tier1CfgInput | layout | The positional layout; see the summary. |
| 437-464 | tier1_cfg_input_valid_into | validation | A: operand count equals P (`phi_operand_offsets[k] + predecessors == ...[k+1]`, 453); operand classes. |
| 517-567 | tier1_cfg_edge_ordinals | prep | **D**: successor-edge id → index `j` in the target's predecessor row. Transposes edges into predecessor slots (cursor scatter, 534-543), then per target a `positions[pred] = j` table (552) and `ordinals[e] = positions[source]` (557). O(B+E), no search. |
| 819-826 | tier1_cfg_carried_unread | proof | A: flat scan of every operand into an "is some phi's operand" set. |
| 1360-1398 | tier1_cfg_phi_exits | hints | B by index: `j = chosen[b]` (1389) and `dispatchers[b]` (1381), a predecessor index. |
| 1610-1636 | tier1_cfg_body_hints | hints | A over `j`: operand's interval at predecessor `j`'s exit (hint at the predecessor's end). |
| 1786-1812 | tier1_cfg_share_slots | slot sharing | A: phi/operand slot union. The pairwise interference loop is bounded by `BUSTER_TIER1_CFG_SLOT_WEB` (64). |
| 2234-2276 | tier1_cfg_live_sets | liveness | **D**: positional → per-dense-value `phi_sources` (predecessor ids); see answer 3. |
| 1982-1990 | tier1_cfg_live_seeds | liveness | G: `USE[pred]` bit when `pred != home`. |
| 2384-2387 | tier1_cfg_live_sets | liveness | G: `OUT[pred] |= bit` after the solve. |
| 2111-2118, 2166-2170 | tier1_cfg_live_group_sparse | liveness | G (sparse solver): same as above, rows are 512-bit `__m512i` (H). |
| 2593-2596 | tier1_cfg_boundaries | edge prep | Per phi, `phi_locations[k]` = the phi's entry location (cursor sweep). |
| 2765-2786 | tier1_cfg_crossed | fixed sequences | A: union-find of phi webs. |
| 3129-3155 | tier1_cfg_prepare_path | liveness classification | A + G: an operand whose `home == predecessors[first+j]` is `edge_local` (no dense bit); otherwise it is global. |
| 3176 | tier1_cfg_prepare_path | prep | Builds `edge_ordinals` when there are phis. |
| 3196-3210 | tier1_cfg_prepare_path | hints | B by index: `phi_operands[off + chosen[b]]`, then scans `j` for the first defined operand. |
| 3225-3241 | tier1_cfg_prepare_path | hints | A: `phi_hints[operand]` and `ups[operand]` (first phi taking the value). |
| 3263, 3269 | tier1_cfg_prepare_path | intervals | A block with phis never merges; `entering` = phis + live-in values. |
| 3507 | tier1_cfg_prepare_path | intervals | G: an edge-local value's home interval runs to the block's end. |
| 2683-2686, 3071-3074, 4672-4675 | argument_avoidance / dispatches / definition_stores | misc | Read only the phi-value flag. |
| 4948-4965 | tier1_cfg_finish | edge moves | **C**, B by index: `j = edge_ordinals[e]`, then `phi_operands[phi_operand_offsets[k] + j]` for every phi of the target (strided). |
| 4970-4974 | tier1_cfg_finish | edge moves | Placement of the edge's moves (see answer 2). |
| 5563-5613 | tier1_cfg_verify (test oracle) | verify | D: positional → per-value `pass_blocks` (count, prefix, fill). |
| 5867-5871 | tier1_cfg_verify | verify | A block's entry state includes its phis. |
| 6028-6052 | tier1_cfg_verify | verify | **B by linear search** for `j` (6029-6032) + C. |
| **tier1_liveness.c** | | | |
| 84, 98 | tier1_liveness_validate_node | validation | A phi needs `phis`, rule `TIER1_RULE_PHI`, and an empty effective-use slice. |
| 246 | tier1_liveness_validate_node | validation | Allows uses of a later block's phis (computed goto, #789). |
| 314, 324 | tier1_liveness_batch | validation | H: 16-lane masks for `op == IR_PHI`, the rule, and `begin == end`. |
| **tier1_select.c** | | | |
| 96-98, 2809 | rule enum / tier1_select_expand | selection | `TIER1_RULE_PHI`: no records, no effective uses. |
| 7943-7946, 8205-8207, 9171-9173 | tier1_select_candidates | selection | A phi gets `TIER1_RULE_PHI` (mask, vector/float, integer or F80). |
| 4524-4533 | tier1_select_known_bits_passes | known bits | A via `ir_operand`. |
| 4673-4681, 4719-4727 | tier1_select_canonical | storage facts | A. |
| 6186-6210 | tier1_select_recurrent | select recurrence | A + **H**: gathers the 16 value words of 16 pairs with indices 1,3,…,31 (6207). |
| 6867-6876 | tier1_select_phi_takes | next values | A over the first 32 pairs. |
| 6883-6896 | tier1_select_edge_takes | next values | **B by search** (`pair.block == from && value == a`) for every phi of `to`. O(K·P) per call; called at 6930 inside a loop over up to 32 reached blocks. |
| 6997-7027 | tier1_select_next_values | next values | H (64-lane op mask finds phis) + A over the first 32 pairs. |
| 9563-9577 | tier1_select_plan_checked | use counts | A: `uses[]`, `users[]`, `sinkable |= KEPT`. Requires the same block unless dominance. |
| 9731-9744 | tier1_select_plan_checked | coverage | A: the phi and its non-undef operands are "needed". |
| 10094 | tier1_select_emit | legacy consumer | Rejects `TIER1_RULE_PHI`. |
| **tier1_select_burs.c** | | | |
| 1356, 1407, 1511, 1768 | tier1_burs_classify_vector (1280) | selection | H: `IR_PHI` classed as `TIER1_BURS_OP_DIRECT` / vector leaf; no operand reads. |
| **tier1_select_ranges.c** | | | |
| 332-412 | tier1_select_induction_phi | ranges (#1219) | A over IR pairs. Reads each pair's predecessor id directly for the guard walk; constant pairs seed the bound. |
| 418-441 | tier1_select_range_phi_endpoint | ranges | A. |
| 455-461 | tier1_select_induction_bounds | ranges | H: 32-lane byte mask finds I32 phis. |
| **tier1_select_storage.c** | | | |
| 32-53 | tier1_select_storage_phi | storage width | A: union by rank over value words. |
| 80-85 | tier1_select_storage_components | storage width | H: finds I32 phis. |
| 115-129 | tier1_select_sign_request | storage | A. |
| **tier1_select_upper.c** | | | |
| 66 | tier1_select_upper_vector_roles | selection | A phi is excluded from the hole probe. |
| **tier1_schedule_ir.c** | | | |
| 54 | barrier table | scheduling | A phi is a barrier. |
| 350-367 | tier1_schedule_ir_rename | pre-selection IR scheduling | **E**: renumbers values within blocks, rewriting each pair's value word (`base = a+1`, `stride = 2`). Block ids are untouched; blocks keep their counts. |
| 695 | tier1_sink_ir_classify | operand sink | H: phi bitmask. |
| 767-774, 798-820 | tier1_sink_ir_joins / _family | operand sink | A over the first `BUSTER_TIER1_SINK_WINDOW` pairs. |
| 950-973 | tier1_schedule_ir_sink | operand sink | A over all pairs; ignores the pair's block id. |
| 1139-1140 | tier1_schedule_ir_verify | verify | Phi exempt from the order check. |
| **tier1_emit.c** | | | |
| 299-311 | Tier1DebugPhi | debug | A phi's register at its block's entry (no operands). |
| 1814, 2132 | tier1_emit_records | straight-line consumer | Phi-free path only. |
| 2260-2269 | tier1_emit_function_pass | debug | Allocates the debug phi table. |
| **tier1_certificate.c** | | | |
| 155-172 | Tier1CertRename / Tier1CertEdge | certificate | Edge-major `{destination, source}` lists. |
| 466-478 | tier1_cert_valid | certificate | Validates renames per edge. |
| 1186-1199 | tier1_certificate_check | certificate | C: simultaneous renames per edge (stamped `state.renames`), then moves, then proof. |
| 839-866 | tier1_cert_prove | certificate | Undef phi: one physical span. |
| **tier1_certificate_cfg.c** | | | |
| 417-432, 512-545, 602 | tier1_certificate_cfg | certificate | `is_phi`: a phi has no definition source record. |
| 659-701 | tier1_certificate_cfg | certificate | **D**: edge → `j` via per-target `mark`/`order` tables. O(B+E). |
| 717, 867-878 | tier1_certificate_cfg | certificate | **D/C**: builds edge-major renames from `phi_operands[off_k + j]`. |
| **tier1_certificate_emitted.c** | | | |
| 4126-4137 | tier1_certificate_emitted_records | code certificate | **B by linear search**: for each edge, a full scan of the target's predecessor row. O(ΣP²) (**superlinear**). |
| 3959, 4584-4594 | same | code certificate | C: edge-major renames. |
| 4051-4056, 4268, 4295-4306, 4398-4404 | same | code certificate / debug | Phi flag; entry facts; fills `Tier1DebugPhi`. |
| **tier1_certificate_oracle.c** | | | |
| 465-511 | tier1_cert_oracle_rename | small-case oracle | C: per-edge renames with an O(R²) duplicate check (bounded at 64 values). |
| **tier1_problem.c** (test tooling) | | | |
| 266-287, 437-449 | tier1_problem_validate | interchange | Edge-major PHI table: rows `(from, to, edge)`; `EDGE.begin/count` slice it in edge order. |
| **tier1_problem_intervals.c** | | | |
| 92 | (adapter) | interchange | Refuses any phis. |
| **tier1_cfg_ir.c** (test / benchmark adapter) | | | |
| 190-195, 220, 263 | tier1_cfg_from_ir | problem build | Counts phis; phi users excluded from ordinary uses. |
| 325-357 | tier1_cfg_from_ir | problem build | **D**, same algorithm as `tier1_emit_cfg.c` 1121-1137. Scalar, `#pragma` disables vectorizing. O(K·P²) (**superlinear**). |
| **c_check_tier1_debug_regions.c** | | | |
| 25-57, 156-240 | check_tier1_debug_value_regions | debug checker | Consumes `Tier1DebugPhi` (sorts by record); never reads operands. |

**Loops costing more than linear in the operand count:**
- `tier1_emit_cfg.c` 1121/1133 and `tier1_cfg_ir.c` 338/344: O(K·P²) per block.
- `tier1_emit_cfg.c` 1188-1196 (x87 functions): O(K·P²) per block.
- `tier1_emit_cfg.c` 2255: O(P) search per successor, per candidate definition.
- `tier1_emit_cfg.c` 3428: per edge O(K·P), so O(K·P²) per block.
- `tier1_certificate_emitted.c` 4133-4136: O(ΣP²).
- `tier1_cfg.c` 6029: O(P) per edge (test oracle only).
- `tier1_select.c` 6883-6896: O(K·P) per call.

## Answers

**1. Pairs → `phi_operands`.**
- **Production:** `tier1_emit_cfg.c:1099-1151` (`tier1_emit_cfg_problem`). The test adapter `tier1_cfg_ir.c:325-357` uses the same algorithm.
- **Order:** predecessor order is `IrCfg`'s, shifted by `added`; the comment says "predecessors in block order" (950-987).
- **Mapping:** for each phi, for each predecessor slot `e`, the loop scans all `function->b[node]` pairs and keeps the last pair whose block equals `predecessors[e] - added` (1133-1137). There is no per-block position table and no search of the predecessor list. It is a full pair scan per predecessor: O(P²) per phi.
- **What `tier1_cfg_edge_ordinals` (`tier1_cfg.c:513-567`) does:** this is the code behind the comment near line 515. It solves the opposite direction, for consumers that hold a successor-edge id `e` = (b→s) and need `j`. It transposes successor edges into predecessor slots, then for each target writes `positions[predecessors[p]] = p - first` and sets `ordinals[e] = positions[source]`. That is O(B+E) with one retained u32 per edge. "Shuffled" means the predecessor CSR need not be sorted, so `j` cannot be derived from edge order. With the table, `tier1_cfg_finish` indexes `phi_operands[off_k + j]` directly instead of searching the target's row on every edge.

**2. Edge moves.**
- **Enumeration (`tier1_cfg_finish`, 4923-4975).** For each block `b` in layout order and each successor edge `e`, the target's live-in values come first (4935-4947). Then, with `j = edge_ordinals[e]`, each phi `k` of the target takes `operand = phi_operands[phi_operand_offsets[k]+j]` (4949-4965). An undefined operand (NONE) is skipped.
- **Forming the parallel move.** Each (destination, carried) pair goes through `tier1_cfg_edge_known`/`_value` → `tier1_cfg_edge_place` (1019-1052). The source is the operand's location at the predecessor's exit (`bounds.exit_at`, a forward cursor sweep); the destination is the phi's entry location (`bounds.phi_locations[k]`). A move is added only if the locations differ, the destination is not a recompute, and the slot is not already current. Moves are pending per class.
- **Ordering.** `tier1_cfg_edge_stage` orders them with `tier1_resolve_moves`, breaking cycles with the class's scratch register or temporary slot; recomputations come last. The result is `edge_move_offsets` / `move_*`, which is edge-major.
- **Placement (4970-4973).** No moves → EMPTY. A predecessor with one successor → PREDECESSOR (end of the predecessor). A successor with one predecessor → SUCCESSOR (start of the successor). Otherwise → SPLIT.
- **Critical edges are never materialized as blocks.** `tier1_emit_cfg.c` emits a SPLIT edge as a stub after the branch: the moves, then a jump (2361-2399; indirect jumps 2408-2428; header lines 18-26). Phi operands are never rewritten. Edge ids stay the successor-CSR ids.
- **x87 copies.** `tier1_emit_cfg_x87_phis` re-derives F80 phi operands from the IR pairs per edge, after the allocator's moves. The `edge_copies` flags force those edges to be placed even without moves.

**3. `phi_sources` (`tier1_cfg.c:2234-2276`, used 1982-1990, 2111-2170, 2384-2387).**
- **Classification first.** `prepare_path` (3129-3174) marks an operand as global (it gets a dense id) if some occurrence comes from a predecessor other than its home. If every occurrence comes from its home it is `edge_local`: it gets no dense bit, only an interval tail to its home's exit (3507, plus boundary exit slots 2561-2613).
- **Build.** For dense values, a count pass over all positional operands (2240-2250), a prefix sum (2251-2254), then a fill over blocks/phis/`j` that scatters `predecessors[first + j]` into `phi_sources[...]` (2258-2275). The result is a per-value list of predecessor block ids: value-major, O(total operands).
- **Use.** `USE[pred] |= bit` when `pred != home` (seed), and `OUT[pred] |= bit` after the solve, the "use at end of predecessor".
- **Why it exists (#1384).** The comments at lines 13-18 and 2215-2225 say this lets liveness skip a blocks×values P matrix. Liveness is then solved 512 values at a time in one vector row per block (blocks×256 bytes), with sparse worklists past `BUSTER_TIER1_CFG_SPARSE_ROWS`. Home-only operands take no global bit.

**4. Selection.**
- **Rows.** A phi row gets pattern `TIER1_RULE_PHI` (7943, 8205, 9171). It has no machine records (`tier1_select_expand` 2809), no effective uses (comment 96-97), and is never covered. Liveness validation enforces the empty slice (`tier1_liveness.c` 98, 324).
- **Operands.** They are counted as uses (9563-9577) and force their producers to be computed, except undef (9731-9744). The "use at the predecessor's end" is not modelled in selection: it is `tier1_cfg.c`'s G sites, plus `tier1_emit_cfg_frame` and the carry pass.
- **Other phi reads in selection** read the IR pairs directly: known bits, canonical storage, ranges, the storage union, next values, and the recurrence gather.
- **No #2608 threading and no phi-of-constants case.** Truth-value threading (#2608) is in `ir_thread.c`, outside the backend. No backend code treats "a phi of constants" specially, apart from the induction seed constants in `tier1_select_ranges.c` 352-357.

**5. Certificate checkers.**
- **Shared model.** A phi edge is a list of simultaneous renames `{destination = phi value, source = operand or NONE for undef}` per `Tier1CertEdge` (`tier1_certificate.c:155-172`). It is applied before the edge's moves with epoch stamps (1186-1199), then the successor's entry facts are proved (839-866 handle undef).
- **`tier1_certificate_cfg.c`** builds the renames edge-major from the positional table, using an O(B+E) edge→`j` table (659-701, 867-878).
- **`tier1_certificate_emitted.c`** does the same, but finds `j` by a linear scan per edge (4126-4137) and builds renames at 4584-4594.
- **The oracle** applies them densely, with an O(R²) duplicate check per edge (465-511).

**6. Who wants edge-major, who wants phi-major.**
- **Edge-major (all of one edge's operands together):**
  - edge-move staging (`tier1_cfg.c` 4948-4965, output `edge_move_offsets`);
  - `tier1_emit_cfg_dead_definition` (2259-2261);
  - x87 copies (3417-3442, 1186-1199);
  - certificate renames (`_cfg` 867-878, `_emitted` 4584-4594, `tier1_certificate.c` 1186);
  - `tier1_cfg_verify` 6033-6052;
  - `tier1_select_edge_takes`;
  - the `tier1_problem.c` PHI table.

  Today every positional-table consumer in this group reads with stride P.
- **Phi-major (all operands of one phi together):**
  - validation (`tier1_cfg.c` 448-458);
  - webs/union-find (`tier1_cfg.c` 1786, 2765; `tier1_emit_cfg.c` 5780; `tier1_select_storage.c` 32);
  - hints (`tier1_cfg.c` 1360, 1610, 3196-3241);
  - edge-local classification and the `phi_sources` build (3129, 2240-2275);
  - carry (4470);
  - all selection analyses (known bits, canonical, ranges, next values, recurrence);
  - the operand sink;
  - `carried_unread`.
- **Value-major:** `phi_sources` (liveness) and `pass_blocks` (verify).

## Summary

| class | sites | where |
|---|---|---|
| A | about 30 | listed above |
| B (by index) | 6 | `edge_ordinals` consumer, `phi_exits` ×2, `phi_hints`, `x87_consumer`, `certificate_cfg` |
| B (by search) | 4 | `emit_cfg` 2255, `cert_emitted` 4133, `cfg_verify` 6029, `select_edge_takes`, plus the predecessor-scan inside D (1133) |
| C | 9 | `cfg_finish`, `dead_definition`, `x87_phis`, `edge_copies`, `certificate.c`, `certificate_cfg`, `cert_emitted`, `oracle`, `cfg_verify` |
| D | 7 | `emit_cfg_problem`, `cfg_from_ir`, `edge_ordinals`, `live_sets`, `cfg_verify` `pass_blocks`, `certificate_cfg` edge_index + renames, `cert_emitted` renames |
| E | 1 | schedule_ir value rename. The backend does no edge splitting (stubs only), no block renumbering beyond the `+added` shift, and no truth threading. Dispatch duplication (`tier1_emit_cfg.c` 2318) copies only the indirect jump record. |
| G | about 9 | `live_seeds`, `live_sets` OUT, sparse ×2, `prepare_path` `edge_local`, 3507, `emit_cfg_frame`, `carry`, `body_hints` |
| H | 8 | `liveness_batch`, `burs` ×3, `ranges`, `storage`, `select_recurrent` gather, `next_values`, `sink_classify`, sparse liveness rows |

Phi layouts in the backend:
1. **IR pairs** — `IrFunction.extra[a + 2p]` (predecessor block id), `extra[a + 2p + 1]` (value), `b` = number of pairs, unordered. Read directly by selection, scheduling, the x87 paths and the conversion.
2. **Positional, phi-major in predecessor-CSR order** — `Tier1CfgInput.phi_offsets` (per block), `phi_values`, `phi_operand_offsets` (per phi), `phi_operands[off_k + j]`.
3. **Edge → `j` ordinals** — `Tier1CfgPrepared.edge_ordinals` (built by `tier1_cfg_edge_ordinals`). `tier1_certificate_cfg` has an equivalent local `edge_index`; `tier1_certificate_emitted` builds `edge_index` by search.
4. **Value-major occurrences** — local `phi_offsets`/`phi_sources` in `tier1_cfg_live_sets` / `Tier1CfgSparse`; `pass_offsets`/`pass_blocks` in `tier1_cfg_verify`.
5. **Per-phi entry locations** — `Tier1CfgBoundaries.phi_locations[k]`.
6. **Edge-major moves** — `Tier1CfgAllocation.edge_move_offsets`, `move_sources`/`move_destinations`/`move_values`, `edge_placements`.
7. **Edge-major renames** — `Tier1CertEdge.renames` / `rename_count` (`Tier1CertRename{destination, source}`).
8. **Interchange PHI table (test tooling)** — `tier1_problem.c` `BUSTER_TP_PHI` rows (from, to, edge), sliced by `BUSTER_TP_EDGE` columns 2-3.
9. **Debug** — `Tier1DebugPhi{record, block, reg, class, bytes}` per node (`Tier1EmitResult.debug_phis`). No operands.
10. **x87** — `Tier1CfgInput.edge_copies` (per-edge flag), with operands re-read from the IR pairs.
