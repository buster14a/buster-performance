# Wavefront: compact facts carried by producers against semantic lookups (buster#4961, buster#5520)

The question: can Buster replace most semantic pointer chasing and indexed lookups with compact facts that
producers propagate; what is the least each node has to carry; how is it encoded; and when does a consumer have to
go back for wider information? Two censuses answer it, one for each compile path. Nothing in the engine changed.

**Result.**

- **The `-O0` path already works this way, and what is left is small.** A value travels as one 64-bit `WfVal`
  and an identifier resolves to one 8-byte `WfBind`; there are no nodes to chase. Of the lowerer's 5.2 to 14.2
  loads per expanded token, 0.25 to 0.72 read an entry of a semantic table (4.1% to 6.0% of its loads) and 0.25 to
  0.51 reload a table's base pointer from the engine (3.5% to 4.7%). The entries' L1 misses carry at most 1.0 M
  cycles of load latency on `sqlite3.c` (2.2% of user cycles) and 4.7 M on `raddbg_main.c` (3.1%), page-fault-like
  samples left out, as an upper bound: the loads overlap. Half of the lowerer's loads are its own stack.
  No change to the fact words is worth building for throughput.
- **The optimizing path does not, and its IR has the shape that would let it.** 74% to 90% of the operand
  references that are not phi arguments point either at a constant, frame slot or symbol row (30% to 43%) or at a
  value with one use, in the same block (44% to 48%). 28% to 33% of all IR rows are such leaves, each written as a
  32-byte row for one consumer to look up. K-Match asks each producer the same few questions through three to five
  columns (`op`, `use_cnt`, `inst_bb`, `imm_u64`, `flags`); a one-byte fact answers them (1.5 to 1.7 producer reads a
  row against 0.66 to 0.76 in a model of its tests). Those reads hit L1, so the fact byte alone is worth about 1% of
  B2; the rows that need not exist are the larger term, and its size is not measured here.

Sections 1 to 3 are the `-O0` path, 4 and 5 the optimizing path, 6 the answer to the question in the form of fact
words and recovery rules.

- **Engine:** buster `main` at `611c17495aafbdc0ec5219985fb8a48e609147db`. The census driver is `buster-wf-cc`'s
  source with `scripts/wf_cc.patch`, `scripts/wf_addrmap.h` and a header `scripts/gen_addrmap.py` generates from
  `struct WfEngine` and `struct WfTile`: at exit, and only if `/dev/shm/wf-addrmap-on` exists, it writes the
  address, size and pointee of every engine and tile field. SHA-256 `2270441e…` (`raw/binary_sha256.txt`).
- **Build:** CI's clang 23.1.4, `-O3 -gline-tables-only -march=znver5 -fno-strict-aliasing`, static, the link line
  of `buster-wf-cc` (`scripts/build.sh`).
- **Host:** the 9700X (`benchpress`, Linux 6.18.50-2-lts, perf 7.2.9), CPU 15 for the driver's parent and CPU 2 for
  the compiles (`parrun`, from `../wavefront-5491-fb-semantic-bmiss-census-2026-12-18`), every build, capture and
  extraction in its own hold of the shared lock. Load averages 1.5 to 3.8 at the captures (`raw/captures/*.txt`).
- **Inputs:** `sqlite3.c` and musl's 1,336 units from the pinned corpus; Lua 5.4's 33 units and the RAD Debugger's
  `raddbg_main.c` at `5b0d5f6` from `~/buster-fast-bench/5673-claude/inputs` (`scripts/corpus.sh` has every
  argument). Objects to `/dev/shm`, address randomization off (`setarch -R`), an empty environment.
- **Neighbours.** `../wavefront-4961-m0-table-census-2026-12-21` (same commit, same day) counts the whole
  compile's loads served from L3 and memory by table; its `perf stat` rows are the denominators here (45.43 M user
  cycles on `sqlite3.c`, 153.77 M on `raddbg_main.c`). buster#5687 traces every load and store by buffer.
  This record adds the lowerer's loads that hit L1, by what they read and from which function, and the IR census.

## 1. What the `-O0` path's producers already hand on

