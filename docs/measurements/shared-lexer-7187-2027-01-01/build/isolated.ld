SECTIONS {
  .lexer_ro : { *cc.o(.wf_lex_data) }
  .dormant_ro : { *optimizer.o(.rodata .rodata.*) }
} INSERT AFTER .rodata;
