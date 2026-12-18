#!/usr/bin/env bash
# #5301: per-unit depfile file sets, buster-wf-cc against the 9700X's clang, for Lua 33, musl 1,336, sqlite3 and
# RAD's five programs, -MD and -MMD, each unit alone and (Lua, musl) in one batch. Paths go through realpath; clang's
# builtin headers compare by name. Usage: deps.sh CORPUS MODE (one corpus and mode per lock grant).
set -u
D=/home/david/buster-fast-bench/5301-claude/deps
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
B=$HOME/buster-fast-bench/wf-ceiling-agy/corpora
RAD=$HOME/buster-fast-bench/4961-fable52/corpora/rad/raddebugger/build
CL=$(ls -d $HOME/.cache/buster/benchpress-clang/*/bin/clang | head -1)
WF=$D/buster-wf-cc
corpus=$1; mode=$2
W=/dev/shm/5301-deps-$corpus$mode
rm -rf $W; mkdir -p $W/wf $W/cl $W/batch
files() { tr -d '\\\n' < "$1" | tr ' ' '\n' | grep -v -e '^$' -e ':$' | while read -r f; do realpath -m "$f"; done | sed 's#^.*/lib/clang/[0-9][0-9]*/include/#<clang builtin>/#' | sort -u; }
case $corpus in
    lua) mapfile -t U < $B/lua33.list; F=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX); CWD=$W ;;
    musl) mapfile -t U < $D/musl.list; F=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include -I$C/libc/musl/include); CWD=$W ;;
    sqlite) U=($C/sqlite/sqlite3.c); F=(-w -I$C/sqlite); CWD=$W ;;
    rad) U=(../src/metagen/metagen_main.c ../src/raddbg_server/raddbg_server_main.c ../src/radbin/radbin_main.c ../src/linker/lnk.c ../src/raddbg/raddbg_main.c); F=(-w -O0 -g -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system); CWD=$RAD ;;
esac
cd $CWD
bad=0; badb=0; n=0; wfail=0
for i in "${!U[@]}"; do
    u=${U[$i]}
    "$CL" -c $mode "${F[@]}" "$u" -o $W/cl/$i.o -MF $W/cl/$i.d 2> /dev/null || { echo "CLANG-FAIL $u"; continue; }
    if ! $WF -c $mode "${F[@]}" "$u" -o $W/wf/$i.o -MF $W/wf/$i.d 2> $W/wf/$i.err; then echo "WF-FAIL $u: $(head -1 $W/wf/$i.err)"; wfail=$((wfail + 1)); continue; fi
    n=$((n + 1))
    if ! cmp -s <(files $W/cl/$i.d) <(files $W/wf/$i.d); then
        bad=$((bad + 1))
        [ $bad -le 8 ] && { echo "DIFF $u (clang <, wf >):"; diff <(files $W/cl/$i.d) <(files $W/wf/$i.d) | head -12; }
    fi
done
if [ ${#U[@]} -gt 1 ] && [ $corpus != rad ]; then
    (cd $W/batch && $WF -c $mode "${F[@]}" "${U[@]}" 2> err.txt) || echo "WF-BATCH-FAIL: $(head -2 $W/batch/err.txt)"
    for i in "${!U[@]}"; do
        u=${U[$i]}; b=$(basename "${u%.c}").d
        [ -f $W/cl/$i.d ] || continue
        if ! cmp -s <(files $W/cl/$i.d) <(cd $W/batch && files $b); then
            badb=$((badb + 1))
            [ $badb -le 5 ] && { echo "BATCH-DIFF $u (clang <, wf >):"; diff <(files $W/cl/$i.d) <(cd $W/batch && files $b) | head -12; }
        fi
    done
fi
echo "SUMMARY $corpus $mode: units=${#U[@]} compared=$n wf_fail=$wfail single_diff=$bad batch_diff=$badb"
rm -rf $W
