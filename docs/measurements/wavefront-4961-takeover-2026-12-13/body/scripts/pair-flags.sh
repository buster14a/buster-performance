#!/usr/bin/env bash
# usage: pair-tile.sh RAWFILE REPS LABEL=BINARY=FLAGS...  (cold -c of sqlite3.c, interleaved; FLAGS split on :, 0 for none; each variant with its
# own --tile-target; a variant of TILE 0 passes no flag)
set -euo pipefail
D=$HOME/buster-fast-bench/wf-4961-claude
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
raw="$1"; reps="$2"; shift 2
S=$(mktemp -d /dev/shm/wf4961.XXXXXX)
trap "rm -rf $S" EXIT
args=()
first=1
for v in "$@"; do
  l="${v%%=*}"; rest="${v#*=}"; b="${rest%%=*}"; t="${rest#*=}"
  cp --reflink=never "$b" "$S/$l"; sync
  if [ $first -eq 0 ]; then args+=(":::"); fi
  first=0
  if [ "$t" = "0" ]; then
    args+=("$l" "$S/$l" -c -w "-I$C" "$C/sqlite3.c" -o "$S/$l.o")
  else
    IFS=: read -ra fa <<< "$t"; args+=("$l" "$S/$l" -c -w "-I$C" "$C/sqlite3.c" -o "$S/$l.o" "${fa[@]}")
  fi
done
cat /proc/loadavg
$D/bin/wf_bench --cpu 2 --reps "$reps" --bytes 9507037 --raw "$raw" --pair -- "${args[@]}"
for v in "$@"; do l="${v%%=*}"; sha256sum "$S/$l.o" | cut -c1-16; done | sort | uniq -c
cat /proc/loadavg
