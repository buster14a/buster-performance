SECTIONS {
  .text.wf_cold : { *(.text.unlikely .text.unlikely.* .text.*_unlikely .text.wf_cold*) }
}
INSERT AFTER .text;
