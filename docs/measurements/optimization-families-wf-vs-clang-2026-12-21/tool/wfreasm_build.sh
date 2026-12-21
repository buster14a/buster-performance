#!/bin/bash
# wfreasm_build.sh STUDY ["MODES"]: build bin/wf-MODE (default id rsp nofp; also id+sw, rsp+sw, nofp+sw) from bin/wf's objects with wfreasm.py and GNU as.
set -eu
S=$1
LUA="lapi lauxlib lbaselib lcode lcorolib lctype ldblib ldebug ldo ldump lfunc lgc linit liolib llex lmathlib lmem loadlib lobject lopcodes loslib lparser lstate lstring lstrlib ltable ltablib ltm lua lundump lutf8lib lvm lzio"
for m in ${2:-id rsp nofp}
do
    O=$S/bin/wf-$m
    mkdir -p "$O"
    : > "$O/reasm.log"
    for u in sqlite3 speedtest1 radbin $LUA
    do
        python3 "$S/tool/wfreasm.py" $m "$S/bin/wf/$u.o" "$O/$u.s" 2>> "$O/reasm.log"
        as --64 "$O/$u.s" -o "$O/$u.o"
        rm "$O/$u.s"
    done
    clang -no-pie "$O/sqlite3.o" "$O/speedtest1.o" -o "$O/speedtest1" -lm -ldl
    clang -no-pie $(for u in $LUA; do echo "$O/$u.o"; done) -o "$O/lua" -lm -ldl
    clang -no-pie -Wl,--start-group "$O/radbin.o" "$S"/rad/b3_sse2.o "$S"/rad/b3_sse41.o "$S"/rad/b3_avx2.o "$S"/rad/b3_avx512.o -latomic -Wl,--end-group -lpthread -lm -lrt -ldl -o "$O/radbin"
    grep -c '^kept' "$O/reasm.log" || true
    grep -v '^kept' "$O/reasm.log" | awk '{f+=$3; k+=$5; o+=$9; c+=$12; n+=$15; m+=$20} END{print "functions", f, "kept", k, "operands", o, "chains", c, "cases", n, "copies", m}'
    size "$O/speedtest1" "$O/lua" "$O/radbin" | awk '{print $1, $6}'
done
