# Phi-operand inventory for the buster IR

All paths are under `src/buster/compiler/`. I only read code; nothing was built or run. I found no phi sites in `ir_lower.c`, `ir_lower_emit.c` or `ssa_program.c`:
- `ir_lower.c:508` and `:1980` are comments. Its predecessor CSR at `:2021-2218` is over typed-IR nodes, not IR phis.
- `ir_lower_emit.c:79` is a comment.
- `ssa_program.c` has no phi references.

Class letters are the A–H from your request. "—" means the site touches phi rows but fits none of A–H.

## Sites by file

### ir.c
| file:line | function | class | notes |
|---|---|---|---|
| ir.c:1508, 1547, 3351 | opcode tables (`BUSTER_IR_ROWS`, `BUSTER_IR_EXTRA_OP`, `ir_operand_more`) | — | A phi has 0 direct value operands (`X(IR_PHI, 0, 3, …, IR_RULE_PHI, 0)`). It is flagged as having operands in `extra`. |
| ir.c:2686 | `ir_check_instruction` | — | Row rule: `b != 0`, and `extra[a .. a+2b)` is in bounds. Pair contents are not read. |
| ir.c:2920-2921 | `ir_check_batch` | H | Vector version of the same bounds proof for 16 lanes: `op==IR_PHI & b!=0 & a<=extra & b <= (extra-a)>>1`. No pair is read. |
| ir.c:3062-3110, 3237-3256 | `ir_block_exits`, `ir_block_listed`, `ir_cfg_validated` | (CFG) | Builds and deduplicates predecessors. See Answer 1. |
| ir.c:3356-3373 | `ir_operand_count` | A | A phi adds `b` operands. |
| ir.c:3401-3408 | `ir_operand` | A, G | Operand `direct+p` maps to pair p: `.position = 3+p`, `.block = extra[a+2p]` (the predecessor, not the phi's block), `.value = extra[a+2p+1]`. Every caller that uses `.block` therefore treats the use as happening in the predecessor. Out-of-scope callers also use this: ir_optimize*.c, tier1_*.c. |
| ir.c:3425-3443 | `ir_predecessor` | B (binary search in the CFG predecessor list) | Assumes `cfg->predecessors` is sorted ascending within each block. Used by `ir_check_join`. |
| ir.c:3549-3563 | `ir_check_operands` | A, G | Scans every pair: `definition = instruction_blocks[extra[at+1]]` must dominate `predecessor = extra[at]`. This runs only when a dominance tree is given (`dominance != NULL &&` is in the loop condition). Without a tree, phi operands get no order check at all. |
| ir.c:3740-3752 | `ir_dominance_phi` | A, G, H | 8 pairs per 512-bit load. `compress(0xaaaa)` extracts the values and `compress(0x5555)` the predecessor blocks. Both go into `IrUseStream` as (value, use block = predecessor), and `ir_use_flush` decides them 16 at a time. |
| ir.c:3755-3770 | `ir_dominance_listed` | H, G | Scalar side path: walks the `listed` mask lane by lane and sends phi lanes to `ir_dominance_phi`. A phi never sets `late` (no same-block order check). |
| ir.c:3807-3808 | `ir_dominance_batch` | H | `listed` mask = PHI, CALL, CALL_INDIRECT, SCATTER and ternary lanes. These lanes leave the column-wise vector path for the scalar side path above. |
| ir.c:3946-3976 | `ir_check_join` | A, F | **F:** checks `b == 0`; `misplaced = i != block_offsets[b] && op[i-1] != IR_PHI`; and `f->b[i] == pred_count` (exact count). **A:** per pair, checks the predecessor is in range, `ir_predecessor(cfg,b,pred)` (binary search), `seen[pred] != i` (rejects a duplicate predecessor), value in range, and matching type. Pair order is free. Cost is O(pairs·log preds). |
| ir.c:4036-4080 | `ir_check_joins` | H | Finds PHI/SWITCH/ASM_RESULT rows 64 bytes at a time (`_mm512_mask_cmpeq_epi8_mask`), then calls `ir_check_join` once per phi (scalar). |
| ir.c:4147-4174 | `ir_lowered_ordered` | H | `_mm_cmpeq_epi8_mask(op, IR_PHI) == 0` is required. Any phi disables the fast "lowered, ordered" proof. |
| ir.c:4283-4372 | `ir_uses_batch` (from `ir_uses_validated`) | A, H | Fixed operands are decoded with pdep over 16 lanes. The "mask is walked in segments that end at each phi/call", and the phi's values are then read scalar with `stride = 2` from `extra + a + 1`. `IrUse.operand = 3 + p`, so a use records its pair index (the meaning of p changes with a positional design). |
| ir.c:4654-4660 | `ir_print` | A | Prints pairs in stored order: `[%value, bN]`. |

### ir_rebuild.c, ir_validate.c, ir_parse.c
| file:line | function | class | notes |
|---|---|---|---|
| ir_rebuild.c:323-335 | `ir_rebuild` (sizing) | A | Counts the surviving pairs: `block_map[extra[a+2p]] != NONE`. |
| ir_rebuild.c:451-465 | `ir_rebuild` (fill) | E | Remaps the block id in every pair (`ir_rebuild_index(block_map, …)`) and drops pairs whose predecessor block was removed. Pairs are appended in source order and `b = (extra-first)/2`. A pair for an edge removed while its source block stays is not dropped (the verifier would reject it). |
| ir_validate.c:15-30 | `ir_validate_reachable` | A, G | Uses `ir_operand`. For a phi, `positions[lane] = block_offsets[operand.block + 1] - 1` (the predecessor's terminator). The use block is the predecessor. |
| ir_parse.c:794-812, 909 | `ir_parse_phi` | D | Appends `(block, value)` to `extra` in text order. The count is not known up front: `row->b += 1` per bracket. |

### ir_interpreter.c, ir_interpreter_simd.c
| file:line | function | class | notes |
|---|---|---|---|
| ir_interpreter.c:283-308 | `ir_interpreter_max_phis` | F | Binary search for each block's first non-phi. Assumes phis are a prefix, and starts at b=1 (block 0 has none). |
| ir_interpreter.c:466-467 | frame init | F | Starts at `block = 0, instruction = 0` without phi entry. |
| ir_interpreter.c:741-815 | `ir_interpreter_enter_block` | C, B (linear), F | See Answer 3. Cost is O(#phis × #pairs) per block entry. Vectorization of the scan is explicitly disabled (`#pragma clang loop vectorize(disable)`). |
| ir_interpreter_simd.c:106, 118-131 | `…_supported`, `ir_interpreter_simd_storage` | — | Vector-typed phis are allowed. Counts them to size the `vector_phis` snapshot. |

### Reducer, metamorphic and round-trip tools
| file:line | function | class | notes |
|---|---|---|---|
| ir_reduce.c:457 | `ir_reduce_pure` | (E via rebuild) | A phi row counts as deletable. Block removal in `ir_reduce_selection` (:463-557) goes through `ir_rebuild`, which drops pairs. |
| ir_reduce.c:733-740 | `ir_reduce` | A | Trivial-phi test: all `extra[a+2p+1]` equal, then aliased via `ir_reduce_alias`. |
| ir_reduce_oracle.c:98, 163 | `ir_reduce_oracle` | — | Only tests whether any phi exists (fault injection). ir_reduce_driver.c:258-499 only has CLI strings. |
| ir_metamorphic.c:178-213 | `ir_meta_generate` | (D via parser) | Text fixtures such as `%12 = phi.i64 [%8, b1], [%10, b2]`. |
| ir_metamorphic.c:329 | `ir_meta_transform` | — | Phi is in the supported-op list. |
| ir_metamorphic.c:472-484 | `ir_meta_transform` | E | `extra` is memcpy'd, so pair order is kept. Then each pair's block is rewritten: `blocks[pred]` for variant 1 (blocks reversed, block 0 fixed), or `source->block_count` (the new block) when variant 4 splits the edge `split->target` and the phi lies in `target`. Values are remapped. |
| ir_source_roundtrip.c:165-167 | `ir_source_text_equal` | A (order-sensitive) | Byte comparison of the `2b` words. Two phis with the same pairs in a different order compare unequal. |
| ir_source_roundtrip.c:391-397 | `ir_source_text_mutations` | A | Flips `extra[a+1]` (the first value). |

### ir_dataflow.c
| file:line | function | class | notes |
|---|---|---|---|
| ir_dataflow.c:170-182 | `ir_dataflow_phi_batch` | H | De-interleaves up to 16 pairs: two masked loads, then `permutex2var` with even and odd indices. |
| ir_dataflow.c:262-282 | `ir_dataflow_prepare` (count) | A, F, H | `node < end && op[node]==IR_PHI` from the block start (assumes a prefix). Counts `phi_offsets[pred+1]++` and marks cross values. |
| ir_dataflow.c:309-325 | `ir_dataflow_prepare` (place) | A, F, H | Regroups pairs by predecessor into `phi_values/phi_targets`. |
| ir_dataflow.c:341-360 | `ir_dataflow_prepare` | G, H | A phi input not defined in the predecessor joins the predecessor's use row (gather of dense ids). |
| ir_dataflow.c:385-390 | `ir_dataflow_solve` | G | After solving, all phi inputs are added to the predecessor's live-out row. |

### ssa.c, ssa_bounded.c, ssa_ir_private.c (SSA core)
| file:line | function | class | notes |
|---|---|---|---|
| ssa.c:248-252 | `ssa_check_input` | F | `successors[edge] == 0` is invalid: the entry block has no predecessors. |
| ssa.c:444-497 | `ssa_prepare_path` | (order definition) | Builds the SSA predecessor list. See Answer 2. |
| ssa.c:522-545 | `ssa_add_phi` | D | Count = predecessor count, known at allocation. Operands are initialized to NONE. |
| ssa.c:554-615 | `ssa_read_entry` | D, B (indexed) | Fills `phi_operands[phi_offsets[phi] + edge - begin]`: position = edge index. |
| ssa.c:871-930 | `ssa_vector_phis` | D, H | Phis per block in slot order. Locals are written by compress store, and `phi_offsets = operand + lane*edges` via `mullo`. |
| ssa.c:977-986 | `ssa_vector_rows` (entry rows) | H | Phi ids are expanded (`mask_expand`) into the placed lanes of the entry row. |
| ssa.c:1015-1037 | `ssa_vector_rows` (operands) | C, D, H | For each edge, the predecessor's exit chunk is compressed by the placed mask and written to `operands[(done+phi)*edges + edge]`. Positional. |
| ssa.c:1122-1225 | `ssa_emit` | A | DFS over operands from live reads (the live-phi closure). Operands are copied in order, resolved and remapped. |
| ssa.c:1248-1490 | `ssa_simplify` | A | Iterative Tarjan SCC over phi→phi operand edges. A component is replaced when it has at most one outside value (undef if none). Inner subsets are re-queued, so nested SCCs are re-scanned; the worst case may exceed linear (I did not prove a bound). |
| ssa_bounded.c:118 | `ssa_bounded_rename` | D | Through `ssa_read_entry`. |
| ssa_bounded.c:159-272 | `ssa_bounded_retain` | A | Live DFS (:193-200), then a positional copy (:247-250). |
| ssa_bounded.c:274-327 | `ssa_bounded_assemble` | D | Concatenates operand lists per local. |
| ssa_bounded.c:417-420 | `ssa_construct_bounded` | — | Resets `entry[phi_block]` for each phi. |
| ssa_ir_private.c:196-214 | `ssa_ir_place_local` | D | Places phis on the frontier (`offsets[j] = 0` placeholder). |
| ssa_ir_private.c:266-283 | `ssa_ir_place_live` | D, B (positional) | "Incoming operands follow the original CFG predecessor order". Count `p1-p0` is known. |

### ssa_verify.c
| file:line | function | class | notes |
|---|---|---|---|
| ssa_verify.c:8-30 | `ssa_value_valid` | G | Called with (predecessor, `block_offsets[pred+1]`) for phi operands. |
| ssa_verify.c:210-226 | `ssa_verify_equations` | A | One phi per (block, local), else "duplicate phi". Touches every predecessor. |
| ssa_verify.c:289-302 | `ssa_verify_equations` | A, B (positional) | `expected = blocks[predecessors[edge]].outgoing` must equal `phi_operands[operand_begin + (edge - begin)]`. |
| ssa_verify.c:389-400 | `ssa_verify` | F | Block ≠ 0. Operand count must equal the predecessor count ("predecessor multiplicity"). |
| ssa_verify.c:427-450 | `ssa_verify` | A, G | `edge = predecessor_offsets[block] + operand - phi_offsets[phi]` (positional). Dominance is checked at the predecessor's end. "trivial phi" check. |

### ssa_ir.c (IR side of promotion)
| file:line | function | class | notes |
|---|---|---|---|
| ssa_ir.c:233-242 | `ssa_ir_classify` | A, G | Through `ir_operand`. Cross-use ledger with `use_block = predecessor` (comment at :120-121). |
| ssa_ir.c:307-318 | `ssa_ir_check_dominance` | A, G | Uses `operand.block` (the predecessor). Pairs from unreachable predecessors are skipped. |
| ssa_ir.c:374-420 | `ssa_ir_order_phis` | D | Sorts phis (not pairs) by local within each block. |
| ssa_ir.c:457-475 | `ssa_ir_layout` | D | `extra_count += 2*operand count` per new phi. |
| ssa_ir.c:492-500 | `ssa_ir_layout` | A | Counts the surviving pairs of existing phis (reachable predecessor). |
| ssa_ir.c:529-533 | `ssa_ir_layout` | F | New phis get ids first in their block, before the kept original rows. |
| ssa_ir.c:639-655 | `ssa_ir_fill` | D, F | Writes the final pairs. See Answer 2. |
| ssa_ir.c:718-731 | `ssa_ir_fill` | E | Existing phis: pairs from unreachable predecessors are dropped, block ids remapped by `work->blocks[]`, `b` recounted, order kept. |
| ssa_ir.c:805-842 | `ssa_ir_debug_regions` | A | Reverse phi-user edges (CSR) to propagate undef. |
| ssa_ir.c:927-929 | `ssa_ir_promote_path` | F | `cfg.predecessor_offsets[1] != 0` gives `IR_ERROR_STRUCTURE` (the entry has predecessors). |
| ssa_ir.c:1069-1091 | `ssa_ir_phis` | A | Trivial-phi count: one distinct value other than itself. |

**Costs above linear in pairs:**
- Interpreter block entry: O(phis × pairs), a linear search per phi per edge taken.
- `ir_check_join`: O(pairs · log preds).
- `ssa_simplify`: may re-scan nested SCCs.

**Ordering:**
- No code sorts IR pairs.
- The IR's order assumption is the sorted CFG predecessor list (`ir_predecessor`).
- The SSA core is fully positional: operand k ↔ predecessor list entry k.
- `ir_source_text_equal` depends on pair order.
- The interpreter keeps the last matching pair.

## Answers

**1. CFG predecessor order and duplicate edges.**
- **Order:** edges are enumerated in source-block order, then terminator order (ir.c:3184-3233). Then a counting sort by target: count (:3238-3241), prefix sum (:3243-3249), placement in edge order (:3250-3255). So each block's predecessors are sorted ascending by source block id; `ir_predecessor` relies on this with its binary search (:3425-3443).
- **Duplicate edges are removed:**
  - `cbr c, B, B`: `.second = conditional & _mm512_cmpneq_epi32_mask(b, c)` (ir.c:3083), so only one edge.
  - switch / `br_indirect`: `ir_block_listed` keeps distinct targets only, via `seen[target] != block` (ir.c:3099-3106).
- **Phis:** exactly one pair per distinct predecessor. `ir_check_join` requires `b == pred_count` (:3955) and rejects a repeated predecessor with `seen[predecessor] == i` (:3963).
- The SSA core's own list says "Repeated edges stay repeated" (ssa.c:110-111, :444-445). But the IR caller feeds it the already-deduplicated `cfg.successors` (ssa_ir.c:286), so no repeats reach it from IR. The interpreter enters with `predecessor = frame->block` (ir_interpreter.c:1877, :1931), which fits one pair per source block.

**2. SSA promotion (ssa.c / ssa_ir.c).**
- **No sealing.** The CFG is complete before construction (SsaInput: "Entry is block 0, with no incoming edges", ssa.c:75), so there are no incomplete phis.
- **Predecessor list:** `ssa_prepare_path` (ssa.c:444-497) builds it in source-block order, then successor position. It then compacts it to reachable sources in place, keeping that order.
- **Three constructors:**
  - *Bounded (Braun-style):* `ssa_add_phi` (:522-545) allocates a phi with `count = predecessor_offsets[block+1] - predecessor_offsets[block]`, known up front, operands NONE. `ssa_read_entry` (:554-615) walks predecessors with an explicit stack and writes `phi_operands[phi_offsets[phi] + edge - begin]`. Phis are created eagerly, even for single-predecessor blocks.
  - *Dense:* `ssa_vector_phis` (:871-930) sizes `count*edges` up front. `ssa_vector_rows` (:1015-1037) fills `operands[(done+phi)*edges + edge]` from the predecessors' exit rows.
  - *Private-values path:* ssa_ir_private.c:266-283, in the same predecessor order.
- **Trivial phis:** removed afterwards, not on the fly. `ssa_simplify` (:1248-1490) runs an SCC pass and redirects through `aliases`. `ssa_emit` (:1122-1225) keeps only phis reachable from real reads and copies their operands in order.
- **Intermediate representation** (different from IR pairs): struct-of-arrays `phi_blocks[]`, `phi_locals[]`, `phi_offsets[]` (CSR) and `phi_operands[]` (u32 values only, no block ids). It is positional against `predecessor_offsets/predecessors/predecessor_edges` (SsaResult, ssa.c:101-114). Values are numbered `phi_base + index`; `phi_base = instruction_count + local_count`.
- **Final pairs:** `ssa_ir_fill` (ssa_ir.c:639-655) emits each new phi as a row at the block start with `a = extra`, `b = count`. For each incoming k it writes `extra[] = work->blocks[ssa->predecessors[pred_off[block]+k]]`, then `ssa_ir_value(...)`. So new phis come out in ascending predecessor-block order, which matches the IrCfg order (renumbering is monotone compaction). Existing phis keep their input order minus dead predecessors (:718-731).

**3. Interpreter block entry** (`ir_interpreter_enter_block`, ir_interpreter.c:741-815):
- For each phi from `begin` while `op == IR_PHI`, it scans every pair scalar: `if (extra[first+2p] == predecessor) source = extra[first+2p+1]`. No early exit; the last match wins. No match gives `INTERPRETER_INVALID`.
- Values go into snapshots first: `phi_values`, `vector_phis`, `phi_defined`. A second loop (:799-811) copies them into `values[]`. So the copy is parallel: every phi reads predecessor state before any phi is written (header comment :6). Then `instruction = phi_end`.
- Cost is O(phis × pairs) per entry.

**4. Text syntax:** `%N = phi.<type> [%value, bBLOCK], [%value, bBLOCK], ...`
- Printer: ir.c:4587 prints `%i = op.type`, then :4656-4659 prints each pair as `[%v, bN]`, separated by ", ", value first, then block.
- Parser: `ir_parse_phi` (ir_parse.c:794-812) expects `[`, `%id`, `,`, `bid`, `]`, repeated with `,`. It stores block first, then value, in `extra`. Example: ir_metamorphic.c:178 `%12 = phi.i64 [%8, b1], [%10, b2]`.

**5. Sizes:**
- Per-instruction columns of `IrFunction` (ir.c:730-738): `op`, `type`, `flags`, `alignment_log2` (4 × uint8_t) and `a`, `b`, `c` (3 × uint32_t), so 16 bytes per instruction (confirmed in the comment at ir.c:7). `block_offsets` is per block, and the rest are sparse side tables.
- A phi uses `a` = offset into `extra`, `b` = count; `c` is unused.
- One phi pair = 8 bytes (two u32 in `extra`: block, value).
- A use-list entry `IrUse` is also 8 bytes, with `operand = 3 + pair index`.

## Count by class (sites that span several classes are counted in each)
- A (per-phi scan): 25 sites (ir.c ×9, rebuild 1, validate 1, reduce 1, roundtrip 2, dataflow 2, ssa.c 2, bounded 1, verify 3, ssa_ir 5).
- B (per-edge lookup): 5 sites:
  - linear search: interpreter;
  - binary search in the CFG list: `ir_predecessor`;
  - indexed / positional: `ssa_read_entry`, `ssa_ir_place_live`, `ssa_verify_equations`.
- C (per-edge sweep): 2 sites (interpreter entry, `ssa_vector_rows` operand fill).
- D (creation): 13 sites (parser, metamorphic fixtures, `ssa_add_phi`, `ssa_read_entry`, `ssa_vector_phis`, `ssa_vector_rows`, `ssa_bounded_rename`, `ssa_bounded_assemble`, `ssa_ir_place_local`, `ssa_ir_place_live`, `ssa_ir_order_phis`, `ssa_ir_layout`, `ssa_ir_fill`).
- E (CFG-edit fix-up): 3 direct sites (`ir_rebuild` fill, `ir_meta_transform`, `ssa_ir_fill` for existing phis), plus `ir_reduce` through `ir_rebuild`.
- F (position rule / no phis in block 0): 11 sites (`ir_check_join`, interpreter ×3, dataflow ×2, `ssa_check_input`, `ssa_verify`, `ssa_ir_layout`, `ssa_ir_fill`, `ssa_ir_promote_path`).
- G (use at the predecessor's end): 11 sites (`ir_operand`, `ir_check_operands`, `ir_dominance_phi`, `ir_dominance_listed`, `ir_validate_reachable`, dataflow ×2, `ssa_value_valid`, `ssa_verify`, `ssa_ir_classify`, `ssa_ir_check_dominance`).
- H (AVX-512): 14 sites (`ir_check_batch`, `ir_dominance_phi`, `ir_dominance_listed`, `ir_dominance_batch`, `ir_check_joins`, `ir_lowered_ordered`, `ir_uses_batch`, dataflow ×4, ssa.c ×3). Phis force a scalar side path in `ir_dominance_batch`/`_listed`, `ir_uses_batch` (segments end at each phi) and `ir_check_joins` (scalar per phi).
- Not in A–H: 7 sites (op tables, row-bounds rule, simd interpreter storage ×2, reduce-oracle injection, metamorphic op list, bounded reset).
