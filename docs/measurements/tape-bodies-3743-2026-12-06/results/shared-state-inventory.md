# Shared-state inventory for out-of-order function bodies (tape generator)

**Read this first: line numbering.** The worktree changed while I worked. `HEAD` is now `fe606dc7`, not `b85dfba8`; `git diff --stat b85dfba8 HEAD` is empty for every file cited. Someone has uncommitted edits (STUDY instrumentation) in `c_tape.c`, `c_tape_cc.c` and `c_tape_types.c`. **All line numbers below are HEAD's** (`git show HEAD:<path>`). In the working tree, `c_tape_types.c` is shifted by +1 to +11 after line 25, and `c_tape_cc.c` by +2 to +28 from line 5440 on; the other files are unmodified.

Directory: `/tmp/claude-0/s/875126406573/scratchpad/pipe/src/buster/compiler/`. Abbreviations: cc = c_tape_cc.c, x86 = c_tape_x86.c, ty = c_tape_types.c, ex = c_tape_expr.c, va = c_tape_values.c, elf = c_tape_elf.c, dw = c_tape_dwarf.c, vec = c_tape_vector.c, seq = c_tape_sequence.c, f80 = c_tape_f80.c, asm = c_tape_asm.c, base = c_tape_base.c, pipe = c_tape_pipe.c. `TapeCC` is x86:592-875, `TapeCompiled` elf:156-202, `TapeDwarf` dw:307-396.

**Method and limits.** I grepped every writer of each field and read the functions cited. I did not read line by line: cc:1040-1525 (`tape_cc_initializer`, scanned for object writes only), most of ex/va/vec, and c_tape_front.c. A write through a local alias pointer could be missing.

## (I) Private per function (reset or balanced): per-thread copies suffice

- **Reset in `tape_cc_function`** (cc:4887-4906): `function_target/features/type/start, locals, temps, frame_max, out_args_max, aligned_init_undo, return_slot, va_save, label_count, label_ref_count, computed_gotos, label_addresses, asm_local_count, case_count, replay_used, gp_free, xmm_free`. Also `function_noreturn/popcnt` (cc:4884-4885), `frame_patch` (cc:4921), `scope_depth` (cc:4924, 5422), `unreachable` (cc:4928), `control_count` (cc:5423), `va_gp/va_fp/va_stack` (cc:4843-4845).
- **Per-function arrays:** `controls`, `labels`, `label_refs`, `cases`, `replay_kinds/data/pairs` (filled cc:4636-4660, read cc:4163-4202), `asm_locals` (asm:107-110), `compounds`, `stmt_exprs`, `values`/`ops`, and the `undo` log (which restores shared arrays, see A).
- **`label_indices[ident]`** is never reset. cc:4368-4387 validates each hit (`index >= count || labels[index].ident != ident`), so it is a stale-tolerant cache indexed by identifier.
- **Scratch:**
  - `seq_scratch` (seq:76-98, lazy span seq:84).
  - `case_keys` (lazy, cc:3948-3950).
  - `init_spans` (lazy growth cc:855-871; base restored cc:1522, 2264).
  - `compound_frames` (lazy, cc:2447-2450).
  - `compiled->scratch`: dead code is emitted there (ex:165-196; also cc:422).
  - The wide-offset ring `wide_offsets/wide_owners/wide_offset_count` (va:2716-2734, cc:255-259; the count is only compared for equality) and `wide_pending*`.
- **Transient or difference-only:** `seq_mods` (ex:400, 482; seq:58-70), `last`, `condition`, `last_sizeof_type`, `constant`, `dead`, `unevaluated`, `detached`, `param_lists`, `star_arrays`, `enum_constant` (saved and restored, ty:4330-4335), `vtop/otop`. `last` and `condition` are not reset at function entry; I found no read before a write but did not prove it.
- **Window cursor:** `kinds, data, pairs, pos, hold, seq_start` (x86:595-600).
- **Hand-off values the declarator leaves for the body** (must be captured at the `{`):
  - `pending_sym/type/name` (cc:3498-3501).
  - `param_names[]/param_name_count` (ty:3277-3278, 3522, 3541; read cc:4690).
  - `register_params/array_params/const_params` (reset cc:3328-3330; read cc:4699, 4808-4821).
  - With DWARF: `dwarf->function_place` (cc:3503) and `param_places`.
  - `tape_cc_defer` already captures sym, type, name, tokens and parameter names (cc:3231-3256), but not the three masks.