| word | size | carried | read by |
| --- | --- | --- | --- |
| `WfVal` | 64 bits | register (bits 0–3), `LVAL`, `IMM`, `STACK`, `FAST_LOCAL` (4–7), a 24-bit `WfType` (8–31), displacement or `imm32` (32–63) | every expression consumer, from the evaluation stack or a register |
| `WfType` | 24 bits | size log2, unsigned, float, pointer depth, pointee element size and sign, or `STRUCT` with a 13-bit struct id, or an array or function-pointer descriptor id, or a bit-field's offset and width | inside `WfVal` and `WfBind` |
| `WfBind` | 8 bytes an identifier | bit 7 set: the `WfVal` of a local in a register or on the stack, or an enum constant, usable as it is; otherwise the symbol kind and type, and for a function its return type, signature index, 64-bit parameter mask and flags | `binds[id]`, one load an identifier reference |
| token | the tile's `kind` (1 byte) and `data` (4 bytes) columns | the class byte and the identifier id or literal index, written once by `LEX`, `INTERN` and `PP` | the lowerer's token loop |

A consumer leaves these words for a table only when the answer does not fit them (section 3).

## 2. The lowerer's loads, by what they read (`summary/lower_categories.tsv`)

IBS op sampling counted in uops (`ibs_op/cnt_ctl=1/`, raw registers), one perf session over many cold compiles;
each sample's data address is matched against the address map, its instruction address against the binary's line
tables (`llvm-symbolizer --inlining`; the stage is the outermost function's file). No session was throttled.

| corpus | compiles × period | compiler samples | uops a sample stands for |
| --- | --- | ---: | ---: |
| `sqlite3.c` | 1,000 × 250,007 | 400,820 | 250 |
| `raddbg_main.c` | 420 × 400,009 | 485,729 | 952 |
| Lua, 33 units | 1,000 × 250,007 | 349,275 | 250 |
| musl, 1,336 units | 350 × 250,007 | 424,109 | 714 |

The lowerer (`c_wavefront_lower.c` and `c_wavefront_c17_cold.c`), per compile (`summary/stages.tsv`):

| | `sqlite3.c` | `raddbg_main.c` | Lua 33 | musl 1,336 |
| --- | ---: | ---: | ---: | ---: |
| expanded tokens (`buster-wf --census`) | 689,267 | 3,724,055 | 541,701 | 5,002,540 |
| uops | 48.48 M | 211.46 M | 33.55 M | 113.41 M |
| loads | 9.77 M | 44.45 M | 7.35 M | 26.22 M |
| loads a token | 14.2 | 11.9 | 13.6 | 5.2 |
| stores | 6.46 M | 27.45 M | 4.93 M | 18.17 M |
| loads that missed L1 | 93.5 K | 553.3 K | 52.8 K | 271.4 K |
| loads that missed L2 | 25.0 K | 124.8 K | 17.0 K | 40.7 K |
| mispredicted branches | 395.3 K | 675.3 K | 162.5 K | 417.9 K |

Its loads by class of address, as a share of its loads, with the L1 misses in thousands:

| class | what | `sqlite3.c` | `raddbg_main.c` | Lua 33 | musl 1,336 |
| --- | --- | ---: | ---: | ---: | ---: |
| stack | spills, reloads, arguments, locals of the evaluator | 50.0% (6.0) | 52.4% (34.3) | 51.4% (3.5) | 52.5% (29.3) |
| tokens | tile columns, deferred bodies, source text | 19.9% (24.5) | 21.4% (231.4) | 23.8% (16.3) | 22.4% (51.4) |
| engine state | scalars of `WfEngine` (cursors, counts, flags) | 10.9% (1.8) | 7.6% (17.1) | 8.0% (1.3) | 9.1% (8.6) |
| constants | `.rodata` tables of the binary | 6.5% (7.5) | 5.7% (33.3) | 5.5% (6.3) | 4.1% (75.7) |
| **semantic entries** | an element of a semantic table | **4.6% (51.8)** | **6.0% (218.1)** | **4.1% (22.0)** | **4.8% (97.1)** |
| **semantic base pointers** | the table's pointer, read from `WfEngine` | **3.5% (0.5)** | **3.6% (1.0)** | **3.8% (0.3)** | **4.7% (0.7)** |
| expression stacks | `expr_vstk`, `expr_ostk` and the like | 3.5% (0) | 2.3% (1.0) | 2.4% (0.3) | 1.2% (0) |
| scope logs, output, other | | 1.0% | 0.9% | 0.9% | 1.2% |

- **Per token:** semantic entries are 0.65, 0.72, 0.56 and 0.25 loads; their base pointers 0.50, 0.43, 0.51 and
  0.25. The fact words of section 1 serve everything else an expression needs.
- **The entries hold more than half of the lowerer's L1 misses** on `sqlite3.c` (51.8 K of 93.5 K) and 39% on
  `raddbg_main.c`: they are the lowerer's random accesses, and there are few of them.
- **Price.** Summing each missing load's own latency (`DcMissLat`, clipped at 400 cycles; samples at the clip are
  first touches of a page and are left out) gives 1.01 M cycles on `sqlite3.c`, 4.72 M on `raddbg_main.c`, 0.41 M
  on Lua and 1.65 M on musl: 2.2% and 3.1% of the two units' user cycles. It is an upper bound, since
  the loads of one identifier's columns issue together and overlap other work.
