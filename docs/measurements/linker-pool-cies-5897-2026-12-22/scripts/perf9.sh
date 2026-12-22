#!/bin/bash
# One hold (buster#5897): main's linker at the offset where the conversion's exports phase is slow (base-64) and at one
# where it isn't (base-16), one lane, sampled by perf: each symbol's cycles a link. Run it under exclusive.sh.
#
# usage: perf9.sh INPUT LINKS X HOLD
set -u
D=$HOME/buster-fast-bench/5897-claude; I=$HOME/buster-fast-bench/5846-claude
input=$1; rounds1=$2; R=$D/results/$input-$4; O=/dev/shm/5897-claude/$input
mkdir -p "$O" "$R"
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
for round in 1 2 3; do
    for b in base-16 base-64; do
        perf record -q -F 25000 -e cycles:u -o "$O/$b.$round" -- taskset -c 2 bash -c 'n=$1; shift; for ((i = 0; i < n; i += 1)); do "$@" > /dev/null 2>&1; done' _ "$rounds1" "$D/$b" --lanes 1 -o "$O/out" "${line[@]}" 2> /dev/null
    done
done
for b in base-16 base-64; do
    for round in 1 2 3; do perf report -i "$O/$b.$round" --stdio -F period,sym --comm "$b" 2> /dev/null | grep -v "^#" | grep . | head -60 > "$R/$b.$round.txt"; done
done
echo "perf exit $?" > "$R/check.txt"
rm -rf "$O"
