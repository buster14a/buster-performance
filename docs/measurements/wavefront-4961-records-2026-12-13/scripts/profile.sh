#!/usr/bin/env bash
# usage: profile.sh OUTDIR  -- (under the lock) cycles:u and cycles:k by symbol over 40 runs of musl's batch, old and
# head with the pool (p0 builds), sampled every 100,003 cycles to stay under the 9700X's 63,300 samples/s
set -uo pipefail
out=$(realpath -m "$1"); mkdir -p "$out"
D=$HOME/buster-fast-bench/4961-records-claude
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658; M=$C/libc/musl
MF="-c -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$M/arch/x86_64 -I$M/arch/generic -I$C/musl-generated/obj/src/internal -I$M/src/include -I$M/src/internal -I$C/musl-generated/obj/include -I$M/include"
S=$(mktemp -d /dev/shm/4961rec-prof.XXXXXX)
trap 'rm -rf "$S"' EXIT
export LC_ALL=C
MU=$(tr '\n' ' ' < "$D/musl.files")
cat /proc/loadavg
for b in old head; do
  cp --reflink=never "$D/bin/$b-p0/buster-wf-cc" "$S/$b"; sync
  mkdir -p "$S/w-$b"; cd "$S/w-$b" || exit 1
  for ev in cycles:u cycles:k; do
    taskset -c 2 perf record -q -e "$ev" -c 100003 -o "$S/$b-$ev.data" -- bash -c "for i in \$(seq 40); do $S/$b $MF $MU; done" > /dev/null 2>&1
    perf report -q -i "$S/$b-$ev.data" --sort symbol --stdio 2>/dev/null | head -45 > "$out/$b-${ev%%:*}-${ev##*:}.txt"
    echo "$b $ev samples: $(perf report -q -i "$S/$b-$ev.data" --stdio --sort comm 2>/dev/null | head -3 | tr -s ' ' | tr '\n' ' ')"
  done
done
cat /proc/loadavg
