#!/usr/bin/env python3
"""
Census #5491 Part 1 Complete Exact PC Classifier:
Assigns every single PC in the union of Top-100 LBR (180 PCs) + high IBS_ops (5 PCs)
across all 5 corpora into mutually exclusive (S), (M), (E) buckets based on audited
DWARF inline chains + x86-64 disassembly + C source lines.
"""
import csv
import json
import os
from collections import Counter, defaultdict

SCRATCH = "/home/antigravity/.gemini/jetski/brain/v1/default/jetski_remote_agents_3p_devbox/bd1076fc-08c1-42bf-a82c-4adff727b812/scratch"
OUT = f"{SCRATCH}/bench_data/out"
RES = f"{SCRATCH}/classified"
os.makedirs(RES, exist_ok=True)

CORPORA = ["sqlite3", "raddbg", "lnk", "lua33", "musl1336"]
ctx = json.load(open(f"{OUT}/union_top_pcs_context.json"))

# Exact audited classification map for ALL 185 PCs: pc -> (bucket, subcat, short_desc)
# Buckets:
#   S = Syntax / Grammar / Control-flow token transitions (irreducible by V4-B Shannon-Fano wall)
#   M = Semantic / Type / Width / Signedness / Storage / ABI / RegAlloc / Scope-Binding / Addr-Taken
#   E = Escape / Overflow / Capacity / Ring-Flush / Cold-Error Guards
EXACT_CLASS = {
    # --- wf_lower_function_body_fast (.text.wf_hot_be) ---
    "0x4b1819": ("S", "stmt_dispatch", "k == WF_TOK_IDENT"),
    "0x4b1a73": ("S", "stmt_dispatch", "k == WF_TOK_RBRACE"),
    "0x4b1ce3": ("S", "stmt_dispatch", "k == IF || k == WHILE"),
    "0x4b1e24": ("S", "stmt_dispatch", "k == WF_TOK_KW_RETURN"),
    "0x4b1e29": ("S", "stmt_dispatch", "k == WF_TOK_LPAREN"),
    "0x4b1ecc": ("S", "stmt_dispatch", "wf_role_lut[k] & DECL_KW"),
    "0x4b1ed1": ("S", "stmt_dispatch", "k == WF_TOK_SEMI"),
    "0x4b1ed6": ("S", "stmt_dispatch", "k == WF_TOK_LBRACE"),
    "0x4b1f67": ("S", "stmt_dispatch", "wf_role_lut[k] & UNARY"),
    "0x4b17f5": ("S", "stmt_loop", "while (p < body_end)"),
    "0x4b1824": ("S", "stmt_label", "k1 == WF_TOK_COLON (LBR NT-fallback IP)"),
    "0x4b1847": ("M", "sym_typedef", "wf_bind_sym_kind(lb) == WF_SYM_TYPEDEF"),
    "0x4b1850": ("S", "stmt_assign_syn", "k1 == WF_TOK_ASSIGN"),
    "0x4b1860": ("S", "stmt_assign_syn", "kinds[p+3] == WF_TOK_SEMI"),
    "0x4b194d": ("M", "reg_vs_stack", "fast-assign l_is_reg ? lv_reg : ..."),
    "0x4b1aa1": ("S", "ctrl_close", "while (ctrl_st >= closed_d)"),
    "0x4b1ac4": ("S", "ctrl_close", "top->kind == 4 (for) || >= 6 (switch/do)"),
    "0x4b1af9": ("M", "scope_undo", "if (fr.undo_mark < eng->undo_count)"),
    "0x4b1b1e": ("M", "scope_undo", "wf_bind_pop_to while (uc > mark)"),
    "0x4b1b79": ("S", "ctrl_else", "fr.kind == 1 (if) before else check"),
    "0x4b1b80": ("S", "ctrl_else", "kinds[p] == WF_TOK_KW_ELSE"),
    "0x4b1ba0": ("S", "ctrl_close", "if (fr.kind == 3) (while back-edge)"),
    "0x4b1e79": ("S", "stmt_return_syn", "return with expr vs bare return;"),
    "0x4b2060": ("S", "stmt_return_syn", "return IDENT; leaf fast path"),
    "0x4b2133": ("M", "type_widen", "return fty==64 && rty<64 widen"),
    "0x4b2160": ("S", "stmt_return_syn", "return before body_end -> jmp epilogue"),
    "0x4b1fa5": ("S", "ctrl_unbraced", "ctrl_st == 255 (unbraced single-stmt ctrl)"),
    "0x4b1fd6": ("S", "ctrl_unbraced", "unbraced top->kind == 2 (else) vs if"),
    "0x4b1fdf": ("S", "ctrl_unbraced", "unbraced kinds[p] != WF_TOK_KW_ELSE"),

    # --- wf_eval_expr (.text.wf_hot_be) ---
    "0x4b226c": ("S", "atom_dispatch", "k == WF_TOK_IDENT"),
    "0x4b2275": ("S", "atom_dispatch", "k == WF_TOK_INT"),
    "0x4b2286": ("S", "atom_dispatch", "wf_role_lut[k] & UNARY"),
    "0x4b228b": ("S", "atom_dispatch", "k == WF_TOK_LPAREN (short path)"),
    "0x4b2299": ("S", "op_stack", "unary push: if (otop != 0)"),
    "0x4b22f5": ("S", "atom_dispatch", "k == WF_TOK_LPAREN"),
    "0x4b2321": ("S", "cast_syntax", "lparen: wf_role_lut[k1] & TYPE_START"),
    "0x4b2326": ("S", "cast_syntax", "lparen: k1 == WF_TOK_IDENT"),
    "0x4b2343": ("S", "cast_syntax", "lparen: wf_role_lut[k2] & AFTER_TDEF"),
    "0x4b236c": ("M", "sym_typedef", "lparen: wf_bind_sym_kind == WF_SYM_TYPEDEF"),
    "0x4b23e3": ("S", "cast_syntax", "lparen: post-cast-check fallthrough IP"),
    "0x4b2432": ("S", "call_detect", "IDENT followed by k1 == LPAREN"),
    "0x4b2445": ("M", "bind_fast", "wf_bind_is_fast(bv) vs wf_leaf_warm"),
    "0x4b2461": ("S", "postfix_check", "(wf_role_lut[k1] & POSTFIX) == 0"),
    "0x4b25c0": ("S", "paren_close", "d_osp >= 0x01000000 (open parens)"),
    "0x4b25c4": ("S", "paren_close", "ik == WF_TOK_RPAREN"),
    "0x4b25e8": ("S", "expr_end", "(push_op | otop) == 0"),
    "0x4b25fc": ("S", "infix_op_kind", "push_op < 0x100000 (normal binop vs ?/:,&&)"),
    "0x4b2630": ("S", "prec_climb", "while (otop > thresh)"),
    "0x4b263a": ("S", "op_stack", "if ((d_osp & 0x3f) != 0) pop ostk"),
    "0x4b265f": ("S", "op_kind", "(op_packed & 0x180) == 0 (binop vs un/sc)"),
    "0x4b266f": ("S", "op_kind", "(op_packed & 0x100) != 0 (unary vs sc/tern)"),
    "0x4b2677": ("M", "reg_target", "unary target_reg: (push_op|otop)==0 ? dst : sreg"),
    "0x4b26a5": ("S", "unary_op_kind", "uop == WF_TOK_AMP"),
    "0x4b26ec": ("S", "unary_op_kind", "uop == 0xfe (cast op)"),
    "0x4b2795": ("M", "reg_target", "binop target_reg: (push_op|otop)==0 ? dst : sreg"),
    "0x4b27f2": ("S", "binop_assign_syn", "tok == WF_TOK_ASSIGN"),
    "0x4b2891": ("M", "assign_type_guard", "assign fast-type/width guard ((lv_ty&lm)|...|w_bad|n_bad)==0"),
    "0x4b289a": ("M", "reg_vs_stack", "assign LHS l_is_reg (reg vs mem store)"),
    "0x4b2b64": ("M", "reg_vs_stack", "assign mem LHS: RHS is reg vs imm/mem"),
    "0x4b2b6d": ("M", "reg_vs_stack", "assign mem LHS: lv is stack or reg != target_reg"),
    "0x4b297d": ("M", "binop_type_guard", "binop fast-type/width guard ((rv_op_sz&0x100)|bad_l|bad_r|sz_bad)==0"),
    "0x4b298e": ("M", "binop_type_guard", "binop RHS non-narrow-mem check (rv_lo & 0x210) != 0x10"),
    "0x4b299b": ("M", "binop_imm_guard", "binop IMM op IMM fold escape ((lv_lo&rv_lo)&IMM)==0"),
    "0x4b2e74": ("S", "infix_op_kind", "(push_op & 0x80) != 0 (short-circuit/ternary)"),
    "0x4b2e80": ("S", "expr_end", "(push_op & 0xffff) == 0 (done after reduce)"),
    "0x4b2ee3": ("S", "op_stack", "push binop: if (otop != 0)"),
    "0x4b2f46": ("S", "paren_close", "after ')': wf_role_lut[ik] & POSTFIX"),
    "0x4b2f4f": ("S", "paren_close", "do-while ik == WF_TOK_RPAREN"),
    "0x4b2f66": ("S", "paren_close", "do-while d_osp >= 0x01000000"),
    "0x4b3036": ("S", "postfix_loop", "while (wf_role_lut[kinds[p]] & POSTFIX)"),
    "0x4b3042": ("S", "postfix_kind", "pk == WF_TOK_ARROW || pk == WF_TOK_DOT"),
    "0x4b3063": ("S", "postfix_kind", "is_arr = (pk == WF_TOK_ARROW) vs DOT"),
    "0x4b30ac": ("M", "member_cache", "wf_member_lookup cache hit (c->full_key == fkey)"),
    "0x4b323b": ("S", "infix_op_kind", "comma/colon inside parens or expr_allow_comma"),

    # --- wf_eval_direct_call_hot (.text.wf_hot_be) ---
    "0x4b335b": ("M", "reg_live_save", "if (vsp != 0) compute live caller-saved regs"),
    "0x4b3412": ("M", "call_abi_sig", "wf_bind_sym_kind==FUNC && ((bv>>32)&1)!=0 (lazy/complex sig)"),
    "0x4b34c7": ("S", "call_arg_loop", "while (p < end && kinds[p] != RPAREN)"),
    "0x4b34e8": ("S", "call_arg_syn", "ak1 == RPAREN || ak1 == COMMA (single-tok arg)"),
    "0x4b34ed": ("S", "call_arg_syn", "ak == WF_TOK_IDENT (leaf arg)"),
    "0x4b3528": ("S", "call_arg_syn", "ak1 == WF_TOK_RPAREN (last arg vs more)"),
    "0x4b355f": ("S", "call_arg_syn", "nl_idx == 0xff (first non-leaf arg vs multi)"),
    "0x4b35ca": ("M", "call_abi_emit", "for (lm = leaf_mask; lm != 0; ...) emit GP arg loads"),
    "0x4b36d8": ("E", "undef_sym_guard", "if (sym_idx == 0) intern undef callee sym"),
    "0x4b372b": ("M", "call_abi_ret", "rty struct-by-value return check"),
    "0x4b3734": ("M", "reg_target", "if (call_dst != WF_REG_RAX) emit mov dst, rax"),

    # --- wf_lower_function (.text.wf_hot_be) ---
    "0x4b10ec": ("M", "addr_taken_scan", "if (tile->has_amp && body_start+2 < body_end)"),
    "0x4b112d": ("M", "addr_taken_scan", "if (any != 0) call wf_scan_addr_taken_cold"),
    "0x4b16a7": ("M", "addr_taken_scan", "for (w = w0+1; w < w1; w++) OR amp_mask words"),
    "0x4b129e": ("M", "param_bind_loop", "for (a = 0; a < nparams; a++) bind ABI params"),
    "0x4b1620": ("M", "scope_undo", "fn exit wf_bind_pop_to while (uc > mark)"),

    # --- .text.wf_warm_be helpers ---
    "0x4a9c5a": ("M", "addr_taken_scan", "wf_scan_addr_taken_cold while (bits != 0)"),
    "0x4a9caf": ("S", "addr_taken_syn", "wf_scan_addr_taken_cold while (kinds[q] == LPAREN)"),
    "0x4a9cf1": ("M", "addr_taken_scan", "wf_scan_addr_taken_cold !pointee check (part 1)"),
    "0x4a9cfa": ("M", "addr_taken_scan", "wf_scan_addr_taken_cold !pointee && (lp<=1||...)"),
    "0x4a9d2b": ("M", "addr_taken_scan", "wf_scan_addr_taken_cold bloom/dedup check"),
    "0x4a9dfa": ("M", "addr_taken_scan", "wf_scan_addr_taken_cold if (w >= end_w)"),
    "0x4aa030": ("M", "addr_taken_lookup", "wf_is_addr_taken_slow_cold for (i < nat)"),
    "0x4aa03d": ("M", "addr_taken_lookup", "wf_is_addr_taken_slow_cold if (at_ids[i] == id)"),
    "0x4aa1a4": ("M", "scope_undo", "wf_close_brace_for_warm wf_bind_pop_to while (uc > mark)"),
    "0x4aa2a9": ("M", "cond_cc_fusion", "wf_emit_cond if (r.cc != 0 && mop_count > 0)"),
    "0x4aa3b1": ("M", "reg_redundant_mov", "wf_emit_load_warm if ((vlo & 63) == dst_reg)"),
    "0x4aa4ff": ("S", "decl_type_syn", "wf_stmt_local_decl_warm kinds[q] == WF_TOK_KW_INT"),
    "0x4aa5c5": ("S", "decl_ptr_syn", "wf_stmt_local_decl_warm pk == WF_TOK_STAR"),
    "0x4aa665": ("E", "decl_cold_escape", "wf_stmt_local_decl_warm cold-decl escape guard"),
    "0x4aa697": ("M", "type_qual_extra", "wf_stmt_local_decl_warm (dex | ident_ty_extra[vid]) != 0"),
    "0x4aa6b5": ("M", "type_struct_decl", "wf_stmt_local_decl_warm if (is_st)"),
    "0x4aa6e3": ("M", "addr_taken_lookup", "wf_stmt_local_decl_warm fn_at_bloom bit test"),
    "0x4aa72e": ("M", "reg_vs_stack", "wf_stmt_local_decl_warm ur != 0 ? local_reg : local_stack"),
    "0x4aa803": ("S", "decl_init_syn", "wf_stmt_local_decl_warm if (after == WF_TOK_ASSIGN)"),
    "0x4aa830": ("S", "decl_init_syn", "wf_stmt_local_decl_warm kinds[q] == WF_TOK_INT && ;/,"),
    "0x4aa85c": ("S", "decl_comma_syn", "wf_stmt_local_decl_warm after == WF_TOK_COMMA loop"),
    "0x4aa8db": ("M", "type_widen", "wf_stmt_local_decl_warm need_widen (64b <- <64b)"),
    "0x4aa8fd": ("M", "reg_vs_stack", "wf_stmt_local_decl_warm preg != 0xff (reg vs stack init)"),
    "0x4aabc3": ("S", "ctrl_kw_syn", "wf_stmt_ctrl_warm k == BREAK || k == CONTINUE"),
    "0x4aacda": ("S", "ctrl_kw_syn", "wf_stmt_ctrl_warm k == WF_TOK_KW_FOR"),
    "0x4ab0ee": ("S", "ctrl_for_syn", "wf_stmt_ctrl_warm while (pdepths[p] >= pd)"),
    "0x4ab47e": ("S", "cast_ptr_syn", "wf_expr_lparen_type_io_cold while (STAR|CONST|VOL)"),
    "0x4ab483": ("S", "cast_ptr_syn", "wf_expr_lparen_type_io_cold while (STAR|CONST|VOL) #2"),
    "0x4ab500": ("S", "op_stack", "wf_expr_lparen_type_io_cold if (cur_otop != 0)"),
    "0x4ab7ad": ("S", "postfix_sub_syn", "wf_expr_postfix_slow_io_cold pk == LBRACKET"),
    "0x4ab868": ("S", "postfix_sub_syn", "wf_expr_postfix_slow_io_cold kinds[p+2] == RBRACKET"),
    "0x4ab87e": ("S", "postfix_sub_syn", "wf_expr_postfix_slow_io_cold kinds[p+1] == INT|IDENT"),
    "0x4abfe1": ("M", "reg_clash", "wf_expr_binop_io_cold lv_not_r11 (stack/reg check)"),
    "0x4ac105": ("S", "binop_cassign_syn", "wf_expr_binop_io_cold tok in compound-assign range"),
    "0x4ac209": ("M", "binop_type_guard", "wf_expr_binop_io_cold plain int/ptr fast path check"),
    "0x4ac689": ("S", "unary_op_kind", "wf_expr_unary_io_cold uop == WF_TOK_LNOT"),
    "0x4ac7b1": ("M", "type_cast_noop", "wf_expr_unary_io_cold cast noop width/ptr check"),
    "0x4acc00": ("M", "cond_cc_fusion", "wf_expr_sc_reduce_io_cold is_cond && flush_gen match"),
    "0x4acc6d": ("M", "sc_patch_loop", "wf_expr_sc_reduce_io_cold patch short-circuit jmp loop"),
    "0x4acd94": ("S", "sc_op_kind", "wf_expr_sc_push_io_cold sc_kind > 2 (ternary vs &&/||)"),
    "0x4acf25": ("M", "reg_live_save", "wf_vstk_live_mask_warm for (i < vsp)"),
    "0x4acf2f": ("M", "reg_live_save", "wf_vstk_live_mask_warm if (sv is live reg)"),
    "0x4acff5": ("S", "call_1nl_syn", "wf_eval_call_1nl_pm p->f syntax check #1"),
    "0x4ad004": ("S", "call_1nl_syn", "wf_eval_call_1nl_pm p->f syntax check #2"),
    "0x4ad030": ("S", "call_1nl_syn", "wf_eval_call_1nl_pm p->f syntax check #3"),
    "0x4ad0e6": ("M", "call_arg_type", "wf_eval_call_1nl_pm rare_t (float/struct/etc) check"),
    "0x4ad124": ("S", "call_arg_syn", "wf_eval_call_1nl_pm kinds[p] == WF_TOK_COMMA"),
    "0x4ad3d9": ("S", "call_arg_syn", "wf_eval_call_multi_cold kinds[p] == WF_TOK_COMMA"),
    "0x4ad485": ("M", "call_abi_emit", "wf_eval_call_multi_cold for (a < nreg)"),
    "0x4ad495": ("M", "call_abi_emit", "wf_eval_call_multi_cold (slot_mask >> a) & 1"),
    "0x4adc08": ("M", "type_widen", "wf_load_widen_warm widen64 && !ptr"),
    "0x4adc12": ("M", "type_widen", "wf_load_widen_warm signed vs unsigned reg widen"),
    "0x4add15": ("M", "call_abi_sig", "wf_eval_call_reg_warm ret_is_struct"),
    "0x4add90": ("M", "call_abi_sig", "wf_eval_call_reg_warm sig_ok"),
    "0x4adf18": ("S", "call_arg_syn", "wf_eval_call_reg_warm ak1 == COMMA || RPAREN #1"),
    "0x4adf1e": ("S", "call_arg_syn", "wf_eval_call_reg_warm ak1 == COMMA || RPAREN #2"),
    "0x4adf40": ("S", "call_arg_syn", "wf_eval_call_reg_warm ak switch/IDENT leaf dispatch"),
    "0x4aebec": ("M", "call_abi_emit", "wf_eval_call_reg_warm for (a < na) arg emit loop"),
    "0x4aebfb": ("M", "call_abi_emit", "wf_eval_call_reg_warm if (mode == 0)"),
    "0x4aec6d": ("M", "call_abi_emit", "wf_eval_call_reg_warm mode dispatch jump table"),
    "0x4aee71": ("E", "undef_sym_guard", "wf_eval_call_reg_warm if (sym_idx == 0)"),
    "0x4af0a3": ("M", "call_abi_sig", "wf_eval_call_reg_warm for (i < np) classify params"),
    "0x4af120": ("M", "call_abi_sig", "wf_eval_call_reg_warm pty is struct-by-value"),
    "0x4af9d2": ("S", "decl_type_syn", "wf_parse_fast_type_warm while (CONST|VOL|RESTRICT)"),
    "0x4b01a3": ("M", "cond_cc_fusion", "wf_emit_sc_branch_warm vtop_cc != 0"),
    "0x4a984a": ("M", "type_size", "wf_type_byte_size (t & PTR_MASK) != 0"),
    "0x4a9851": ("M", "type_size", "wf_type_byte_size (t & TY_STRUCT) != 0"),
    "0x4a98ae": ("M", "type_size", "wf_type_byte_size lazy struct materialize check"),
    "0x45ee47": ("M", "type_align", "wf_type_align (t & TY_STRUCT) != 0"),

    # --- .text.unlikely. cold helpers ---
    "0x402099": ("S", "type_spec_syn", "wf_parse_type_flat_impl switch range check"),
    "0x4020a6": ("S", "type_spec_syn", "wf_parse_type_flat_impl switch jump table"),
    "0x402154": ("S", "type_spec_syn", "wf_parse_type_flat_impl k == IDENT typedef check"),
    "0x4049f5": ("S", "str_lit_syn", "wf_unescape_str_cold c == '\\\\'"),
    "0x404b14": ("S", "str_lit_syn", "wf_unescape_str_cold octal escape loop"),
    "0x4058b8": ("S", "sizeof_syn", "wf_eval_sizeof_size_cold kinds[q] == LPAREN"),
    "0x40b292": ("S", "type_spec_syn", "wf_parse_type_impl switch range check"),
    "0x40b29e": ("S", "type_spec_syn", "wf_parse_type_impl switch jump table"),
    "0x40b2b2": ("S", "type_spec_syn", "wf_parse_type_impl switch default/ident"),
    "0x40dcea": ("M", "param_bind_loop", "wf_bind_params_slow_cold for (a < nparams)"),
    "0x40fe80": ("M", "lazy_proto", "wf_materialize_fn_proto_cold pr.has_special|record_sig"),
    "0x40ff12": ("M", "lazy_proto", "wf_materialize_fn_proto_cold restore undo loop #1"),
    "0x40ff52": ("M", "lazy_proto", "wf_materialize_fn_proto_cold restore undo loop #2"),
    "0x412135": ("M", "type_cast_cold", "wf_emit_scalar_cast_cold src is reg vs lval/imm"),
    "0x412535": ("M", "xmm_encode", "wf_emit_xmm_mov_gp_cold if (rex != 0x40)"),
    "0x413b04": ("S", "call_arg_syn", "wf_emit_call_full_cold while (cm != 0) scan commas"),
    "0x414075": ("M", "call_abi_cold", "wf_emit_call_full_cold for (a < nargs) eval loop"),
    "0x4140aa": ("S", "call_arg_syn", "wf_emit_call_full_cold single_tok ? kinds[as] : 0"),
    "0x414109": ("M", "call_abi_cold", "wf_emit_call_full_cold pty scalar/struct check"),
    "0x414902": ("M", "call_abi_cold", "wf_emit_call_full_cold for (a < nargs) emit loop"),
    "0x414919": ("M", "call_abi_cold", "wf_emit_call_full_cold if (cls >= 4 && cls <= 6)"),
    "0x414995": ("M", "call_abi_cold", "wf_emit_call_full_cold else if (cls == 0)"),
    "0x415376": ("S", "call_arg_syn", "wf_call_scan_args_slow_cold while (bits != 0)"),
    "0x41874b": ("M", "zero_slot_loop", "wf_emit_zero_slot_cold for (zo < nbytes)"),
    "0x418f6c": ("M", "init_local_type", "wf_init_local_mem_cold t_is_st check"),
    "0x41c443": ("S", "builtin_syn", "wf_eval_builtin_expr_cold while (!comma)"),
}