- **Against buster#5687's trace:** 19.7 M loads of user code on `sqlite3.c` there; 21.18 M load uops here, 1.21 M of
  them the kernel's. That trace has 29 MB loaded from the stack in `FUNC_BODY`; the lowerer's stack loads here are 4.89 M.

## 3. When the `-O0` path recovers wider information (`summary/lower_semantic_tables.tsv`, `out/*.fn_regions.tsv`)

Loads a compile in thousands, with L1 misses in brackets; functions are the largest readers.

| table (entry) | key | what the fact word lacks | `sqlite3.c` | `raddbg_main.c` | largest readers |
| --- | --- | --- | ---: | ---: | --- |
| `binds` (8 B) | identifier id | the binding itself: declared once, read any distance later, scoped | 183.3 (10.3) | 857.2 (39.0) | `wf_eval_expr`, `wf_eval_direct_call_hot`, the initializer row helpers |
| `member_l1` (16 B), `members` | struct id and member id | a member's offset and type: the key joins a value's type with a token | 63.3 (17.8) | 384.8 (63.8) | `wf_eval_expr` 53.3 (14.8) and 226.7 (36.2), `wf_init_local_mem_cold` |
| `structs` (24 B), `struct_fields` (20 B) | struct id | size and alignment for `sizeof`, copies and pointer strides; the field list for initializers | 55.3 (1.8) | 695.3 (21.0) | `wf_init_global_struct_burst_cold` 15.8 and 414.3 (no misses), `wf_type_byte_size`, `wf_ptr_stride_warm` |
| `ident_ty_extra` (1 B) | identifier id | type bits past the bind's 24 | 32.3 (7.0) | 102.9 (11.4) | `wf_stmt_local_decl_impl_warm`, `wf_parse_fast_type_warm`, `wf_lower_tile` |
| `fn_proto_idx`, `fn_sigs` (64 B) | identifier id, signature index | the parameter plan of a call that is not all-register | 24.0 (3.8) | 226.7 (37.1) | `wf_eval_call_reg_warm` 112.4 (22.9) on `raddbg_main.c`, `wf_emit_call_full_cold`, `wf_lower_tile` |
| `ident_sym_idx` (4 B) | identifier id | the symbol index of a relocation | 14.8 (3.8) | 130.5 (22.9) | `wf_eval_direct_call_hot`, `wf_emit_referenced_inlines_cold` 71.4 on `raddbg_main.c` |
| `arr_info` (16 B) | descriptor id | array dimensions, function-pointer descriptors | 6.5 (1.3) | 48.6 (1.9) | `wf_ptr_stride_warm`, `wf_init_global_struct_burst_cold` |
| `i64_pool` | literal index | constants wider than `imm32` | 0.5 | 80.0 (1.0) | the flat-initializer row helpers |

- **The rule the engine already follows:** a fact stays in the word while it is a property of one value that fits
  32 bits of payload and 24 of type. A consumer goes to a table when the answer (a) is keyed by something the
  value does not carry (a name, or a name joined with a type), (b) is a list or a record (fields, parameters,
  dimensions), (c) is wider than the payload (64-bit literals, symbol indices beside a signature index), or (d) is
  only needed off the common path (relocation, initializer layout, aggregate copies).
- **Splitting an identifier's facts over parallel columns** (`binds`, `ident_ty_extra`, `fn_proto_idx`,
  `ident_sym_idx`, `ident_asm_off`) costs the misses of the side columns: 13.5 K on `sqlite3.c` with 0.25 M cycles
  of latency (0.5% of user cycles), 44.8 K and 0.72 M on `raddbg_main.c` (0.5%), as the same upper bound. They
  share one index and issue together, as buster#5241's review said when it dropped inlining `sym_idx`; a 16-byte
  bind would also double the 294 KB `binds` takes. Not worth building.