## (II) Append-only shared tables whose order reaches the object

1. **`.text`** (`cc->cp/text`, x86:610-611).
   - Each function is aligned to 16 with `0xcc` from the previous one's end (cc:4875-4878).
   - Everything recorded is an absolute text offset (`tape_cc_here`, x86:915): reloc and fixup offsets, `syms[].value`, `functions[].start`, label addends, DWARF addresses.
   - Internal jumps and switch tables are relative (cc:4089-4098), so a body is relocatable once those records are rebased.
   - `used` is set at cc:5591.
2. **`compiled->relocs[TEXT]/reloc_counts`** (elf:169-170; append `tape_object_reloc`, elf:297-310).
   - Body writers: `tape_x_global` (x86:1018-1028, only `if (cc->dead == 0)`), calls (ex:1179, 1665, 1670, 1725), TLS (ex:4099-4123).
   - Emitted in table order: `r_info = ELF64_R_INFO(number[in[i].sym], type)` (elf:748-756).
   - Side effect: `syms[sym].flags |= BUSTER_TAPE_SYM_REFERENCED` (elf:304).
3. **`compiled->fixups/fixup_count`** (elf:173-174; `tape_object_fixup`, elf:312-324; from ex:1175, 1661). Resolved at elf:542-555. Order is not visible; offsets are absolute.
4. **`compiled->functions/function_count`**: appended at cc:5429-5433. One FDE each in table order, `r_addend = functions[i].start` (elf:789-805). Deferred bodies append at the unit's end (cc:5504-5525).
5. **`compiled->syms/sym_count`** (with `sym_calls[]`, `cc->sym_targets[]`); append `tape_object_symbol` (elf:271-281).
   - Body writers: local statics (cc:3057) and block-scope `extern`/function declarations through `tape_cc_global_symbol` (cc:1799-1805; callers cc:3129, 3473, 3702). The latter also sets `cc->globals[name] = sym`, which is never undone.
   - File scope appends too, interleaved.
   - Creation order is the `.symtab`/`.strtab` order (elf:640-699) and the `.bss` order of tentatives (elf:566-576).
   - cc:1682 compares `sym < cc->inline_mark`, a creation-order test.
6. **Local static names:** `uint32_t number = cc->static_counter++;` (cc:3045) gives `<ident>.<n>`, unit-wide.
   - Stored through `tape_object_name` (cc:3064; `compiled->names/names_used`, elf:284-295) and copied to `.strtab` (elf:683-685).
   - Asm-label and alias names are also appended to `names` (ty:1424, 1504).
   - `local_statics[]/local_static_count` (cc:3026-3031) and `dotted_labels[]/dotted_label_count` (ty:1213-1241) feed bail-only checks.
7. **`.rodata.str1.1` and `cc->literal_sets[512][2]`** (x86:874), in `tape_cc_store_literal` (ex:3900-3947).
   - A hit needs an equal `size_tag` and a full `memcmp` against `set[0]` or `set[1]`.
   - A miss appends at `section->used`, then `set[1] = set[0]; set[0] = new` (ex:3938-3939).
   - So each literal's offset depends on every earlier literal and on eviction: a third literal in a set forgets the oldest, and a later duplicate of it is stored again.
   - There is no tail merging, and the section is not `SHF_MERGE` (elf:410-412).
   - Writers: every string token of a body (ex:4250 passes `persistent = true` unconditionally; the store tests neither `dead` nor `unevaluated`), `__func__` (ex:4075-4095, appended on every use, no dedup), and file-scope initializers (cc:644).
   - The section's end is also scratch: adjacent tokens are joined at `bytes + used` (ex:3954, 3974), and a static array initializer rolls back with `used = literal.disp` (cc:656-660).
   - Offsets reach the object as addends against the section symbol (ex:3984).
