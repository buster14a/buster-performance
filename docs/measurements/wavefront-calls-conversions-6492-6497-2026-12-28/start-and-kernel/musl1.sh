#!/bin/bash
# musl1.sh DRIVER OUT [OPTIONS]: executed blocks of one process with musl's 1,336 files, whose outputs exist
S=/tmp/claude-0/s/459211951832/scratchpad; M=/tmp/wf-inputs/corpus/libc/musl; G=/tmp/wf-inputs/corpus/musl-generated/obj; d=$1; o=$2; shift 2
grep "^musl/" $S/gt-tok/tokfuzz.tsv | cut -f2 > $S/t/mu-1336.txt; mkdir -p $S/t/muo; cd $S/t/muo
A=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$M/arch/x86_64 -I$M/arch/generic -I$G/src/internal -I$M/src/include -I$M/src/internal -I$G/include -I$M/include -c); $d "$@" "${A[@]}" $(cat $S/t/mu-1336.txt) && bash $S/tools/native.sh $d $o "$@" "${A[@]}" $(cat $S/t/mu-1336.txt)
