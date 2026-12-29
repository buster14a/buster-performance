#!/bin/bash
# linux2.sh: the kernel's units again, with the register variable at file scope taken out of asm.h, to see what stops them next.
R=$(cd "$(dirname "$0")" && pwd); cd $R; h=in/linux-6.12.6/arch/x86/include/asm/asm.h; grep -q '^register unsigned long current_stack_pointer' $h && sed -i 's/^register unsigned long current_stack_pointer asm(_ASM_SP);/extern unsigned long current_stack_pointer;/' $h; python3 -I linux.py cc 8 in/linux-6.12.6 in/lin_cmds.tsv out/lin2_cc.txt
