#!/bin/bash
# One hold more for one input's default links on one lane (buster#5898): hold.sh's base and head alone, at the same four
# offsets and in the same way, so that a hold has several times its rounds. Run it under exclusive.sh.
#
# usage: hold1.sh INPUT ROUNDS HOLD
set -u
D=$HOME/buster-fast-bench/5898-claude; I=$HOME/buster-fast-bench/5846-claude
input=$1; rounds1=$2; R=$D/results/$input-$3; O=/dev/shm/5898-claude/$input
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
list()
{
    local cpu=$1 p; shift
    local lanes=("$@")
    row() { local name=$1 bin=$2; shift 2; printf '%s\t%s\t-\t%s' "$name" "$cpu" "$D/$bin"; printf '\t%s' "${lanes[@]}" --time "$@" -o "@$O" "${line[@]}"; printf '\n'; }
    for p in 16 32 48 64; do
        row base-$p base-$p
        row head-$p head-$p
    done
}
list 2 --lanes 1 | sed 's/\t\t/\t/g' > "$R/1t.list"
state() { cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; grep MemFree /proc/meminfo; }
state > "$R/before.txt"
"$D/gate6" "$R/1t.list" 1 "$rounds1" "$R/1t.raw.tsv" > "$R/1t.tsv" 2> "$R/1t.err"; echo "1t exit $?" >> "$R/check.txt"
state > "$R/after.txt"
rm -rf "$O"
