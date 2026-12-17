#!/usr/bin/env bash
# E9: a process a unit against the same units in one process, user+kernel cycles (perf follows children).
set -euo pipefail
DIR=~/buster-fast-bench/5219-review-claude
CC="$DIR/base/buster-wf-cc-p0"
WB="$DIR/bin/wf_bench"
OUT=/dev/shm/wf_e9_claude
rm -rf "$OUT"; mkdir -p "$OUT/ct1" "$OUT/ctb" "$OUT/mu1" "$OUT/lu1" "$OUT/e1"
trap 'rm -rf "$OUT"' EXIT
source "$DIR/scripts/corp.sh"
CT=~/buster-fast-bench/wf-ceiling-agy/corpora/ctest/tests/single-exec
ls "$CT"/*.c | sort > "$OUT/ct.files"
echo "c-testsuite units: $(wc -l < "$OUT/ct.files")"
# lists: one command a line
: > "$OUT/ct.list"; while read -r f; do b=$(basename "$f" .c); echo "$CC -w -c $f -o $OUT/ct1/$b.o" >> "$OUT/ct.list"; done < "$OUT/ct.files"
MUSLF=(-w -std=c99 -D_XOPEN_SOURCE=700 -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal" -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include" -I"$CORP/libc/musl/include")
: > "$OUT/mu.list"; n=0; for f in "${MUSL_FILES[@]}"; do n=$((n+1)); echo "$CC ${MUSLF[*]} -c $f -o $OUT/mu1/u$n.o" >> "$OUT/mu.list"; done
: > "$OUT/lu.list"; for f in "${LUA_FILES[@]}"; do b=$(basename "$f" .c); echo "$CC -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $f -o $OUT/lu1/$b.o" >> "$OUT/lu.list"; done
printf 'int x;\n' > "$OUT/x.c"; : > "$OUT/e.list"; for i in $(seq 1 500); do echo "$CC -c $OUT/x.c -o $OUT/e1/x$i.o" >> "$OUT/e.list"; done
stat1() { # label, cmd...
  local label="$1"; shift
  "$@" >/dev/null 2>&1 || true
  local line
  line=$(taskset -c 2 perf stat -r 5 -x, -e cycles:u -e cycles:k -e task-clock -- "$@" 2>&1 >/dev/null | awk -F, '{ if ($3 ~ /clock/) printf "task-clock=%.2fms ", $1; else printf "%s=%.2fM ", $3, $1/1e6 }')
  echo "$label: $line"
}
stat1 "c-testsuite, a process a unit" "$WB" --run-list-once "$OUT/ct.list"
(cd "$OUT/ctb" && stat1 "c-testsuite, one process    " "$CC" -w -c $(cat "$OUT/ct.files"))
stat1 "musl 1336, a process a unit  " "$WB" --run-list-once "$OUT/mu.list"
args_for musl; (cd "$RUNDIR" && stat1 "musl 1336, one process       " "$CC" "${ARGS[@]}")
stat1 "Lua 33, a process a unit     " "$WB" --run-list-once "$OUT/lu.list"
args_for lua; (cd "$RUNDIR" && stat1 "Lua 33, one process          " "$CC" "${ARGS[@]}")
stat1 "500 empty units, a process a unit" "$WB" --run-list-once "$OUT/e.list"
# the launcher alone: the same list with /bin/true
sed "s#^$CC .*#/usr/bin/true#" "$OUT/ct.list" > "$OUT/true.list"
stat1 "220 x /usr/bin/true through the same launcher" "$WB" --run-list-once "$OUT/true.list"
