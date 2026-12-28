#!/bin/bash
# check.sh CORPUS_DIR NINJA PROBE PLAN [SETTING...]: one run of the candidate in a fresh tree and one over it, each checked
W=$1; N=$2; P=$3; PL=$4; shift 4; X=$W/check.$$; rc=0
norm() { (cd "$1" && "$N" -t deps | awk '/: #deps/{o=$1; next} NF{print o, $1}' | sort); }
[ -f "$W/ref/deps.norm" ] || norm "$W/ref" > "$W/ref/deps.norm"
[ -f "$W/ref/sums" ] || (cd "$W/ref" && cut -f2 "$W/units" | xargs sha256sum) > "$W/ref/sums"
for round in fresh over; do
  if [ $round = fresh ]; then rm -rf "$X"; mkdir -p "$X"; cp "$W/build.ninja" "$X/"; else rm -f "$X"/.ninja_log "$X"/.ninja_deps "$X"/.buster_lock; fi
  out=$(cd "$X" && taskset -c "${CPUS:-0-7}" "$P" --probe "$PL" report "$@" 2>&1); s=$?
  n=$(wc -l < "$W/units"); same=$(cd "$X" && sha256sum -c "$W/ref/sums" 2>/dev/null | grep -c ': OK$')
  left=$(find "$X/obj" -name '*.d' | wc -l); todo=$(cd "$X" && "$N" -n | tail -1); norm "$X" > "$X/deps.norm"; d=$(cmp -s "$X/deps.norm" "$W/ref/deps.norm" && echo same || echo DIFFERENT)
  extra=$(ls -A "$X" | grep -v -x -E 'build.ninja|obj|.ninja_log|.ninja_deps|.buster_lock|deps.norm' | tr '\n' ' ')
  echo "$round: exit $s; objects $same of $n; depfiles left $left; $todo; deps $d ($(wc -l < "$X/deps.norm")); lock file $(stat -c %s "$X/.buster_lock" 2>/dev/null) bytes; extra files: ${extra:-none}"
  echo "   $out"
  [ $s = 0 ] && [ $same = $n ] && [ $left = 0 ] && [ "$todo" = 'ninja: no work to do.' ] && [ $d = same ] && [ -z "$extra" ] || rc=1
done
[ $rc = 0 ] && rm -rf "$X"; exit $rc
