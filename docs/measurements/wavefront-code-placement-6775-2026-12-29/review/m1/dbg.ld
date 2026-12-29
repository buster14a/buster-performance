SECTIONS
{
    .wf_dbg_text ALIGN(4096) : { *(.text.wf_dbg_*) }
    .wf_dbg_rodata ALIGN(4096) : { *(.rodata.wf_dbg_*) }
    .wf_dbg_data ALIGN(4096) : { *(.data.wf_dbg_*) }
    .wf_dbg_bss : { *(.bss.wf_dbg_*) }
}
INSERT AFTER .bss;
