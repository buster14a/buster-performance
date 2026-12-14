#!/usr/bin/env bash
# usage: karms.sh BIN ROUNDS ARM... : interleaved perf stat -r 15 (kernel/user cycles, faults, task-clock) of sqlite3.c cold
# for each environment arm (e.g. WF_THP=0x21; "-" for none), on one binary; objects compared against the first arm
set -uo pipefail
bin="$1"; rounds="$2"; shift 2
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
S=$(mktemp -d /dev/shm/wfka.XXXXXX); trap 'rm -rf "$S"' EXIT
cp --reflink=never "$bin" "$S/cc"; sync
a="-c -w -I$C/sqlite $C/sqlite/sqlite3.c"
k=0; for arm in "$@"; do e=$arm; [ "$e" = "-" ] && e="WF_NONE=1"; env $e "$S/cc" $a -o "$S/o$k.o"; cmp -s "$S/o0.o" "$S/o$k.o" && echo "arm $k ($arm) object same" || echo "arm $k ($arm) OBJECT DIFFERS"; k=$((k+1)); done
for r in $(seq "$rounds"); do
  k=0
  for arm in "$@"; do
    e=$arm; [ "$e" = "-" ] && e="WF_NONE=1"
    printf "%-14s r%d " "$arm" "$r"
    env $e taskset -c 2 perf stat -x, -e cycles:k,cycles:u,page-faults,task-clock -r 15 "$S/cc" $a -o "$S/x.o" 2>&1 >/dev/null | cut -d, -f1 | tr "\n" " "; echo
    k=$((k+1))
  done
done
