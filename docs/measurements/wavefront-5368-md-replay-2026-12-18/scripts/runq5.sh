#!/usr/bin/env bash
# #5368: q5 (fdc30685, + precise dead-operand check, recording under system includers) against q4 (9ff57c38) and main m9 (547ac4f1). Musl list
# rebuilt from /var/lib (deps/musl.list). One grant per run.
set -u
R=/home/david/buster-fast-bench/5301-claude
D=$R/perf
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
LUA=/home/david/buster-fast-bench/census-5321-5287/corpora/lua-5.4.8/src
W=/dev/shm/5368-q5
export EXCLUSIVE_OWNER=claude-5368 EXCLUSIVE_TITLE="Wavefront #5368: replay under -MD" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5368
X=$HOME/buster-fast-bench/exclusive.sh
rm -rf $W; mkdir -p $W/md $W/lua $W/x && cd $W
printf '#include <stdio.h>\nint main(void) { puts("hello"); return 0; }\n' > hello.c
mapfile -t MUSL < $R/deps/musl.list
MF=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include -I$C/libc/musl/include)
mapfile -t LU < <(ls $LUA/*.c | grep -v -e '/lua\.c$' -e '/luac\.c$')
LF=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX)
arms() { local name=$1; shift; local specs=(); while [ "$1" != "--" ]; do specs+=("$1"); shift; done; shift; local out=(); local sep=0
    for s in "${specs[@]}"; do IFS=: read -r label dir extra <<< "$s"; for p in 0 1040 2112; do [ $sep -eq 1 ] && out+=(":::"); sep=1; local a=(); [ -n "$extra" ] && a+=("$extra"); for x in "$@"; do a+=("${x//@O@/$W/x/${name}_${label}_$p.o}"); done; out+=("${label}-p$p" "$D/$dir/buster-wf-cc-p$p" "${a[@]}"); done; done
    printf '%s\0' "${out[@]}"; }
run() { local name=$1 reps=$2 bytes=$3 cwd=$4; shift 4; mapfile -d '' -t A < <(arms "$name" "$@"); (cd "$cwd" && $X timeout -k 5 1500 $D/wf_bench --reps $reps --bytes $bytes --raw $D/logs/$name.raw --pair -- "${A[@]}") > $D/logs/$name.txt 2>&1; echo "RUN $name exit $?"; }
run musl_q5 9 0 $W main:m9: q:q5: -- "${MF[@]}" -c "${MUSL[@]}"
run musl_q5_md 9 0 $W/md q4MD:q4:-MD q5MD:q5:-MD -- "${MF[@]}" -c "${MUSL[@]}"
run musl_q5c_md 9 0 $W/md main:m9: q5MD:q5:-MD -- "${MF[@]}" -c "${MUSL[@]}"
run lua_q5 15 0 $W/lua main:m9: q:q5: -- "${LF[@]}" -c "${LU[@]}"
run lua_q5_md 15 0 $W/lua q4MD:q4:-MD q5MD:q5:-MD -- "${LF[@]}" -c "${LU[@]}"
run lua_q5c_md 15 0 $W/lua main:m9: q5MD:q5:-MD -- "${LF[@]}" -c "${LU[@]}"
run hello_q5 31 0 $W main:m9: q:q5: -- -c hello.c -o @O@
run sqlite_q5 15 9507037 $W main:m9: q:q5: -- -c -w -I$C/sqlite $C/sqlite/sqlite3.c -o @O@
for arm in m9 q4 q5; do for m in plain -MD; do a=(); [ $m = -MD ] && a=(-MD)
    (cd $W/md && $X timeout -k 5 300 taskset -c 2 perf stat -x, -r 20 -e instructions:u,cycles:u,instructions:k,cycles:k $D/$arm/buster-wf-cc-p0 "${a[@]}" "${MF[@]}" -c "${MUSL[@]}" > /dev/null 2> $D/logs/pstatq5_musl_${arm}_$m.txt)
    (cd $W/lua && $X timeout -k 5 300 taskset -c 2 perf stat -x, -r 30 -e instructions:u,cycles:u,instructions:k,cycles:k $D/$arm/buster-wf-cc-p0 "${a[@]}" "${LF[@]}" -c "${LU[@]}" > /dev/null 2> $D/logs/pstatq5_lua_${arm}_$m.txt)
done; done
cp $D/q5/buster-wf-cc-p0 $R/deps/buster-wf-cc
for m in -MD -MMD; do $X timeout -k 5 900 $R/deps/deps.sh musl $m > $R/deps/r9-musl$m.txt 2>&1; echo "DEPS musl $m exit $?"; done
for m in -MD -MMD; do $X timeout -k 5 900 $R/deps/deps.sh sqlite $m > $R/deps/r9-sqlite$m.txt 2>&1; echo "DEPS sqlite $m exit $?"; done
rm -rf $W
echo ALL-DONE
