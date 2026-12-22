#!/bin/bash
# One hold for one input (buster#5846): links and runs each configuration once, takes the census, then times the
# configurations interleaved on one pinned lane and on default lanes. Run it under exclusive.sh.
#
# usage: hold.sh INPUT ROUNDS_1T ROUNDS_MT
set -u
D=$HOME/buster-fast-bench/5846-claude
input=$1; rounds1=$2; roundsmt=$3
main=$D/tree/build/buster-ld
probe=$D/probe/build/buster-ld
O=/dev/shm/5846-claude/$input
R=$D/results/$input
mkdir -p "$O" "$R"
G=/usr/lib64/gcc/x86_64-pc-linux-gnu/16
L=/usr/lib64
S=(-L$G -L$L -L/lib/../lib64 -L/lib -L/usr/lib)
C=(--hash-style=gnu --build-id --eh-frame-hdr -m elf_x86_64)
CLIBS=(-lgcc --as-needed -lgcc_s --no-as-needed -lc -lgcc --as-needed -lgcc_s --no-as-needed)
XLIBS=(-lstdc++ -lm -lgcc_s -lgcc -lc -lgcc_s -lgcc)
units() { local d=$1 p=$2 n=$3 i; for ((i = 0; i < n; i += 1)); do echo "$D/inputs/$d/$p$i.o"; done; echo "$D/inputs/$d/main.o"; }
debug=0
case $input in
synth_o|synth_g) mapfile -t objects < <(units "$input" s 512); libs=("${CLIBS[@]}");;
synthcpp_o|synthcpp_g) mapfile -t objects < <(units "$input" u 128); libs=("${XLIBS[@]}");;
buster_self) mapfile -t objects < <(tr ' ' '\n' < "$D/scripts/buster-link-command.txt" | grep '\.o$' | sed "s|^|$D/inputs/buster_self/|");;
esac
case $input in *_g|buster_self) debug=1;; esac
if [ "$input" = buster_self ]; then
    line=("${C[@]}" -static $L/crt1.o $L/crti.o $G/crtbeginT.o "${S[@]}" "${objects[@]}" --push-state --as-needed -lm --pop-state -ldl --start-group -lgcc -lgcc_eh -lc --end-group $G/crtend.o $L/crtn.o)
else
    line=("${C[@]}" -pie -dynamic-linker /lib64/ld-linux-x86-64.so.2 $L/Scrt1.o $L/crti.o $G/crtbeginS.o "${S[@]}" "${objects[@]}" "${libs[@]}" $G/crtendS.o $L/crtn.o)
fi
eq=(--merge-strings --dedup-unwind)
list()
{
    local mode=$1 cpu=$2; shift 2
    local lanes=("$@")
    row() { local name=$1 env=$2 out=$3 bin=$4; shift 4; printf '%s\t%s\t%s\t%s' "$name" "$cpu" "$env" "$bin"; printf '\t%s' "${lanes[@]}" --time "$@" -o "$out" "${line[@]}"; printf '\n'; }
    row default - "$O/one.out" "$main"
    row dedup - "$O/one.out" "$main" --dedup-unwind
    row merge - "$O/one.out" "$main" --merge-strings
    row equal - "$O/one.out" "$main" "${eq[@]}"
    row probe BUSTER_PROBE=time "$O/one.out" "$probe"
    [ $debug = 1 ] && row plain-debug - "$O/plain.out" "$main" --no-merge-debug-strings
}
list 1t 2 --lanes 1 | sed 's/\t\t/\t/g' > "$R/1t.list"
list mt all | sed 's/\t\t/\t/g' > "$R/mt.list"
state() { cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; grep -E '^(compact_stall|thp_fault_fallback|thp_fault_alloc) ' /proc/vmstat; grep MemFree /proc/meminfo; }
state > "$R/before.txt"
# Each output runs and is the same on one lane and on default lanes; the probe's output is the default's.
{
    for v in default equal; do
        extra=(); [ $v = equal ] && extra=("${eq[@]}")
        for lanes in 1 8; do
            "$main" --lanes $lanes "${extra[@]}" -o "$O/check.out" "${line[@]}" || echo "FAILED $v $lanes"
            if [ "$input" = buster_self ]; then printf 'int main(void){return 0;}\n' > "$O/t.c"; run=$("$O/check.out" -E "$O/t.c" 2>&1 | sha256sum | cut -c1-16); else run=$("$O/check.out" 2>&1 | sha256sum | cut -c1-16); fi
            echo "$v lanes=$lanes size=$(stat -c %s "$O/check.out") sha256=$(sha256sum "$O/check.out" | cut -c1-16) run=$run"
        done
    done
    BUSTER_PROBE=time "$probe" --lanes 8 -o "$O/check.out" "${line[@]}" 2> /dev/null; echo "probe lanes=8 sha256=$(sha256sum "$O/check.out" | cut -c1-16)"
    BUSTER_PROBE=census "$probe" --lanes 1 "${eq[@]}" -o "$O/check.out" "${line[@]}"
} > "$R/check.txt" 2>&1
rm -f "$O/check.out"
"$D/steps" "$R/1t.list" 1 "$rounds1" "$R/1t.raw.tsv" > "$R/1t.tsv" 2> "$R/1t.err"; echo "1t exit $?" >> "$R/check.txt"
"$D/steps" "$R/mt.list" 2 "$roundsmt" "$R/mt.raw.tsv" > "$R/mt.tsv" 2> "$R/mt.err"; echo "mt exit $?" >> "$R/check.txt"
state > "$R/after.txt"
rm -f "$O/one.out" "$O/plain.out" "$O/t.c"