# Verify 100% coverage of all 180 LBR Top-100 union PCs!
lbr_union = set()
for c in CORPORA:
    with open(f"{OUT}/top100_lbr_{c}.tsv") as f:
        for row in csv.DictReader(f, delimiter="\t"):
            lbr_union.add(row["pc"])

missing = lbr_union - set(EXACT_CLASS.keys())
assert not missing, f"UNCLASSIFIED PCs in LBR Top-100 union: {sorted(missing)}"
print(f"VERIFIED: 100% of {len(lbr_union)} unique Top-100 LBR PCs explicitly classified!")

# Load baselines
base = {}
with open(f"{OUT}/baselines_summary.tsv") as f:
    for row in csv.DictReader(f, delimiter="\t"):
        base[row["corpus"]] = row

# Compute Part 1 Summary per corpus!
summary_rows = []
m_sites_all = defaultdict(lambda: {c: {"lbr_K": 0.0, "ibs1_m": 0, "ibs1_ret": 0, "ibs1_tak": 0, "ibs0_m": 0, "ibs1_K": 0.0, "ibs0_K": 0.0, "avg_tag": 0.0} for c in CORPORA})

for c in CORPORA:
    fb_bmiss_lbr = float(base[c]["fb_bmiss_est_lbr_K"])
    fb_bmiss_ibs1 = float(base[c]["fb_bmiss_est_ibs_ops_K"])
    total_bmiss_u = float(base[c]["bmiss_u_K"])

    # Read ALL FB PCs for this corpus
    all_rows = list(csv.DictReader(open(f"{OUT}/all_fb_pcs_{c}.tsv"), delimiter="\t"))
    top100_rows = all_rows[:100]
    tail_rows = all_rows[100:]

    tot_lbr_M = sum(int(r["lbr_M"]) for r in all_rows)
    tot_ibs1_m = sum(int(r["ibs_ops_misp"]) for r in all_rows)
    tot_ibs0_m = sum(int(r["ibs_cyc_misp"]) for r in all_rows)

    # Top-100 S/M/E by LBR, IBS1, IBS0
    b_lbr = Counter()
    b_lbr_K = Counter()
    b_ibs1 = Counter()
    b_ibs0 = Counter()
    b_cnt = Counter()

    # Concentration of M inside Top-100 by ELF section
    m_sec_K = Counter()
    m_pcs_this = []

    classified_rows = []
    for r in top100_rows:
        pc = r["pc"]
        bkt, subcat, desc = EXACT_CLASS[pc]
        lm = int(r["lbr_M"])
        lk = float(r["lbr_bmiss_K"])
        i1 = int(r["ibs_ops_misp"])
        i0 = int(r["ibs_cyc_misp"])
        b_lbr[bkt] += lm
        b_lbr_K[bkt] += lk
        b_ibs1[bkt] += i1
        b_ibs0[bkt] += i0
        b_cnt[bkt] += 1
        r_out = dict(r)
        r_out["bucket"] = bkt
        r_out["subcat"] = subcat
        r_out["desc"] = desc
        classified_rows.append(r_out)
        if bkt == "M":
            m_sec_K[r["sec"]] += lk
            m_pcs_this.append((lk, pc, r["sec"], r["sym"], subcat, desc))

    # Write classified Top-100 TSV for this corpus
    fn_out = f"{RES}/top100_classified_{c}.tsv"
    cols = ["rank", "pc", "bucket", "subcat", "desc", "sec", "sym", "inner_src", "asm",
            "lbr_M", "lbr_bmiss_K", "lbr_fb_pct",
            "ibs_ops_ret", "ibs_ops_taken_pct", "ibs_ops_misp", "ibs_ops_misp_t", "ibs_ops_misp_nt", "ibs_ops_bmiss_K",
            "ibs_cyc_misp", "ibs_cyc_bmiss_K", "ibs_cyc_avg_tag", "inlines"]
    with open(fn_out, "w", newline="") as f:
        w = csv.DictWriter(f, fieldnames=cols, delimiter="\t", extrasaction="ignore")
        w.writeheader()
        for r in classified_rows:
            w.writerow(r)

    # Also track ALL M PCs from EXACT_CLASS across all 5 corpora (even if ranked >100 in one corpus!)
    row_by_pc = {r["pc"]: r for r in all_rows}
    for pc, (bkt, subcat, desc) in EXACT_CLASS.items():
        if bkt == "M" and pc in row_by_pc:
            r = row_by_pc[pc]
            m_sites_all[pc][c] = {
                "lbr_K": float(r["lbr_bmiss_K"]),
                "ibs1_m": int(r["ibs_ops_misp"]),
                "ibs1_ret": int(r["ibs_ops_ret"]),
                "ibs1_tak": int(r["ibs_ops_taken"]),
                "ibs0_m": int(r["ibs_cyc_misp"]),
                "ibs1_K": float(r["ibs_ops_bmiss_K"]),
                "ibs0_K": float(r["ibs_cyc_bmiss_K"]),
                "avg_tag": float(r["ibs_cyc_avg_tag"]),
            }

    # Long tail (>Top-100) breakdown by ELF section!
    tail_lbr_K = sum(float(r["lbr_bmiss_K"]) for r in tail_rows)
    tail_sec_K = Counter()
    tail_sec_pcs = Counter()
    tail_sec_fns = defaultdict(set)
    for r in tail_rows:
        tail_sec_K[r["sec"]] += float(r["lbr_bmiss_K"])
        tail_sec_pcs[r["sec"]] += 1
        tail_sec_fns[r["sec"]].add(r["sym"])

    # Total FB by ELF section (Top-100 + tail)
    all_sec_K = Counter()
    all_sec_fns = defaultdict(set)
    for r in all_rows:
        all_sec_K[r["sec"]] += float(r["lbr_bmiss_K"])
        all_sec_fns[r["sec"]].add(r["sym"])

    # Concentration: Top-15 M PCs in hot_be + warm_be
    m_hw = [x for x in m_pcs_this if x[2] in ("hot_be", "warm_be")]
    m_hw.sort(reverse=True)
    top15_m_hw_K = sum(x[0] for x in m_hw[:15])
    all_m_top100_K = b_lbr_K["M"]

    top100_lbr_K = sum(b_lbr_K.values())
    top100_ibs1_sum = sum(b_ibs1.values())
    top100_ibs0_sum = sum(b_ibs0.values())

    print(f"\n=== {c.upper()} (FB LBR={fb_bmiss_lbr:.2f}K, IBS1={fb_bmiss_ibs1:.2f}K, unique_FB_PCs={len(all_rows)}) ===")
    print(f"  Top-100 LBR: {top100_lbr_K:.2f}K ({100*top100_lbr_K/fb_bmiss_lbr:.2f}%) | Long-Tail (>100, {len(tail_rows)} PCs): {tail_lbr_K:.2f}K ({100*tail_lbr_K/fb_bmiss_lbr:.2f}%)")
    for bkt in ("S", "M", "E"):
        print(
            f"    Bucket ({bkt}): {b_cnt[bkt]:2d} PCs | "
            f"LBR={b_lbr_K[bkt]:6.2f}K ({100*b_lbr_K[bkt]/fb_bmiss_lbr:5.2f}% of FB, {100*b_lbr_K[bkt]/top100_lbr_K:5.2f}% of Top-100) | "
            f"IBS1={b_ibs1[bkt]:3d}/{top100_ibs1_sum} ({100*b_ibs1[bkt]/max(1,top100_ibs1_sum):5.2f}% of Top-100) | "
            f"IBS0={b_ibs0[bkt]:3d}/{top100_ibs0_sum} ({100*b_ibs0[bkt]/max(1,top100_ibs0_sum):5.2f}% of Top-100)"
        )
    print(f"  Top-100 (M) by section: hot_be={m_sec_K['hot_be']:.2f}K warm_be={m_sec_K['warm_be']:.2f}K unlikely={m_sec_K['unlikely']:.2f}K other={m_sec_K['.text']:.2f}K")
    print(f"  Top-15 (M) in hot_be+warm_be: {top15_m_hw_K:.2f}K ({100*top15_m_hw_K/max(0.01,all_m_top100_K):.1f}% of Top-100 M, {100*top15_m_hw_K/fb_bmiss_lbr:.2f}% of all FB)")
    print(f"  Long-tail (>100) by section: hot_be={tail_sec_K['hot_be']:.2f}K ({tail_sec_pcs['hot_be']} PCs), warm_be={tail_sec_K['warm_be']:.2f}K ({tail_sec_pcs['warm_be']} PCs), unlikely={tail_sec_K['unlikely']:.2f}K ({tail_sec_pcs['unlikely']} PCs across {len(tail_sec_fns['unlikely'])} cold fns)")

    summary_rows.append({
        "corpus": c,
        "fb_bmiss_lbr_K": round(fb_bmiss_lbr, 2),
        "fb_bmiss_ibs1_K": round(fb_bmiss_ibs1, 2),
        "unique_fb_pcs": len(all_rows),
        "top100_lbr_K": round(top100_lbr_K, 2),
        "top100_lbr_pct": round(100 * top100_lbr_K / fb_bmiss_lbr, 2),
        "tail_lbr_K": round(tail_lbr_K, 2),
        "tail_lbr_pct": round(100 * tail_lbr_K / fb_bmiss_lbr, 2),
        "S_pcs": b_cnt["S"],
        "S_lbr_K": round(b_lbr_K["S"], 2),
        "S_fb_pct": round(100 * b_lbr_K["S"] / fb_bmiss_lbr, 2),
        "S_top100_pct": round(100 * b_lbr_K["S"] / top100_lbr_K, 2),
        "S_ibs1_top100_pct": round(100 * b_ibs1["S"] / max(1, top100_ibs1_sum), 2),
        "M_pcs": b_cnt["M"],
        "M_lbr_K": round(b_lbr_K["M"], 2),
        "M_fb_pct": round(100 * b_lbr_K["M"] / fb_bmiss_lbr, 2),
        "M_top100_pct": round(100 * b_lbr_K["M"] / top100_lbr_K, 2),
        "M_ibs1_top100_pct": round(100 * b_ibs1["M"] / max(1, top100_ibs1_sum), 2),
        "E_pcs": b_cnt["E"],
        "E_lbr_K": round(b_lbr_K["E"], 2),
        "E_fb_pct": round(100 * b_lbr_K["E"] / fb_bmiss_lbr, 2),
        "M_hot_be_K": round(m_sec_K["hot_be"], 2),
        "M_warm_be_K": round(m_sec_K["warm_be"], 2),
        "M_unlikely_K": round(m_sec_K["unlikely"], 2),
        "M_top15_hw_K": round(top15_m_hw_K, 2),
        "tail_hot_be_K": round(tail_sec_K["hot_be"], 2),
        "tail_warm_be_K": round(tail_sec_K["warm_be"], 2),
        "tail_unlikely_K": round(tail_sec_K["unlikely"], 2),
        "tail_unlikely_fns": len(tail_sec_fns["unlikely"]),
    })

