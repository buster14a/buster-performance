#!/usr/bin/env python3
# early.py DIR EVENT [list]: gives each sample of the bodies to the innermost function that isn't a utility, and that function's kind; M events a compile
import re,sys,subprocess,collections
d,ev=sys.argv[1],sys.argv[2]; show=len(sys.argv)>3
# used by every operator: the caller decides
util=set('''memcpy memset memmove __memcpy_avx512_unaligned_erms __memset_avx512_unaligned_erms type_byte_size type_pointee_size_rare ty_ptr_warm ty_ptr_slow_cold ty_deref_ext load_widen_warm load_widen_other_rare emit_load_warm emit_load_other_rare
emit_load_lval_slow member_lookup_l2 member_lookup_l2_fi member_lookup_unindexed_cold member_hash_insert_cold emit_narrow_warm type_alignment ty_is_incomplete type_complete check_object_type_cold val_with_mark place_check_store_warm place_check_long_store_warm
place_check_whole_cold place_check_direct_cold emit_copy_gp_cold store_u64_le8 emit_raw_cold emit_raw_reloc_cold ty_varies_cold ty_hf_kind_slow_cold check_half_float_fn_cold check_half_float_slow_cold check_half_float_fn_slow_cold unary_invalid_cold type_postfix_cold type_conditional
obj_rewind rodata_rewind const_val_rewind_cold apply_last_warm emit_branch_if_false postfix_stride_add_cold type_runs_cold arena_alloc arena_push ty_is_vla fold_local_text_cold emit_xmm_mov_gp_cold emit_xmm_mem_cold emit_mov_cold val_drop_mark_cold grow_cold emit_imm64_cold obj_mark convert_invalid_cold arith_odd_cold emit_widen32_warm discard_access_cold const_end_cold'''.split())
walk=set('''eval_expr lower_function_body_fast eval_direct_call_hot apply_binary_hot if_short eval_value call_plain_values_warm expr_postfix_slow_io_cold expr_binop_io_cold expr_unary_io_cold expr_lparen_type_io_cold expr_sc_push_io_cold expr_sc_reduce_io_cold expr_rare_atom_io_cold expr_call_slow_cold
eval_call_1nl_pm eval_call_multi_cold eval_call_var_leaf_cold eval_call_reg_warm eval_direct_call_narrow_cold emit_assign_op emit_cond postfix_eval_idx_expr_cold plain_members_warm vstk_live_mask_warm expr_rare_atom_warm leaf_warm apply_prefix_warm call_load_args_warm call_load_args_cold emit_sc_branch_warm emit_incdec_warm
emit_str_lit_val_warm call_cuts expr_lower_unused lower_expr_unused lower_expr_slice_ex eval_expr_cold lower_cond_cold emit_post_incdec_cold whole_stmt_indexed_cold mark_null_tests stmt_call_hot stmt_call_rest_cold emit_cond_slow_cold call_arg_load_narrow_cold call_scan_args_brackets_cold expr_prefix_cold expr_name_cold leaf_slow intern_undef_sym_cold
check_direct_ai_target_cold unreached direct_late_arg_check_cold expr_sc_val_reduce_cold call_count_check_cold eval_call_1nl_narrow_cold eval_direct_call_after_materialize_cold call_emit_stack_args_cold'''.split())
serial=re.compile(r'^(scope_|hide_rows|show_rows|ai_|items_read|restore_spelled|soft_pack|check_definition|lazy_prepare|dead_|find_outside|emit_return|tag_late|note_const_local|block_depth|eval_always_inline|check_unknown|library_builtin|stmt_|lower_function|enter_params|bind_|scan_addr|switch|emit_switch|parse_fast_type|parse_spelled|parse_|read_spec|lower_local_decl|open_else|type_walk|goto|label|jump|local|brace|close_|emit_referenced|emit_one_deferred|place_|calls_|type_name|lower_stmt_other|finish_do|known_if|dead_end|declare|defer_static|flush|encode|emit_fn|emit_deferred|undo|end_stat|behind|lower_for|for_|expr_stmt|asm|builtin_exp|inl_|specs?_|attr|struct|lower_struct|enum|member_insert|read_fn|fnptr)')
kind=[ # the first that matches
('encoder',r'^encode_'),
('whole calls (structures, indirect, seven or more arguments)',r'^(emit_call_full_cold|materialize_fn_proto|fn_sig|call_through)'),
('initializer elements',r'^(init_|emit_init|make_init|expr_compound_lit|zero_init|emit_zero_slot|array_init|designat|braced_str)'),
('structures by value',r'^(sysv_|emit_sysv|emit_rep_movsb|emit_assign_agg|call_ret_struct|materialize_struct|call_full_struct|copy_struct|call_reg_eval_non_gp|call_reg_alloc_ret|emit_memcpy|agg_|emit_copy_agg|sret|emit_struct|call_reg_emit_ret_special|ret_struct|emit_agg)'),
('bit-fields',r'bitfield|bf_'),
('floating point',r'(_fp_|_fp$|xmm|sse|x87|float|half_float|real_|fold_fp|_f64)'),
('?:',r'(^expr_tern|^tern|cond_|lower_cond_join|conditional)'),
('constants',r'^(eval_global_scalar|comma_right_is|const_|fold_|eval_sizeof|eval_alignof|eval_offsetof|const$|ce_|eval_const|sizeof|eval_array_bound|plain_const)'),
('strings',r'(^ro_str|str_lit|unescape_str|scan_string|str_adj|narrow_str)'),
('builtins, statement expressions, atomics',r'(builtin|stmt_expr|va_arg|atomic|generic|eval_named|always_inline|statement_expr|lock_)'),
('calls that leave',r'^(emit_call|call_|eval_call|eval_direct)'),
('division',r'(divmod|rare_tail|div_)'),
('vectors',r'(_vec_)'),
('mixed widths and casts',r'^(apply_binary_warm|emit_binop|emit_cast|emit_scalar_cast|emit_vec|emit_unary|expr_cassign|emit_assign|expr_assign|expr_lparen_rare|cast_|expr_postfix_rare|widen|binop_|swap|shift)'),
]
runs=int(open(f'{d}/{{}}.{ev}.runs'.format('raddbg')).read().split()[1])
# what the patterns above leave over, looked at one by one
more={'mixed widths and casts':r'^(convert_|emit_explicit_cast|check_cast_type|emit_i128|emit_widen|emit_movabs|pack_or_emit|soft_unpack|expr_unary_imm|operand_class|integer_to_void|pointers_convert|type_plain|ty_is_uncastable|operand_invalid|subscript_invalid|check_modifiable|type_matches|type_promote|type_value|__ashlti3|emit_index_complex|check_complete|type_target|type_align|memcmp|strcmp)',
'constants':r'^(read_type_name|array_word|sizes_of_types|offsetof_walk|val_folded|val_known|push_is_known|infer_expr_type|try_const_expr|unary_expr_|tok_is_pos_zero|show_consts|next_bit_slow|take_sizes|type_ask|make_array_type|unevaluated)',
'vectors':r'^(make_vector_type|vec_|vector_|type_with_lanes|emit_shuffle)','strings':r'^(unescape_|adj_str_len|check_strs)','initializer elements':r'^(list_value_end|bytes_all_zero|count_unsized|next_comma_at|try_zero_static|store_global_const|ginit_push)',
'walk (replaced)':r'^(discard_|direct_args_check|arg_needs_eval|param_word|check_ai_target|expr_deep|expr_spill|spill_vtop|expr_index|expr_member|sc_push_known|sc_reduce_known|eval_rest|count_args|comma_left|library_function)'}
def classify(n):
    if n in walk: return 'walk (replaced)'
    if n.startswith(('block_depth','eval_always_inline','check_unknown','library_builtin','fold_local_text','inl_')): return 'serial (stays)'
    for k,r in kind:
        if re.search(r,n): return k
    if serial.search(n): return 'serial (stays)'
    for k,r in more.items():
        if re.search(r,n): return k
    return 'serial (stays)'
