#!/usr/bin/env bash
# #5368: q2 (cca735ac, replay under -MD, per-segment dep files) against main (m8, a00a9e09) and #5381's head (p11, ff5076b8). Musl list
# rebuilt from /var/lib (deps/musl.list). One grant per run.
set -u
R=/home/david/buster-fast-bench/5301-claude
D=$R/perf
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
W=/dev/shm/5368-q2
export EXCLUSIVE_OWNER=claude-5368 EXCLUSIVE_TITLE="Wavefront #5368: replay under -MD" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5368
X=$HOME/buster-fast-bench/exclusive.sh
rm -rf $W; mkdir -p $W/md $W/x && cd $W
printf '#include <stdio.h>\nint main(void) { puts("hello"); return 0; }\n' > hello.c
mapfile -t MUSL < $R/deps/musl.list
MF=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include -I$C/libc/musl/include)
arms() { local name=$1; shift; local specs=(); while [ "$1" != "--" ]; do specs+=("$1"); shift; done; shift; local out=(); local sep=0
    for s in "${specs[@]}"; do IFS=: read -r label dir extra <<< "$s"; for p in 0 1040 2112; do [ $sep -eq 1 ] && out+=(":::"); sep=1; local a=(); [ -n "$extra" ] && a+=("$extra"); for x in "$@"; do a+=("${x//@O@/$W/x/${name}_${label}_$p.o}"); done; out+=("${label}-p$p" "$D/$dir/buster-wf-cc-p$p" "${a[@]}"); done; done
    printf '%s\0' "${out[@]}"; }
run() { local name=$1 reps=$2 bytes=$3 cwd=$4; shift 4; mapfile -d '' -t A < <(arms "$name" "$@"); (cd "$cwd" && $X timeout -k 5 1500 $D/wf_bench --reps $reps --bytes $bytes --raw $D/logs/$name.raw --pair -- "${A[@]}") > $D/logs/$name.txt 2>&1; echo "RUN $name exit $?"; }
run musl_q2 9 0 $W main:m8: a:p11: q:q2: -- "${MF[@]}" -c "${MUSL[@]}"
run musl_q2_md 9 0 $W/md a:p11: aMD:p11:-MD qMD:q2:-MD -- "${MF[@]}" -c "${MUSL[@]}"
run hello_q2 31 0 $W main:m8: a:p11: q:q2: -- -c hello.c -o @O@
run sqlite_q2 15 9507037 $W main:m8: a:p11: q:q2: -- -c -w -I$C/sqlite $C/sqlite/sqlite3.c -o @O@
for p in 0 1040; do for arm in m8 p11 q2; do
    $X timeout -k 5 300 taskset -c 2 perf stat -x, -r 20 -e instructions:u,cycles:u,branch-misses:u $D/$arm/buster-wf-cc-p$p "${MF[@]}" -c "${MUSL[@]}" > /dev/null 2> $D/logs/pstatq2_musl_${arm}_p$p.txt
done; done
cp $D/q2/buster-wf-cc-p0 $R/deps/buster-wf-cc
for m in -MD -MMD; do $X timeout -k 5 900 $R/deps/deps.sh musl $m > $R/deps/r6-musl$m.txt 2>&1; echo "DEPS musl $m exit $?"; done
rm -rf $W
echo ALL-DONE
