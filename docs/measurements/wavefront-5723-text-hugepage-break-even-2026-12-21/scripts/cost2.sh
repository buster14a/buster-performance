#!/usr/bin/env bash
set -uo pipefail
W=$HOME/buster-fast-bench/5723-opencode-deepseek
CLANG=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
RES=$W/res/cost2; rm -rf "$RES"; mkdir -p "$RES" "$W/probe/cost2"
"$CLANG" -O2 -Wall -Wextra -Werror "$W/obj/madvise_cost.c" -o "$W/bin/madvise_cost"
EV=cycles:u,cycles:k,instructions:u,instructions:k,page-faults
pstat() { local out="$1"; local name="$2"; shift 2; perf stat -a -C 2 -x, -r 1 -e "$EV" -o "$RES/$name.csv" -- taskset -c 2 "$@" >/dev/null 2>&1; }
fsync1() { python3 -c 'import os,sys; fd=os.open(sys.argv[1],os.O_RDONLY); os.fsync(fd); os.close(fd)' "$1"; }
freeze() { local src="$1" dst="$2"; cat "$src" > "$dst"; sync; fsync1 "$dst"; }

# Already-collapsed file for direct madvise measurement.
cp "$W/bin/buster-wf-cc-thpA" "$W/probe/cost2/collapsed"
sync; fsync1 "$W/probe/cost2/collapsed"
"$W/bin/thpfile" -t "$W/probe/cost2/collapsed"

echo "=== madvise_cost on collapsed file (asks=1 and 1001)"
for n in 1 1001 100001; do
  "$W/bin/madvise_cost" -a $n "$W/probe/cost2/collapsed" | tee -a "$RES/madvise_collapsed.txt"
done
echo "=== madvise_cost fresh file no-touch (first and second call same process vs separate)"
freeze "$W/bin/buster-wf-cc-thpA" "$W/probe/cost2/fresh_nt"
"$W/bin/madvise_cost" -a 1 "$W/probe/cost2/fresh_nt" | tee -a "$RES/madvise_fresh.txt" || true
"$W/bin/madvise_cost" -a 1 "$W/probe/cost2/fresh_nt" | tee -a "$RES/madvise_fresh.txt" || true
freeze "$W/bin/buster-wf-cc-thpA" "$W/probe/cost2/fresh_nt2"
"$W/bin/madvise_cost" -a 2 "$W/probe/cost2/fresh_nt2" | tee -a "$RES/madvise_fresh2.txt" || true
echo "=== madvise_cost fresh file touched"
freeze "$W/bin/buster-wf-cc-thpA" "$W/probe/cost2/fresh_t"
"$W/bin/madvise_cost" -t -a 1 "$W/probe/cost2/fresh_t" | tee -a "$RES/madvise_fresht.txt" || true
echo "=== whole-process ABBA fresh copies touch-only vs touch+collapse"
printf 'round\torder\tmode\tuser\tkernel\tinstr_u\tinstr_k\tfaults\n' > "$RES/fresh_process.tsv"
for r in 1 2 3 4; do
  for k in 1 2; do
    mode=$(( (r + k) % 2 ))
    name="p_${r}_${k}"
    freeze "$W/bin/buster-wf-cc-thpA" "$W/probe/cost2/$name"
    pstat "$RES" "$name" "$W/bin/thpfile" -t -q -a "$mode" "$W/probe/cost2/$name"
    awk -F, -v r="$r" -v k="$k" -v m="$mode" '
      $3=="cycles:u"{u=$1} $3=="cycles:k"{ck=$1} $3=="instructions:u"{iu=$1}
      $3=="instructions:k"{ik=$1} $3=="page-faults"{f=$1}
      END{printf "%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n", r,k,m,u,ck,iu,ik,f}
    ' "$RES/$name.csv" >> "$RES/fresh_process.tsv"
  done
done
cat "$RES/fresh_process.tsv"
echo "=== whole-process on already-collapsed (ask when done)"
for n in 0 1; do
  for r in 1 2 3; do
    pstat "$RES" "coll_${n}_${r}" "$W/bin/thpfile" -q -a "$n" "$W/probe/cost2/collapsed"
  done
done
for n in 0 1; do
  for r in 1 2 3; do
    echo -n "collapsed a=$n r=$r "
    awk -F, '$3=="cycles:u"{u=$1} $3=="cycles:k"{ck=$1} $3=="instructions:u"{iu=$1} $3=="instructions:k"{ik=$1} $3=="page-faults"{f=$1} END{printf "u=%s k=%s iu=%s ik=%s f=%s\n",u,ck,iu,ik,f}' "$RES/coll_${n}_${r}.csv"
  done
done
