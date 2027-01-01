/* Disposable #7187 Trial 4: Unified .lexer_ro + Pure .cc_ro + Hot-First .dormant_ro & EXEC Partition */
SECTIONS {
  .lexer_ro : {
    *cc.o(.wf_lex_data)
    *cc.o(.rodata.cst4 .rodata.cst8 .rodata.cst16)
@SCANNERS@
    *cc.o(.rodata)
  }
  .cc_ro : {
    *cc.o(.rodata.cst32)
@BUILTINS@
    *cc.o(.rodata.str1.1 .rodata.str*)
    *cc.o(.rodata.wf_cli_* .rodata.wf_tables .rodata.wf_plan_caps .rodata.wf_front_places .rodata.wf_elf_parts .rodata.wf_spec_*)
    *cc.o(.rodata.wf_baked_binds .rodata.wf_baked_ident* .rodata.wf_baked_str* .rodata.wf_baked_short* .rodata.wf_baked_medium*)
    *cc.o(.rodata.*wf_lower* .rodata.*wf_eval* .rodata.*wf_encode* .rodata.wf_binop* .rodata.wf_op* .rodata.wf_ef* .rodata.wf_type* .rodata.wf_load* .rodata.wf_emit* .rodata.wf_*mops)
    *cc.o(.rodata.*)
  }
  .dormant_ro : ALIGN(65536) {
@OPTIMIZER@
    *optimizer.o(.rodata.cst4 .rodata.cst8 .rodata.cst16 .rodata.cst32)
    *optimizer.o(.rodata.str1.1 .rodata.str*)
    *optimizer.o(.rodata)
    *optimizer.o(.rodata.*)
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
