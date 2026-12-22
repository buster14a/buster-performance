#!/bin/bash
# lines.sh OUT: each input's link line on this host, a word a line, in OUT/line-INPUT
D=$HOME/buster-fast-bench/5900-claude; I=$HOME/buster-fast-bench/5846-claude; out=$1; mkdir -p $out
for input in synth_o synth_g buster_self synthcpp_o synthcpp_g; do
G=/usr/lib64/gcc/x86_64-pc-linux-gnu/16
L=/usr/lib64
S=(-L$G -L$L -L/lib/../lib64 -L/lib -L/usr/lib)
C=(--hash-style=gnu --build-id --eh-frame-hdr -m elf_x86_64)
CLIBS=(-lgcc --as-needed -lgcc_s --no-as-needed -lc -lgcc --as-needed -lgcc_s --no-as-needed)
XLIBS=(-lstdc++ -lm -lgcc_s -lgcc -lc -lgcc_s -lgcc)
units() { local d=$1 p=$2 n=$3 i; for ((i = 0; i < n; i += 1)); do echo "$I/inputs/$d/$p$i.o"; done; echo "$I/inputs/$d/main.o"; }
case $input in
synth_o|synth_g) mapfile -t objects < <(units "$input" s 512); libs=("${CLIBS[@]}");;
synthcpp_o|synthcpp_g) mapfile -t objects < <(units "$input" u 128); libs=("${XLIBS[@]}");;
buster_self) mapfile -t objects < <(tr ' ' '\n' < "$I/scripts/buster-link-command.txt" | grep '\.o$' | sed "s|^|$I/inputs/buster_self/|");;
esac
if [ "$input" = buster_self ]; then
    line=("${C[@]}" -static $L/crt1.o $L/crti.o $G/crtbeginT.o "${S[@]}" "${objects[@]}" --push-state --as-needed -lm --pop-state -ldl --start-group -lgcc -lgcc_eh -lc --end-group $G/crtend.o $L/crtn.o)
else
    line=("${C[@]}" -pie -dynamic-linker /lib64/ld-linux-x86-64.so.2 $L/Scrt1.o $L/crti.o $G/crtbeginS.o "${S[@]}" "${objects[@]}" "${libs[@]}" $G/crtendS.o $L/crtn.o)
fi
printf '%s\n' "${line[@]}" > $out/line-$input
done
