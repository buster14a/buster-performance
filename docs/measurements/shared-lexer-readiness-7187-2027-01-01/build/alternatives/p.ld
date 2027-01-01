/* Disposable #7187 Trial 2 + table grouping p */
SECTIONS {
  .lexer_ro : {
    *cc.o(.wf_lex_data)
    *cc.o(.rodata.cst4 .rodata.cst8 .rodata.cst16)
    *cc.o(.rodata..L.str.66 .rodata..L__const.wf_cc_main.run .rodata..Lswitch.table.wf_if_tree .rodata..Lswitch.table.wf_pp_spell_tok_cold .rodata.unlikely.wf_cond_hdr_build_cold .rodata.unlikely.wf_num_diag_fail_cold .rodata.unlikely.wf_pp_detect_guard_cold .rodata.unlikely.wf_pp_eval_if_regrown_cold .rodata.unlikely.wf_pp_expand_stream_deep_cold .rodata.unlikely.wf_pp_expand_stream_local .rodata.unlikely.wf_pp_pragma_object_cold .rodata.unlikely.wf_pp_spell_lit_value_cold .rodata.unlikely.wf_pp_unknown_directive_cold .rodata.unlikely.wf_vfs_ht_find_cold .rodata.unlikely.wf_vfs_ht_grow_cold .rodata.wf_api_pp_skip_ws .rodata.wf_ascii_lut_lo .rodata.wf_baked_id_factor .rodata.wf_baked_id_ht .rodata.wf_cc_opt_takes_operand_cold.exact .rodata.wf_char3_mid_lut .rodata.wf_char_esc_lut .rodata.wf_cli_operand_rejected .rodata.wf_cond_misplaced_cold.after .rodata.wf_cond_misplaced_cold.without .rodata.wf_cond_valid_name .rodata.wf_dir_word.words .rodata.wf_handle_directive_slow_cold .rodata.wf_hex_lut .rodata.wf_ident_char_lut .rodata.wf_ident_kinds .rodata.wf_if_binary.operators .rodata.wf_if_query_names .rodata.wf_if_tree .rodata.wf_ifx_from_pp .rodata.wf_int_binary .rodata.wf_len_mask24 .rodata.wf_lex_tile_core .rodata.wf_nl_tail_lut .rodata.wf_parse_int_slow .rodata.wf_parse_int_slow_ext .rodata.wf_parse_short_double.powers .rodata.wf_pp_arithmetic .rodata.wf_pp_dup_tok .rodata.wf_pp_eq_tok .rodata.wf_pp_eval_dynamic_cold .rodata.wf_pp_eval_dynamic_cold.version .rodata.wf_pp_eval_if_cold .rodata.wf_pp_eval_if_long_cold .rodata.wf_pp_format_timestamp_cold.days .rodata.wf_pp_format_timestamp_cold.months .rodata.wf_pp_handle_include_impl_cold .rodata.wf_pp_handle_pragma_cold .rodata.wf_pp_if_class .rodata.wf_pp_if_numbers .rodata.wf_pp_names_param_cold.va_args .rodata.wf_pp_names_param_cold.va_opt .rodata.wf_pp_pragma_pack_code_cold .rodata.wf_pp_prec .rodata.wf_pp_single_tok .rodata.wf_pp_spell_tok_cold .rodata.wf_pp_va_args .rodata.wf_pp_va_args_check_cold.va_args .rodata.wf_real_layouts .rodata.wf_skip_prefix.pair .rodata.wf_spl_cls .rodata.wf_splice_joins .rodata.wf_unescape_wide_cold.simple .rodata.wf_warning_allows.warnings)
    *cc.o(.rodata)
  }
  .cc_ro : {
    *cc.o(.rodata.cst32)
    *cc.o(.rodata.wf_cli_* .rodata.wf_tables .rodata.wf_plan_caps .rodata.wf_front_places .rodata.wf_elf_parts .rodata.wf_spec_*)
    *cc.o(.rodata.wf_baked_binds .rodata.wf_baked_ident* .rodata.wf_baked_str* .rodata.wf_baked_short* .rodata.wf_baked_medium*)
    *cc.o(.rodata.*wf_lower* .rodata.*wf_eval* .rodata.*wf_encode* .rodata.wf_binop* .rodata.wf_op* .rodata.wf_ef* .rodata.wf_type* .rodata.wf_load* .rodata.wf_emit* .rodata.wf_*mops)
    *optimizer.o(.rodata.*wf_lex* .rodata.*wf_handle_directive* .rodata.*wf_warp* .rodata.wf_ascii* .rodata.wf_*lut* .rodata.wf_*esc* .rodata.wf_pp_*)
    *optimizer.o(.rodata.wf_ascii* .rodata.wf_ident_char* .rodata.wf_*lut* .rodata.*wf_lex* .rodata.*wf_handle_directive* .rodata.*wf_warp_inactive_if*)
    *optimizer.o(.rodata.wf_cli_* .rodata.wf_tables .rodata.wf_plan_caps .rodata.wf_front_places .rodata.wf_elf_parts .rodata.wf_spec_*)
    *cc.o(.rodata.str1.1 .rodata.str*)
    *cc.o(.rodata.wf_atomic_builtins .rodata.wf_atomic_has_builtin_cold.kw_names .rodata.wf_c11_atomic_builtins .rodata.wf_library_builtins .rodata.wf_sync_builtins)
    *cc.o(.rodata.*)
  }
  .dormant_ro : ALIGN(65536) {
    *optimizer.o(.rodata .rodata.*)
  }
} INSERT BEFORE .rodata;

SECTIONS {
  .sframe : { *(.sframe) }
} INSERT AFTER .eh_frame;

SECTIONS {
  .text_opt : {
    *optimizer.o(.text .text.*)
  }
  .text_libc : ALIGN(65536) {
    *cc.o(.text.unlikely.wf_cc_start_glibc .text.wf_cc_enter_glibc .text.wf_cc_resume .text.main .text.__wrap___register_frame_info .text.__wrap___deregister_frame_info)
    *(EXCLUDE_FILE(*pad.o *cc.o *optimizer.o) .text .text.*)
  }
  .init : { KEEP(*(.init)) }
  .fini : { KEEP(*(.fini)) }
  .iplt : { *(.iplt) }
} INSERT AFTER .text;
