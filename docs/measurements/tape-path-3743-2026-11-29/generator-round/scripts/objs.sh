#!/bin/bash
# objs.sh BIN OUT: every unit of the corpus compiled by the tape path's harness BIN; OUT/hashes.txt gets a line a
# unit and mode: the unit, the mode (pic or no-pic), the harness's status and the object's sha1 (or - where it wrote
# none). The rebuild's oracle: the lines must be the same as the first generator's.
bin=$(readlink -f "$1"); out=$2
mkdir -p "$out"; rm -f "$out"/part-*
B=/home/user/buster
host="--predefines /home/user/work/front/predefines-host.h -isystem /usr/lib/llvm-23/lib/clang/23/include -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include"
one() {
  src=$1; mode=$2; flag=""; [ "$mode" = no-pic ] && flag="--no-pic"
  o=/dev/shm/gen2-$$-$BASHPID.o; rm -f $o
  (cd "$B" && timeout 20 "$bin" $host -I"$(dirname "$src")" $flag "$src" -o $o > /dev/null 2>&1); st=$?
  if [ -s $o ]; then h=$(sha1sum < $o | cut -c1-40); else h=-; fi
  rm -f $o
  echo "$src $mode $st $h"
}
export -f one; export bin host B
( sed "s|^|$B/|" /home/user/work/gen2/corpus-tests.txt; cat /home/user/work/gen2/corpus-cts.txt /home/user/work/gen2/corpus-own.txt ) > "$out/list.txt"
for mode in pic no-pic; do
  xargs -a "$out/list.txt" -P 4 -n 64 bash -c 'for s in "$@"; do one "$s" '$mode'; done' _ > "$out/part-$mode"
done
# sqlite3.c and its shell, with the 9700X job's options
C=/home/user/corpus
sq="--predefines $C/provenance/gnu17-pinned-predefines.txt -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$C/sqlite"
for f in sqlite3.c shell.c; do for flag in "" "--no-pic"; do
  o=/dev/shm/gen2-$$-sq.o; rm -f $o; FEATURES=/home/user/work/front/features-auto.txt "$bin" $sq $flag $C/sqlite/$f -o $o > /dev/null 2>&1; st=$?
  echo "$f ${flag:-pic} $st $( [ -s $o ] && sha1sum < $o | cut -c1-40 || echo -)" >> "$out/part-sqlite"; rm -f $o
done; done
cat "$out"/part-* | sort > "$out/hashes.txt"
awk '{ n += 1; if ($4 != "-") w += 1; s[$3] += 1 } END { printf "%d lines, %d objects written; by status:", n, w; for (k in s) printf " %s: %d", k, s[k]; print "" }' "$out/hashes.txt"
