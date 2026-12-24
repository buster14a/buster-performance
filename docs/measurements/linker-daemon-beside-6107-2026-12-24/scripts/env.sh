#!/bin/bash
# The link lines of this record on benchpress, a word a line in lines/INPUT, without -o (from ../linker-daemon-merged-5900-2026-12-22/scripts/lines.sh)
D=$HOME/buster-fast-bench/6107-claude; mkdir -p $D/lines
G=/usr/lib64/gcc/x86_64-pc-linux-gnu/16; L=/usr/lib64
S=(-L$G -L$L -L/lib/../lib64 -L/lib -L/usr/lib)
C=(--hash-style=gnu --build-id --eh-frame-hdr -m elf_x86_64 -pie -dynamic-linker /lib64/ld-linux-x86-64.so.2 $L/Scrt1.o $L/crti.o $G/crtbeginS.o "${S[@]}")
E=($G/crtendS.o $L/crtn.o)
CL=(-lgcc --as-needed -lgcc_s --no-as-needed -lc -lgcc --as-needed -lgcc_s --no-as-needed)
XL=(-lstdc++ -lm -lgcc_s -lgcc -lc -lgcc_s -lgcc)
units() { local i; for ((i = 0; i < $3; i += 1)); do echo $D/inputs/$1/$2$i.o; done; echo $D/inputs/$1/main.o; }
printf '%s\n' "${C[@]}" $(units synth_o s 512) "${CL[@]}" "${E[@]}" > $D/lines/synth_o
printf '%s\n' "${C[@]}" $(units synthcpp_o u 128) "${XL[@]}" "${E[@]}" > $D/lines/synthcpp_o
printf '%s\n' "${C[@]}" $D/inputs/hello.o "${CL[@]}" "${E[@]}" > $D/lines/hello
printf '%s\n' "${C[@]}" $D/inputs/synth_o/main.o $D/inputs/libthin.a "${CL[@]}" "${E[@]}" > $D/lines/thin
wc -l $D/lines/*
