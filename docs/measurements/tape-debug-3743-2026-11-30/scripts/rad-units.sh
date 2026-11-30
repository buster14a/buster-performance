#!/bin/bash
# rad-units.sh RAD COMPILER: the RAD Debugger's Linux units that need no library's headers (four of the five: raddbg
# wants FreeType's), each compiled by the tape path without -g and with it, from RAD's build/ directory with build.sh's
# debug options. RAD: a raddebugger checkout at 5b0d5f67a46af5fffa52322e95a116dabf393103 (its generated sources are in
# the checkout; nothing of it is built or run). For each: the objects' sizes, whether each is the tape path's, whether
# the -g object without its debug sections is the plain one, and what llvm-dwarfdump --verify says of it.
set -u
R=$(cd "$1" && pwd); B=$(realpath "$2")
mkdir -p "$R/build" "$R/local"; cd "$R/build"
F=(-O0 -DBUILD_DEBUG=1 -mcx16 -I../src/ -I../local/ -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf)
for u in radbin/radbin_main:radbin raddbg_server/raddbg_server_main:raddbg_server linker/lnk:radlink metagen/metagen_main:metagen; do
    src=${u%%:*}; out=${u##*:}
    rm -f $out.o $out-g.o
    "$B" -c --tape -w "${F[@]}" ../src/$src.c -o $out.o 2>/dev/null
    "$B" -c -g --tape -w "${F[@]}" ../src/$src.c -o $out-g.o 2>/dev/null
    llvm-objcopy --strip-debug $out.o $out.stripped.o; llvm-objcopy --strip-debug $out-g.o $out-g.stripped.o
    same=$(cmp -s $out.stripped.o $out-g.stripped.o && echo "the plain object without its debug sections" || echo "NOT the plain object's code")
    v=$(llvm-dwarfdump --verify $out-g.o 2>&1)
    echo "$out: $(stat -c %s $out.o) bytes by '$(readelf -p .comment $out.o | grep -o 'buster[a-z -]*' | head -1)'; -g: $(stat -c %s $out-g.o) bytes by '$(readelf -p .comment $out-g.o | grep -o 'buster[a-z -]*' | head -1)', $same;" \
         "llvm-dwarfdump --verify: $(echo "$v" | tail -1) $(echo "$v" | grep -c '^error:') errors, $(echo "$v" | grep -c '^warning:') warnings;" \
         "$(llvm-dwarfdump --debug-info $out-g.o | grep -c DW_TAG_subprogram) functions' entries, $(llvm-dwarfdump --debug-line $out-g.o | grep -c 'file_names\[') files in the line program"
    rm -f $out.stripped.o $out-g.stripped.o
done
