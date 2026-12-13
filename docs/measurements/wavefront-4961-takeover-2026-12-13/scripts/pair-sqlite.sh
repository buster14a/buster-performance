#!/usr/bin/env bash
# usage: pair-sqlite.sh RAWFILE REPS LABEL=BINARY...  (cold -c of sqlite3.c, interleaved)
set -euo pipefail
D=$HOME/buster-fast-bench/wf-4961-claude
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
raw="$1"; reps="$2"; shift 2
S=$(mktemp -d /dev/shm/wf4961.XXXXXX)
trap "rm -rf $S" EXIT
args=()
first=1
for lb in "$@"; do
  l="${lb%%=*}"; b="${lb#*=}"
  cp --reflink=never "$b" "$S/$l"; sync
  if [ $first -eq 0 ]; then args+=(":::"); fi
  first=0
  args+=("$l" "$S/$l" -c -w "-I$C" "$C/sqlite3.c" -o "$S/$l.o")
done
cat /proc/loadavg
$D/bin/wf_bench --cpu 2 --reps "$reps" --bytes 9507037 --raw "$raw" --pair -- "${args[@]}"
for lb in "$@"; do l="${lb%%=*}"; sha256sum "$S/$l.o" | cut -c1-16; done | sort | uniq -c
cat /proc/loadavg