8. **Other data sections.**
   - `.rodata`: long double constants, 16 bytes each, live code only, no dedup (f80:125-148); const static locals (cc:2046-2054).
   - `.data`, `.data.rel.ro`, `.bss`, `.tdata/.tbss`: static and thread locals (`tape_cc_define_static` cc:2009-2124; cc:3070-3105), interleaved with file-scope objects.
   - These paths assume the object is last in its section: `rodata->used = target->offset` (cc:510-520), the `.bss` move with `data->used = previous_size` (cc:1983-2006), and the realign memmove with reloc fix (cc:2077-2103).
   - Data relocations are appended at cc:533.
   - There is no float/double pool: the only RODATA writers are f80:131 and cc:2046.
9. **Indices into shared reloc tables.**
   - Wide relocs store a reloc index (`reloc_counts[section]`, cc:272-290), patched at elf:762-770.
   - Label-address refs store `.reloc = count - 1u` (cc:961), patched at function end: `compiled->relocs[ref->section][ref->reloc].addend = labels[...].offset` (cc:5416-5420).
10. **`compiled->aliases`** (cc:1929-1942), emitted at elf:580-605.

**Internal append tables.** I found no index of these in a non-DWARF object.

- `types/type_classes/type_count` (`tape_cc_type_new`, ty:318-335), the enum region (ty:339-358), `params/param_count` (ty:3252-3260, 3536), `members/member_count` (ty:4619-4620), `enum_values/enum_value_count` (ty:4212-4227, lazy span ty:4216), `f80_values/f80_count` (f80:49-65).
- A body creates types constantly: each string literal (ex:3983) and `__func__` (ex:4092), each array or function declarator (`tape_cc_array_of`, ty:559-585, always a new entry; ty:3606-3607), record and enum definitions, bit-fields (ty:4767, 4787), packed views (ty:3992-4003), vectors (vec:46-72).
- Pointers and qualifiers are handle bits with no entry (ty:541-550, 308-316).
- There is no dedup beyond the caches in (III).

## (III) Shared tables mutated in place

- **`bindings[ident]`, `tags[ident]`:** bound and undone through ty:702-767. The just-bound entry is edited directly at cc:3145, 3671, 3693, 3706, 3723, 4813, 4821. File scope writes the same slots.
- **`globals[ident]`:** cc:1805, never undone.
- **`syms[sym]` fields:**
  - `flags |= REFERENCED` (elf:304, 319; ex:1171, 1657). This decides symbol emission (elf:646) and which deferred bodies compile (cc:5517).
  - Function entry sets `section/value/DEFINED/type` (cc:4880-4883) and `size` (cc:5425).
  - A block-scope redeclaration can change `type` (cc:1843-1846), ARRAY_ALIGN (1861-1870), NAMED_SECTION (1871-1874), `extra_flags` (1884-1897, 1779), WEAK (1898-1900), visibility (1913-1928), `name` (1943-1946).
  - Static locals: cc:2038-2041, 2108-2114. TLS: cc:3132-3133.
- **`sym_calls[sym]`:** `tape_cc_call_ask` (ex:930-965) caches at a symbol's first call. Library marks are asked only if `(flags & (STATIC | DEFINED)) == 0` at that moment (ex:936, 952). Declarations add marks at cc:1893-1896 and 1782.
- **Checked-calls table** `format_syms/marks/nonnull/format_count`: open-addressed by symbol index (cc:1555-1585); written from ex:948 and cc:1875-1878.
- **Target state:** `sym_targets[]` and `target_calls` (cc:1532-1551). Pure caches of driver answers: `target_hashes/answers` (ty:216-247), `target_unit` (ty:251-261), `target_pair_*` (vec:710-730). pipe:27-28 documents `feature_query` as shareable; I could not determine whether `target_covers` is thread-safe.
- **`types[]` entries:**
  - Record completion (ty:4607-4648). A body completes only records it created, because an inner-scope definition is always a fresh type (ty:1811-1829).
  - Enum-view cache `entry->first = view` (ty:376-400): a body can write this on a file-scope bit-field type.
  - `types[identity].tag = name` (ty:410-418; cc:3452-3455).
  - Enum definition (ty:4349-4356).
