#!/usr/bin/env bash
# usage: pair-unit.sh RAWFILE REPS "COMPILE ARGS" LABEL=BINARY=FLAGS...  (cold compile of one unit, interleaved;
#   FLAGS split on :, 0 for none)
set -euo pipefail
D=$HOME/buster-fast-bench/wf-4961-claude
raw="$1"; reps="$2"; cargs="$3"; shift 3
S=$(mktemp -d /dev/shm/wf4961u.XXXXXX)
trap "rm -rf $S" EXIT
read -ra ca <<< "$cargs"
args=(); first=1
for v in "$@"; do
  l="${v%%=*}"; rest="${v#*=}"; b="${rest%%=*}"; t="${rest#*=}"
  cp --reflink=never "$b" "$S/$l"; sync
  [ $first -eq 0 ] && args+=(":::")
  first=0
  if [ "$t" = "0" ]; then args+=("$l" "$S/$l" "${ca[@]}" -o "$S/$l.o"); else IFS=: read -ra fa <<< "$t"; args+=("$l" "$S/$l" "${ca[@]}" -o "$S/$l.o" "${fa[@]}"); fi
done
$D/bin/wf_bench --cpu 2 --reps "$reps" --raw "$raw" --pair -- "${args[@]}" | grep -E "^  "
for v in "$@"; do l="${v%%=*}"; sha256sum "$S/$l.o" | cut -c1-16; done | sort | uniq -c
