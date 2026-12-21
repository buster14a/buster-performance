#!/usr/bin/env bash
# usage: run5601.sh PAD ROUNDS   (run under exclusive.sh; one hold per placement)
# Interleaves seven run-time arms of one binary, rotating the order each round, two event passes.
set -uo pipefail
W="$HOME/buster-fast-bench/5601-fallback-price"
pad="$1"; rounds="$2"
CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
SQL="$CORP/sqlite/sqlite3.c"
FLAGS=(-w "-I$CORP/sqlite" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
BIN="$W/bin/b1_p${pad}"
names=(S S2 F L N V X)
declare -A args=(
  [S]="--skip-finalize" [S2]="--skip-finalize" [F]=""
  [L]="--finalize-only labels" [N]="--finalize-only nolabels"
  [V]="--finalize-only fn=sqlite3VdbeExec" [X]="--finalize-only labels-except=sqlite3VdbeExec")
E1="cycles:u,instructions:u,branches:u,branch-misses:u"
E2="cycles:k,L1-icache-load-misses:u,op_cache_hit_miss.op_cache_miss:u,page-faults"
out="$W/raw/p${pad}.csv"; mkdir -p "$W/raw"; : > "$out"
tmp="$(mktemp)"; fail=0
{ echo "=== before pad=$pad ==="; date -u +%FT%TZ; cat /proc/loadavg; } >> "$W/raw/env_p${pad}.log"
for a in "${names[@]}"; do
    # shellcheck disable=SC2086
    taskset -c 2 "$BIN" --file "$SQL" --no-verify ${args[$a]} "${FLAGS[@]}" > "$W/raw/warm_p${pad}_$a.txt" 2>&1 || { echo "warm $a failed" >&2; fail=1; }
done
n=${#names[@]}
for pass in 1 2; do
    if [ "$pass" = 1 ]; then ev="$E1"; else ev="$E2"; fi
    for ((r = 0; r < rounds; r++)); do
        for ((k = 0; k < n; k++)); do
            a="${names[$(((k + r) % n))]}"
            # shellcheck disable=SC2086
            taskset -c 2 perf stat -x, -e "$ev" -o "$tmp" -- "$BIN" --file "$SQL" --no-verify ${args[$a]} "${FLAGS[@]}" > /dev/null 2>&1
            rc=$?
            [ "$rc" = 0 ] || fail=1
            grep -v '^#' "$tmp" | grep -v '^$' | awk -F, -v p="$pad" -v ps="$pass" -v r="$r" -v a="$a" -v rc="$rc" '{print p","ps","r","a","rc","$3","$1}' >> "$out"
        done
    done
done
{ echo "=== after ==="; date -u +%FT%TZ; cat /proc/loadavg; } >> "$W/raw/env_p${pad}.log"
rm -f "$tmp"
echo "RUN5601_DONE pad=$pad fail=$fail lines=$(wc -l < "$out")"
exit "$fail"