with open(f"{RES}/part1_sme_summary.tsv", "w", newline="") as f:
    w = csv.DictWriter(f, fieldnames=list(summary_rows[0].keys()), delimiter="\t")
    w.writeheader()
    for r in summary_rows:
        w.writerow(r)

# Print Top-25 (M) Sites ranked by sum across all 5 corpora (and separately by sqlite3 and raddbg!)
print("\n================ TOP 30 (M) SEMANTIC/TYPE/STORAGE/ABI/REGALLOC SITES (SUM ACROSS 5 CORPORA) ================")
m_rank = []
for pc, cdict in m_sites_all.items():
    bkt, subcat, desc = EXACT_CLASS[pc]
    d = ctx[pc]
    s5 = sum(cdict[c]["lbr_K"] for c in CORPORA)
    m_rank.append((s5, pc, d["sec"], d["sym"], subcat, desc, cdict))
m_rank.sort(reverse=True)

with open(f"{RES}/top_m_sites_all.tsv", "w") as f:
    f.write("rank\tpc\tsec\tsym\tsrc\tsubcat\tdesc\tsum5_K\tsqlite3_K\traddbg_K\tlnk_K\tlua33_K\tmusl_K\t"
            "sq_Tpct\trad_Tpct\tmusl_Tpct\tavg_tag_sq\tavg_tag_rad\n")
    for idx, (s5, pc, sec, sym, subcat, desc, cd) in enumerate(m_rank, 1):
        inl = ctx[pc]["inlines"][0] if ctx[pc]["inlines"] else {"file": "?", "line": 0}
        src = f"{inl['file']}:{inl['line']}"
        def tpct(c):
            ret = cd[c]["ibs1_ret"]
            return f"{100*cd[c]['ibs1_tak']/ret:.1f}%" if ret > 0 else "n/a"
        f.write(
            f"{idx}\t{pc}\t{sec}\t{sym}\t{src}\t{subcat}\t{desc}\t{s5:.2f}\t"
            f"{cd['sqlite3']['lbr_K']:.2f}\t{cd['raddbg']['lbr_K']:.2f}\t{cd['lnk']['lbr_K']:.2f}\t"
            f"{cd['lua33']['lbr_K']:.2f}\t{cd['musl1336']['lbr_K']:.2f}\t"
            f"{tpct('sqlite3')}\t{tpct('raddbg')}\t{tpct('musl1336')}\t"
            f"{cd['sqlite3']['avg_tag']:.1f}\t{cd['raddbg']['avg_tag']:.1f}\n"
        )
        if idx <= 30:
            print(
                f"{idx:2d} {pc} {sec:8s} {sym:28s} {src:25s} sum={s5:5.1f}K "
                f"[sq={cd['sqlite3']['lbr_K']:4.1f} rad={cd['raddbg']['lbr_K']:4.1f} lnk={cd['lnk']['lbr_K']:4.1f} lua={cd['lua33']['lbr_K']:4.1f} musl={cd['musl1336']['lbr_K']:4.1f}] "
                f"T%(sq/rad)={tpct('sqlite3'):>5s}/{tpct('raddbg'):>5s} | {desc}"
            )