- **`member_l1`** misses 27% of its loads on `sqlite3.c` and 15% on `raddbg_main.c`: 0.36 M and 0.79 M cycles as
  the bound. buster#5241's part 2 measured the whole of lookup and insert at 0.596 M and 2.141 M and closed it.
- **Base pointers:** 0.25 to 0.51 loads a token reread a table's pointer from `WfEngine`. They hit L1 (0.3 K to
  1.0 K misses a compile) and are the cost of a table being reached through the engine struct, not a lookup.
- **Sampling error:** a table's row rests on 20 to 900 load samples (`load_samples` column), its misses on fewer:
  `member_l1`'s 16.0 K misses on `sqlite3.c` are 64 samples.

## 4. The optimizing path's IR: what a consumer needs from a producer (`summary/*.ir_facts.tsv`)

`scripts/ir_facts.c` reads `WFIRBIN1` dumps of `wf_opt_b1_test` at the same commit, built and run in a cloud
container (SHA-256 in `SHA256SUMS`; `raddbg_main.c` with `--no-verify` against the container's glibc and X11
headers, 3,359 of 3,416 functions as in the B2 record). It runs none of B2's kernels: it counts rows and operand
references, and restates the conditions K-Match (`c_wavefront_opt_b2_soa.c`) tests on producers.

| | `sqlite3.c` | `lvm.c` | `raddbg_main.c` |
| --- | ---: | ---: | ---: |
| functions | 2,544 | 32 | 3,359 |
| rows (32 bytes each) | 282,115 | 17,121 | 939,207 |
| operand references | 377,408 | 28,922 | 974,692 |
| of them phi arguments | 130,357 | 13,135 | 151,621 |
| **constant, frame-slot, symbol and undefined rows** | **78,392 (27.8%)** | **5,524 (32.3%)** | **306,938 (32.7%)** |
| `ICONST` rows | 70,709 (25.1%) | 5,093 (29.7%) | 246,381 (26.2%) |
| `ICONST` that fit 16 / 29 signed bits | 98.4% / 99.5% | 99.9% / 99.9% | 99.2% / 99.6% |
| computed values with exactly one use | 126,149 | 8,768 | 430,129 |
| computed values with two or more | 16,663 | 718 | 40,191 |
| largest function, rows | 14,742 | 13,961 | 125,262 |

Operand references that are not phi arguments, by what the consumer needs of the producer:

| kind | the consumer needs | `sqlite3.c` | `lvm.c` | `raddbg_main.c` |
| --- | --- | ---: | ---: | ---: |
| constant that fits `imm32` | the value | 26.1% | 30.9% | 28.2% |
| wide or floating constant, undefined | a pool index | 0.1% | 0.6% | 0.3% |
| symbol address | the symbol id | 0.8% | 0.1% | 4.3% |
| static frame slot | the frame offset | 2.8% | 5.5% | 10.5% |
| **one use, same block** (a tree edge) | the producer's row, to fold or to take its register | 44.3% | 47.9% | 47.1% |
| several uses, same block | the value's location | 5.8% | 3.0% | 2.5% |
| defined in another block | the value's location | 20.0% | 12.1% | 7.0% |

- **Distance.** 80.5%, 51.5% and 84.7% of all references are within 255 rows back and 94.5%, 58.8% and 94.6%
  within 65,535; the rest are phi arguments that name a later row (5.5%, 41.3%, 4.5%) and, on `raddbg_main.c`, 0.9%
  further than 65,535 rows in the 125,262-row `rd_frame`. Of the references inside a block, 64% to 71% name the row
  just before.
- **Row width.** 79.4%, 78.3% and 76.4% of rows need no list, no 64-bit literal, no alias id and no operand further
  than 255 rows: op, type, flags and three 8-bit distances fit 8 bytes. 3.3% to 8.2% need 16-bit distances; 13.5% to
  17.4% need a wide payload.
- **Load folding is decided by the use count alone.** Of the non-volatile loads feeding an ALU operand that were not
  folded, 48, 0 and 95 had a second use; 0, 1 and 5 were in another block or behind a barrier. The front end emits a
  load next to its consumer, and the barrier bitset and the `inst_bb` test confirm what it already knew.
