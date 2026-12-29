SECTIONS {
  .text.wf : {
    *(EXCLUDE_FILE (*:*) .text)
    *(.text.wf_warm_*)
    *(.text.wf_hot_*)
  }
}
INSERT BEFORE .text;