- **`member_slots/member_slots_other/member_slot_mask`:** hash keyed by (record type index, name) (ty:814-864). Growth rehashes and swaps the two pointers (ty:781-812).
- **`vector_types[basic][width]`** lazy cache (vec:75-95); `vectors_made` (vec:53; read va:126).
- **Sticky unit state written from bodies:** `declared_alignment` (ty:1125, 1304, 1352; cc:5353), `pack` (cc:5352), `transparent_types/unions/names/count` (cc:3377-3382, not undone; ex:987-989 zeroes the count temporarily), `inline_mark` (ty:1715), `vector_pending` (ty:1079; cc:3181).
- **Arena:** `tape_arena_span` bumps `arena->used` unsynchronized (base:531-541). Body-reachable lazy calls: seq:84; cc:858, 2449, 3950; ty:4216.
- **Bail:**
  - The first reason stays: `if (cc->bail == NULL) { cc->bail = reason; }` (x86:890-899).
  - The object tables set `compiled->bail` (elf:297-352).
  - Refill copies `tape->bail` (ty:81-83).
  - At the end, `cc->bail` wins, else `tape->bail`, else `compiled->bail` (cc:5601-5608), then `tape->bail = cc->bail` (cc:5616).
  - Many loops test `cc->bail == NULL`.

## (IV) File-scope state a body reads that a later declaration changes

- **`bindings[id]`:**
  - Undeclared becomes declared (ex:4192 bails on `NONE`).
  - `kind == TYPEDEF` chooses declaration or expression (cc:4572; ty:1733-1751).
  - `.type` changes after a redeclaration.
  - `GLOBAL` versus `GLOBAL_GOT` comes from `tape_cc_global_binding` (cc:1955-1960).
  - Typedefs are retyped by `tape_cc_enum_complete` (`binding->type = type | qualified`, ty:4189).
  - The vector builtins' names are bound only at the first deferred body (cc:3223, into vec:766-780).
- **`tags[id]` and file-scope `types[]` entries:** `COMPLETE`, size, align, members (ty:4619-4648); forward enums (ty:4480-4488; `forward_enums`, ty:4114-4151, file scope only, bails at depth != 0 at ty:4123-4126).
- **`syms[callee]`:** `DEFINED`, `value` and `STATIC` choose a direct call's encoding (ex:1167-1180, 1651-1670).
  - Defined static, or defined non-PIC: rel32 from `symbol->value`, no relocation.
  - Undefined static: fixup.
  - Otherwise: `R_X86_64_PLT32`.
  - So for a non-static non-PIC callee, the object differs by whether the definition precedes the call.
  - Other reads: `WEAK` (va:254, 938, 1831; ex:3123), `STATIC | SECTION` (va:973-974), `type` (ex:670, 714), the enclosing function's `TENTATIVE` (cc:3021).
- **Unit flags and tables:** `sym_calls`, the format table, `sym_targets`, `target_calls`, `transparent_*`, `declared_alignment` (read ex:3479), `pack` (read ty:4560, 4727; file-scope pragma cc:5576-5577).
- **Bytes of const statics:** `tape_cc_const_zero` (va:2440-2457) reads `sections[object->section].bytes + object->value`. It only decides a bail.
- **`globals[name]`** (cc:1790).
- **Tape side tables:** `numbers`, `strings`, `string_bytes` (cc:320-356; ex:3961-3962; asm:120-122; f80:70-90) and names through `tape_ident_text` (base:865-874; `name_of` when piped).
  - In the piped build the view takes the tables' places with each window (pipe:17-20), so a body must hold its own window's pointers.
  - A body interns nothing: `tape_intern` is called only at cc:172-238 (init) and vec:770 (from `tape_cc_defer`, non-piped).