- **Phi arguments** are 34.5%, 45.4% and 15.6% of all references: 6.6, 12.6 and 2.5 a phi. 21,540 of `sqlite3.c`'s
  references name an undefined value. buster#5601 owns the SSA construction.

## 5. K-Match's questions, and what they would cost through a fact byte

| question K-Match asks of an operand | how often the answer is yes (`sqlite3.c` / `lvm.c` / `raddbg_main.c`) | columns read today |
| --- | --- | --- |
| is an ALU row's right operand an `imm32`? | 69.0% / 68.1% / 47.3% of 15,960 / 3,137 / 47,384 | `op[v]`, `imm_u64[v]` |
| is it a foldable load? | 2.4% / 0.5% / 5.4% | `op[v]`, `flags[v]`, `use_cnt[v]`, `inst_bb[v]`, barrier bits |
| is an extension's operand a foldable load? | 32.5% / 35.1% / 11.1% of 16,422 / 840 / 43,845 | the same five |
| is a conditional branch's condition a compare with one use in this block? | 80.2% / 83.2% / 71.4% of 16,092 / 501 / 27,827 | `op[c]`, `use_cnt[c]`, `inst_bb[c]`, then `imm_u64[c]`, `op0[c]`, `op1[c]` and both operands' `op` and `imm_u64` |
| what address form is a load's or store's pointer? | base+disp32 52.7% / 31.7% / 29.5%; frame 13.4% / 37.6% / 33.8%; rip 1.1% / 0 / 16.6%; indexed 10.2% / 5.9% / 12.4%; a plain register 22.6% / 24.8% / 7.7% of 34,989 / 2,014 / 144,142 | `op[p]`, `use_cnt[p]`, `inst_bb[p]`, then `op0[p]`, `op1[p]`, both operands' `op`, `imm_u64`, `use_cnt` |

- **Model.** Counting one read for each producer column these tests touch gives 1.69, 1.52 and 1.54 reads a row;
  with one fact byte a producer (its kind, and whether its one use is local) and the producer's operands only once
  the fold is taken, 0.76, 0.66 and 0.66. The model covers the tests above, not K-Match's calls, selects, divisions
  or its remat bookkeeping.
