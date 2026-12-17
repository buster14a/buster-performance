#!/usr/bin/env bash
# perf stat (user) of the musl 1,336-unit batch, main vs head at pad 0, interleaved, 5 rounds, CPU 2.
D=$HOME/buster-fast-bench/5327-claude/perf
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
B=$HOME/buster-fast-bench/wf-ceiling-agy/corpora
W=/dev/shm/5327-musl
mapfile -t MUSL < $B/musl1336.list
MF=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include -I$C/libc/musl/include)
mkdir -p $W/base $W/head
echo "[pre] loadavg=$(cat /proc/loadavg)"
for r in 1 2 3 4 5; do for v in base head; do
  (cd $W/$v && taskset -c 2 perf stat -x, -e instructions:u,cycles:u,branches:u $D/$v/buster-wf-cc-p0 "${MF[@]}" -c "${MUSL[@]}" 2>&1 >/dev/null | awk -F, -v v=$v -v r=$r '{printf "%s r%d %s %s\n", v, r, $3, $1}')
done; done
n=0; d=0; for f in $W/base/*.o; do n=$((n+1)); cmp -s $f $W/head/$(basename $f) || d=$((d+1)); done; echo "musl objects: $n compared, $d differ"
rm -rf $W
echo "[post] loadavg=$(cat /proc/loadavg)"