## (V) DWARF-only state (BUSTER_TAPE_DWARF)

- **Line rows:** `row_places/row_addresses/row_count/last_place/rows/row` (dw:654-707). There is one sequence for all of `.text`, and each row is encoded as a delta from the previous row (dw:541-650), so the bytes depend on the previous function's last row. Function begin adds a row (dw:1721); replay adds one (cc:4185).
- **`.debug_info` entries** (`entries/entry`), appended in compile order: subprogram (dw:1696-1722), parameters (1738-1774), blocks (`scope_blocks[]`, `open_blocks`, 1776-1813), locals (1815-1850), labels (1852-1864), function end (`function_high`, `function_entry`, 1866-1897).
- **Types** (`types/type`): a type's entry is written the first time anything names it (`tape_dwarf_type`, dw:1654-1668; `tape_dwarf_type_new`, 1574-1651; casts, 1672-1680). Its 4-byte offset is copied into entries (dw:1710). So whichever body names a type first fixes all later offsets. State: `handle_rows/handle_dies` (by type index), `sugar_dies`, `frames`, `waiting`.
- **`addresses/address_count`** (dw:475-490): the index is ULEB-encoded in entries (dw:1712), so entry lengths depend on the count so far. `thread_offsets` (dw:500-524).
- **`file_numbers/file_order/file_count`** (dw:451-464): files are numbered by first naming.
- **Side tables:**
  - `sugars/sugar_count/sugar_slots` (dw:764-797; grow swaps pointers, 739-760).
  - `enums`, `enumerators` (dw:899-939).
  - `tag_enums` (undone with tags, ty:728, 739, 754).
  - `ident_enums[ident]` (dw:922, not undone).
  - `enums[].used`, set by any enumerator use (dw:941-949; hook in ex:4862-4883).
  - `inners`, `params`, `type_places` (ty:4550), `member_places`, `owners`, `sym_places/sym_dtypes` (dw:1899-1908).
  - `spec_type/spec_dtype` (dw:952-959), `declarator_*` (ty:3138), `type_name_dtype` (ex:4068), `full`.
- **TapeCC:** per-token `lines/line_files`, `replay_lines/files` (cc:4639-4653), and `silent`, toggled for deferred bodies (cc:5479, 5499).
- **Made into bytes** by `tape_dwarf_finish` (dw:2021-2167; objects in symbol order, 2028-2046) and elf:814-848.

## (VI) Answers

**A. Scopes.** There is one array per namespace, indexed by identifier, shared by file scope, parameters and locals.
- `tape_cc_bind` (ty:702-717): at `scope_depth != 0` it pushes `{ ident, cc->bindings[ident] }` on `cc->undo`, then overwrites the slot.
- `tape_cc_bind_tag` does the same for `cc->tags`, marking the ident with bit 31 (ty:719-741).
- `tape_cc_scope_close(mark)` pops back to the mark, restoring `cc->tags[...] = undo->tag` or `cc->bindings[undo->ident] = undo->value` (ty:743-767).
- Parameters use the same path (cc:4797).
- So a body temporarily overwrites file-scope slots; concurrent bodies need a private copy or an overlay.
- Not undone: `globals[]`, symbol fields, `transparent_*`, `ident_enums`.

