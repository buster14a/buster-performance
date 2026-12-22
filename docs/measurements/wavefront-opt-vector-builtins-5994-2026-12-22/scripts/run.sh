#!/bin/bash
# run.sh loops|rad: one hold. Rotated order, outputs in /dev/shm, every exit status in the second column.
export LC_ALL=C; cd "$(dirname "$0")" || exit 1; D=/dev/shm/5994b; mkdir -p $D
one() { local l=$1; shift; perf stat -x, -e cycles:u,instructions:u,branch-misses:u,cycles:k -o $D/st taskset -c 2 "$@" > $D/out 2> $D/err; local s=$?; echo "$l $s $(grep -E 'cycles|instr|branch' $D/st | cut -d, -f1 | tr '\n' ' ') $(cksum < $D/out | cut -d' ' -f1)"; }
if [ "$1" = loops ]; then
  for a in base head clang; do cp l-$a $D/; chmod +x $D/l-$a; done
  for r in 1 2 3 4 5 6 7; do for k in 0 1 2 3; do for a in base head clang; do one k$k-$a $D/l-$a $k 4000; done; done; done
else
  arms=(base.0 head.0 base.1040 head.1040 base.4112 head.4112); n=6
  for a in "${arms[@]}"; do cp rad/run/$a $D/$a; chmod +x $D/$a; done; cp rad/run/input $D/input
  for ((r=0;r<6;r++)); do for ((i=0;i<n;i++)); do a=${arms[$(( ((r%2 ? n-1-i : i) + r) % n ))]}; one $a $D/$a --rdi $D/input --out:$D/$a.rdi; done; done
  sha256sum $D/*.rdi | cut -c1-16 | sort | uniq -c
fi
rm -r $D
