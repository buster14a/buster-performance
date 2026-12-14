#!/usr/bin/env bash
# usage: pair-batch.sh RAWFILE REPS SET ARM...  ARM = LABEL=BINARY or LABEL=BINARY,FLAG  (SET = syn or musl)
# Times whole batches (one process each), interleaved, with every binary copied fresh. (The record
# wf-4961-takeover-2026-12-13's scripts/pair-batch.sh, with this record's directory.)
set -euo pipefail
D=$HOME/buster-fast-bench/4961-records-claude
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658; M=$C/libc/musl
raw="$1"; reps="$2"; set_="$3"; shift 3
if [ "$set_" = musl ]; then
  FL=(-c -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 "-I$M/arch/x86_64" "-I$M/arch/generic" "-I$C/musl-generated/obj/src/internal" "-I$M/src/include" "-I$M/src/internal" "-I$C/musl-generated/obj/include" "-I$M/include")
  mapfile -t FILES < "$D/musl.files"
else
  SY=$HOME/buster-fast-bench/wf-vs-tape-agy/synth/syn_headers_200
  FL=(-c -w "-I$SY/inc")
  mapfile -t FILES < <(ls "$SY"/*.c)
fi
S=$(mktemp -d /dev/shm/4961rec-pb.XXXXXX)
trap "rm -rf $S" EXIT
args=(); first=1
for arm in "$@"; do
  l="${arm%%=*}"; rest="${arm#*=}"; b="${rest%%,*}"; flag=""; [ "$rest" != "$b" ] && flag="${rest#*,}"
  cp --reflink=never "$b" "$S/$l.bin"; sync
  [ $first -eq 0 ] && args+=(":::")
  first=0
  if [ -n "$flag" ]; then args+=("$l" "$S/$l.bin" "$flag" "${FL[@]}" "${FILES[@]}"); else args+=("$l" "$S/$l.bin" "${FL[@]}" "${FILES[@]}"); fi
done
cd "$S"
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6
$D/bin/head/wf_bench --cpu 2 --reps "$reps" --raw "$raw" --pair -- "${args[@]}"
cat /proc/loadavg
