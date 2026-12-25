#!/bin/bash
# cg.sh DIR PROGRAM RUN: executed instructions, loads, stores and jumps of DIR/PROGRAM by callgrind, into DIR/cg.PROGRAM.RUN
set -eu
S=/tmp/claude-0/s/038137940478/scratchpad; d=$(cd "$1" && pwd); p=$2; r=$3; o=$d/cg.$p.$r; w=$(mktemp -d); cd "$w"
vg=(valgrind --tool=callgrind --dump-instr=yes --dump-line=no --collect-jumps=yes --cache-sim=yes --compress-strings=no --compress-pos=no --skip-plt=no --callgrind-out-file=$o)
case $p in
    st) c=("$d/st" --size 25 --verify --testset main);;
    lua.*) c=("$d/lua" $S/wf-lua/${p#lua.}.lua);;
    rad) c=("$d/rad" --rdi "$S/step0/in/radbin_c0g" --out:"$w/x.rdi" --thread_count:1);;
    link) cd "$S/step0/in/coff"; c=("$d/link" /BREPRO /NODEFAULTLIB /ENTRY:mainCRTStartup /SUBSYSTEM:CONSOLE /DEBUG:FULL /RAD_DEBUG /RAD_WORKERS:1 "/OUT:$w/out.exe" "/PDB:$w/out.pdb" @objs.rsp);;
    x.*) c=("$d/${p#x.}");;
esac
s=0; "${vg[@]}" "${c[@]}" > $o.txt 2> $o.err || s=$?
echo "$p $r exit $s $(grep -oE 'Collected : .*' $o.err | cut -c1-60) out $(grep -v 'TOTAL\|\.[0-9][0-9][0-9]s$' $o.txt | md5sum | cut -c1-8) $(cd $w && ls | tr '\n' ' ')"; rm -rf "$w"
