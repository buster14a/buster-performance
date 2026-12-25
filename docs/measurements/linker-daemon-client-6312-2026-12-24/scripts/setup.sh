#!/bin/bash
# setup.sh: the link lines of this record on benchpress, a word a line in lines/INPUT, without -o
D=$HOME/buster-fast-bench/6312-claude; mkdir -p $D/lines $D/results
G=/usr/lib64/gcc/x86_64-pc-linux-gnu/16; L=/usr/lib64
C=(--hash-style=gnu --build-id --eh-frame-hdr -m elf_x86_64 -pie -dynamic-linker /lib64/ld-linux-x86-64.so.2 $L/Scrt1.o $L/crti.o $G/crtbeginS.o -L$G -L$L -L/lib/../lib64 -L/lib -L/usr/lib)
E=($G/crtendS.o $L/crtn.o)
CL=(-lgcc --as-needed -lgcc_s --no-as-needed -lc -lgcc --as-needed -lgcc_s --no-as-needed)
printf '%s\n' "${C[@]}" $(for ((i = 0; i < 512; i += 1)); do echo $D/inputs/synth_o/s$i.o; done) $D/inputs/synth_o/main.o "${CL[@]}" "${E[@]}" > $D/lines/synth_o
printf '%s\n' "${C[@]}" $D/inputs/hello.o "${CL[@]}" "${E[@]}" > $D/lines/hello
wc -l $D/lines/*