for c in ('sqlite3','raddbg'):
    _,runs,period=open(f'{d}/{c}.{ev}.runs').read().split(); scale=int(period)/int(runs)/1e6
    p=subprocess.Popen(['perf','script','-i',f'{d}/{c}.{ev}.data','--comm','cc','--no-inline','-F','ip,sym'],stdout=subprocess.PIPE,stderr=subprocess.DEVNULL,text=True)
    cut=collections.Counter(); tot=collections.Counter(); fn=collections.defaultdict(collections.Counter); leaf=collections.defaultdict(collections.Counter); every=body=0; n=0
    def done(st):
        global every,body
        if not st: return
        every+=1
        st=[s[3:] if s.startswith('wf_') else s for s in st]
        st=[re.sub(r'\.(llvm|constprop|part|specialized|isra|cold|argelim|argprom).*','',s) for s in st]
        if not any(s.startswith(('lower_function','emit_one_deferred','emit_call_full_cold','emit_referenced_inlines')) for s in st): return # emit_call_full_cold has a frame so large that its chains end there
        body+=1; cut[st[-1]]+=not st[-1].startswith('cc_')
        for s in st:
            if s in util or s=='[unknown]': continue
            k=classify(s); tot[k]+=1; fn[k][s]+=1; leaf[s][st[0]]+=1; return
        tot['unsorted']+=1
    st=[]
    for l in p.stdout:
        l=l.strip()
        if l: st.append(l.split(None,1)[1] if ' ' in l else '[unknown]')
        else: done(st); st=[]
    done(st)
    if show: print('cut off:',{k:v for k,v in cut.items() if v})
    print(f'\n## {c} {ev}: {every*scale:.2f} M in all, {body*scale:.2f} M in bodies, {body} samples')
    n={'sqlite3':17959,'raddbg':132050}[c]; keep=sum(v for k,v in tot.items() if not k.startswith(('walk','serial','encoder'))); ini=tot['initializer elements']
    print('   operators that leave: %d; their functions %.2f M, %.1f each; without the initializer elements %.2f M, %.1f each'%(n,keep*scale,keep*scale*1e6/n,(keep-ini)*scale,(keep-ini)*scale*1e6/(n-{'sqlite3':2357,'raddbg':27372}[c])))
    for k,v in tot.most_common():
        print('  %8.3f M %6d  %s'%(v*scale,v,k))
        if show and not k.startswith(('walk','serial')): print('      '+' '.join('%s %.3f'%(a,b*scale) for a,b in fn[k].most_common(26)))
        if show and k.startswith('serial'): print('      '+' '.join('%s %.3f'%(a,b*scale) for a,b in fn[k].most_common(40)))