- **Price of the reads.** They hit L1: inside a block the producer is the row just before for two references in three. About 0.9 reads
  a row saved are 0.26 M loads on `sqlite3.wfir`, some 0.3 M to 0.5 M of K-Match's 11.04 M cycles (the B2 record)
  and under 1% of B2's 48.16 M. K-Match's cycles are its 193.0 K mispredicts (buster#5678), and a fact byte does not
  change which branch is taken; it is the operand half of the row key #5678 would build.
- **Rows that need not exist.** 28% to 33% of rows are leaves written for one reader. B1 writes them (78.39 M
  cycles for 282,115 rows on `sqlite3.c`, the B1 record), K-LiveDCE counts and marks them (14.48 M), and K-Match
  visits them to fold them away (11.04 M). If cost followed row count their share would be up to 29 M of those
  104 M cycles; leaf rows are the cheapest rows, so the real figure is lower and has to be measured by row class
  before anything is built.

## 6. The least a node carries, its encoding, and when to go back for more

**`-O0` path (built).** The `WfVal`, `WfType` and `WfBind` of section 1 are the minimum for a single-pass lowerer:
storage class and register in 8 bits, type in 24, payload in 32. Wider information is recovered under the four
conditions of section 3. Measured, that is 0.25 to 0.72 table reads a token, with at most 2.2% to 3.1% of user
cycles behind their misses.

**Optimizing path (a design, not built).** An operand reference needs 32 bits, the width it has today, split as a
3-bit kind and a 29-bit payload:

| kind | payload | covers (non-phi references) | the consumer then reads |
| --- | --- | --- | --- |
| `IMM` | the constant, signed 29 bits | 26% to 31% (99.5% of `ICONST` rows fit) | nothing |
| `FRAME` | the frame slot | 2.8% to 10.5% | nothing |
| `SYM` | the symbol id | 0.1% to 4.3% | nothing |
| `POOL` | an index into the constant pool; undefined is one index | 0.1% to 0.6% | the pool entry, 64 bits or a float |
| `TEMP` | the producer's row; it has this one use, in this block, with no memory barrier between | 44% to 48% | the producer's row, only when a rule folds it |
| `VAL` | the producer's row | 9.5% to 26% | the allocator's location for the row |

- **Who knows each fact.** B1 is the `-O0` lowerer with a sink (buster#5601): at the moment it emits a consumer it
  holds the operand as a `WfVal`, which already says constant, stack slot, symbol, or a temporary it is about to
  release. `TEMP` against `VAL` is the lowerer's own distinction between an expression temporary and a named
  value. Today the sink turns each into a row id, and K-LiveDCE and K-Match rebuild the kind from `op`, `use_cnt`,
  `inst_bb` and the barrier bits.
- **A row** is then op (7 bits), type (5), flags (the 16 defined today) and up to three operand words: 16 bytes
  for every row without a list. 13.5% to 17.4% of today's rows carry a list (phi and call arguments, switch
  tables), a 64-bit literal or an alias id, in the side arrays that hold them now.
- **When wider information is recovered:** (a) a `TEMP` whose consumer's rule folds it: the producer's operands,
  the row before in two cases of three; (b) `VAL`: the value's register or spill slot, from the allocator, by row id;
  (c) `POOL`: constants past 29 bits and floats, 0.1% to 0.6% of references; (d) lists; (e) anything a later pass
  proves about a value that its producer could not know (range, alias class, loop depth): a column written by that
  pass, indexed by row, which is what `alias_id` and the liveness bitsets already are.
- **What it does not replace.** Liveness across blocks, phi arguments and the allocator's value-to-location map
  stay indexed by row: 7% to 20% of non-phi references cross a block and every phi argument does.
- **If only the consumer side changed:** a one-byte column per row (4 bits of kind from the opcode and the
  constant's range, one bit for "one use, local", written where K-LiveDCE has the use counts) gives K-Match the
  reads of section 5 without touching B1 or the row format.

**Gates before building either** (all on the 9700X, existing checks only): a cycle count of B1, K-LiveDCE and
K-Match split by row class on `sqlite3.wfir`, to price the leaf rows; then `WFMOP1` dumps byte-identical to
today's on the three corpora and the B1 and B2 records' cycle rows as the A/B.

## Limits

- **IBS counts uops.** "Loads" are sampled load uops scaled by the period; they agree with buster#5687's trace
  within 2% on `sqlite3.c` after the kernel's share.
- **Latency is an upper bound** and includes page faults up to the clip; the non-fault figure subtracts 400 cycles
  for every sample at the clip.
- **The stage of a sample** is its outermost function's source file, so a shared helper inlined into the lowerer
  counts as the lowerer's.
- **Section 5's read counts are a model** of the tests listed, not an instrumented K-Match.
- **The IR dumps are this commit's**, not the B2 record's frozen ones (`sqlite3.wfir` has the same 2,544 functions
  and 282,115 rows; `raddbg.wfir` here has 939,207 rows against 939,445 there, from different system headers).
- **No A/B was run**: sections 5 and 6 size a design from counts.

## Files

- `scripts/`: the driver patch and its generator, one script a lock hold (`build.sh`, `smoke.sh`, `tokens.sh`,
  `capture.sh`, `extract.sh`), `analyze.py` (samples to stages, tables, functions and sites), `summarize.py`
  (the tables above), `ir_facts.c`.
- `summary/`: the joined tables and the three IR censuses.
- `out/`: per corpus, loads by stage, class, table, function and source line.
- `raw/`: address maps (identical before and after each capture), capture and extraction logs, token censuses,
  `nm` and section tables of the census driver, the toolchain.
- `ARCHIVED.tsv`: the four sample files (`rip`, `ibs_op_data`, `ibs_op_data3`, data address a sample), with the
  commit that holds them. `SHA256SUMS` has their hashes, and those of the IR dumps and binaries, which are not
  stored: `scripts/build.sh` makes the census driver `analyze.py` reads line tables from (`DATA_DIR/buster-wf-cc-map`,
  beside `raw/` and `raw_data/`), and `wf_opt_b1_test --file UNIT --dump-bin OUT` makes a dump.

```sh
python3 scripts/analyze.py DATA_DIR sqlite3 1000 250007 689267 out
python3 scripts/analyze.py DATA_DIR raddbg 420 400009 3724055 out
python3 scripts/analyze.py DATA_DIR lua33 1000 250007 541701 out
python3 scripts/analyze.py DATA_DIR musl1336 350 250007 5002540 out
python3 scripts/summarize.py out summary
clang -O2 -std=c17 -march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -Wno-unused-function -Isrc -Itools/wavefront scripts/ir_facts.c -o ir_facts
```