**B. Symbol order.** Decided in `tape_object_finish` (elf:640-699).
- Pass 0 takes `BUSTER_TAPE_SYM_STATIC` symbols, pass 1 the rest, each in `syms[]` creation order. Only symbols with `SECTION | DEFINED | REFERENCED` are written (elf:646).
- `number[i] = elf_sym_count` (elf:697). Debug section symbols follow the locals (elf:703-715).
- Indices are embedded in every `r_info` (elf:753), in `.rela.eh_frame` (elf:788, 802), in debug relocs (elf:814-848), and in `sh_info` (elf:716, 963).
- The internal index is everywhere in the generator: `TapeValue.sym`, `TapeReloc.sym`, fixups, `sym_calls[]`, `sym_targets[]`, the format hash, aliases, `TapeDeferred.sym`, DWARF `addresses[].sym` and `sym_places[]`.

**C. `tape_cc_pairs_of`.** Only operand/follower dispatch (ex:4837-4857). `pairs[i] = tape_expr_leads[kinds[i]]`, plus `tape_expr_follows[kinds[i + 1]]` when token i is `TAPE_IDENT` or `TAPE_INT`; `pairs[count] = tape_expr_leads[TAPE_END]`. There is no bracket matching. It is a pure function of two adjacent kinds, and it is already recomputed for copies (cc:4660, 5459).

**D. What a body needs from the window.**
- Besides `kinds`/`data`: `pairs`, `BUSTER_TAPE_WINDOW_PAD` bytes of `TAPE_END` after the end (cc:5456), the numbers and strings tables, and with DWARF `lines/line_files`.
- It must never reach `tape_cc_refill` (ty:57-85; called at ty:110, ex:5236, 5464). The deferred path shows a working shape: `{`…`}` then `TAPE_EOF` (cc:5450-5496).
- `cc->hold` uses:
  - init cc:118;
  - refill ty:60-61, 73-75;
  - `tape_cc_peek_slow` ty:106-113;
  - `tape_cc_hold_begin/end` ty:148-161, used at cc:2136/2178 and ex:4450/4515 (ex:4420, 4474 index from the hold);
  - saved and restored at cc:4169/4181/4196 and 5464/5470/5494;
  - an unused read at cc:5315.
- `cc->seq_start` uses: init cc:119; seq:58-70; ty:61, 77-79; cc:3608, 3656; saved and restored at cc:4170/4182/4197 and 5465/5471/5495. The sequence check re-reads `[seq_start + offset, pos)`.
- Look-behind:
  - `cc->kinds[cc->pos - 1]` at ty:3245, 3302 (guarded by `pos != 0`, inside a parameter list).
  - `tape_cc_check_main` (cc:3274-3280): back up to 256 tokens to `main (`.
  - `tape_cc_transparent_spelling` (cc:1769-1778): scans back from `pos` to the previous `;` or `}`. `{` is not a stop, so for a body's first declaration it reads the enclosing function's declarator before the `{`. This runs only when `transparent_count != 0` and a block-scope function declaration has a transparent-union parameter. It is the only look behind the `{` I found.
  - `tape_cc_type_name_attributes` (ex:4001-4025) re-reads `[start, pos)` forward.

**E. Dependence on what came before.**
- Reaches the object: text position and padding (cc:4875), `static_counter` (cc:3045), string-pool history (ex:3900-3947), section offsets of static locals and f80 objects, symbol creation order, callee `DEFINED` (ex:1167), `REFERENCED` (the deferred set), FDE and reloc order.
- `#pragma pack` inside a function: `cc->pack = cc->data[cc->pos]; cc->declared_alignment = 1;` (cc:5350-5355). It persists after the function and changes later records' layout (ty:4560, 4727). A walker that skips bodies must still see these tokens.
- Only decides whether the unit bails: `declared_alignment` (ex:3479), `transparent_*`, `target_calls`, the `sym_calls` asked-cache, `local_static_count`/`dotted_label_count`, and table capacities.
- Not leaks:
  - `gp_free/xmm_free` are reset at cc:4905-4906 and after `return` (cc:4556-4557).
  - `unreachable` is reset at cc:4928 and only drives bails (cc:5386; va:522).
- Deferred bodies already compile at the unit's end against the final bindings, with whatever `register_params/array_params/const_params` the last declaration left (cc:5481-5485 restore only names, name and symbol).