#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
root=$PWD
if [[ ! -x "$root/../2553/package/usr/bin/valgrind" ]]; then
 vg=/tmp/buster-2553-cloud/valgrind/usr/bin/valgrind
 gap=/tmp/buster-2553-cloud/gap
else
 export VALGRIND_LIB="$root/../2553/package/usr/lib/valgrind"
 vg="$root/../2553/package/usr/bin/valgrind"
 gap="$root/../2553/gap"
 export EXCLUSIVE_OWNER=codex-2553 EXCLUSIVE_TITLE="Repeat SQLite’s first layout on identical images and matched database state" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/3726
fi
if [[ -z ${1:-} && -x "$HOME/buster-fast-bench/exclusive.sh" ]]; then
 "$HOME/buster-fast-bench/exclusive.sh" timeout 360 taskset -c 2 bash "$root/sqlite-controls.sh" locked
 exit 0
fi
export LC_ALL=C DEBUGINFOD_URLS=
mkdir -p "$root/control/bin" "$root/control/work"
cd "$root/control/work"
for pair in base head head base; do
 d=$(mktemp -d "$root/control/receipt-$pair-XXXXXXXX")
 cp "$root/$pair/speedtest1-0" "$root/control/bin/speedtest1"
 # Move this comparison's previous databases aside so each invocation begins in the same state.
 for f in counts.db counts.db-wal counts.db-shm verify.db verify.db-wal verify.db-shm; do
   if [[ -e $f ]]; then mv "$f" "$d/prior-$f"; fi
 done
 args=(--shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1)
 "$root/control/bin/speedtest1" "${args[@]}" --verify verify.db > "$d/verify.out"
 grep -Fqx 'Verification Hash: 1248168 a7fa3957840af6d608d53fcdd57a125b35385b9d1e813739' "$d/verify.out"
 "$vg" --tool=callgrind --dump-instr=yes --compress-pos=no --callgrind-out-file="$d/trace.cg" "$root/control/bin/speedtest1" "${args[@]}" counts.db > "$d/output" 2> "$d/diagnostic.log"
 "$gap" count "$root/$pair/speedtest1-0.dis" "$d/trace.cg" "$root/control/bin/speedtest1" 0 "$root/$pair/speedtest1.kinds" > "$d/totals.tsv"
 grep -Fqx $'#check\tunmatched\t0' "$d/totals.tsv"
 gzip "$d/trace.cg" "$d/totals.tsv"
 printf '%s\t%s\n' "$pair" "${d##*/}" >> "$root/control/sequence.tsv"
done
