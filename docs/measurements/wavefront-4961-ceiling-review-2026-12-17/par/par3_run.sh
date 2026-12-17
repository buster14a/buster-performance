#!/usr/bin/env bash
# Where the kernel's cycles go when 8 shares of a batch run together, against the batch in one process:
# a profile of each (perf record follows the children), and /proc/vmstat's huge-page and compaction counters around each.
set -uo pipefail
DIR=~/buster-fast-bench/5219-review-claude
P="$DIR/par"
CC="$DIR/base/buster-wf-cc-p0"
OUT=/dev/shm/wf_par_claude
RES="$DIR/out/par3"
rm -rf "$OUT" "$RES"; mkdir -p "$OUT" "$RES"
trap 'rm -rf "$OUT"' EXIT
source "$DIR/scripts/corp.sh"
MUSLF=(-w -std=c99 -D_XOPEN_SOURCE=700 -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal" -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include" -I"$CORP/libc/musl/include" -c)
LUAF=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c)
mk() {
  local name="$1" n="$2" mode="$3"; shift 3
  local -a files=("$@")
  local total=${#files[@]}
  for ((i=0;i<n;i++)); do
    mkdir -p "$OUT/$name.$n.$mode/d$i"
    { echo "@dir=$OUT/$name.$n.$mode/d$i"; echo "$CC"; if [ "$name" = musl ]; then printf '%s\n' "${MUSLF[@]}"; else printf '%s\n' "${LUAF[@]}"; fi; } > "$OUT/$name.$n.$mode/c$i"
  done
  for ((k=0;k<total;k++)); do
    if [ "$mode" = rr ]; then i=$((k % n)); else i=$((k * n / total)); fi
    echo "${files[$k]}" >> "$OUT/$name.$n.$mode/c$i"
  done
}
vm() { grep -E '^(thp_fault_alloc|thp_fault_fallback|thp_fault_fallback_charge|compact_stall|compact_fail|compact_success|pgfault|pgalloc_normal|pgfree|allocstall_normal|thp_zero_page_alloc|pgmigrate_success|compact_migrate_scanned|compact_free_scanned) ' /proc/vmstat; }
delta() { paste <(echo "$1") <(echo "$2") | awk '{printf "%s %d  ", $1, $4-$2} END {print ""}'; }
echo "buddyinfo before:"; grep -E 'Normal|DMA32' /proc/buddyinfo
grep -E 'MemFree|MemAvailable|AnonHugePages|^Cached' /proc/meminfo
for name in musl lua; do
  for n in 1 8; do
    mk $name $n blocks $( [ "$name" = musl ] && printf '%s ' "${MUSL_FILES[@]}" || printf '%s ' "${LUA_FILES[@]}" )
    a=$(vm)
    taskset -c 15 "$P/parrun" 9 0 $(for ((i=0;i<n;i++)); do echo "$OUT/$name.$n.blocks/c$i"; done) > "$RES/$name.$n.time.txt"
    b=$(vm)
    echo "$name N=$n (10 reps): $(cat "$RES/$name.$n.time.txt")"
    echo "   vmstat delta: $(delta "$a" "$b")"
    taskset -c 15 perf record -q -e cycles -c 200003 -g -o "$OUT/p.data" -- "$P/parrun" 9 0 $(for ((i=0;i<n;i++)); do echo "$OUT/$name.$n.blocks/c$i"; done) > /dev/null 2> "$RES/$name.$n.record.err" || true
    perf report -i "$OUT/p.data" --no-children --sort dso --stdio 2>/dev/null | grep -v '^#' | grep -v '^$' | grep -E '^ +[0-9]' > "$RES/$name.$n.dso.txt" || true
    perf report -i "$OUT/p.data" --no-children --sort symbol -g none --stdio 2>/dev/null | grep -E '^ +[0-9]' > "$RES/$name.$n.sym.txt" || true
    perf report -i "$OUT/p.data" --no-children --sort symbol -g caller,0.5,callee --stdio --percent-limit 3 2>/dev/null > "$RES/$name.$n.callers.txt" || true
    echo "   samples: $(perf report -i "$OUT/p.data" --stdio 2>/dev/null | grep -m1 'Samples' )"
  done
done
echo "buddyinfo after:"; grep -E 'Normal|DMA32' /proc/buddyinfo
