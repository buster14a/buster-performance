SECTIONS { .dormant_ro : { *optimizer.o(.rodata .rodata.*) } } INSERT AFTER .rodata;
