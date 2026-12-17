#!/usr/bin/env bash
# The split of par2_run.sh again with the children's transparent huge pages off (PARRUN_THP=off), next to the same
# rows with them on: what the eight engines' fresh memory costs when it is faulted as touched, 4 KiB at a time.
set -uo pipefail
DIR=~/buster-fast-bench/5219-review-claude
CLANG=/home/david/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
P="$DIR/par"
CC="$DIR/base/buster-wf-cc-p0"
"$CLANG" -O2 "$P/parrun.c" -o "$P/parrun" || exit 1
OUT=/dev/shm/wf_par_claude
rm -rf "$OUT"; mkdir -p "$OUT"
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
cyc() { awk -F, '$3 ~ /cycles:u/ {u=$1} $3 ~ /cycles:k/ {k=$1} $3 ~ /page-faults/ {f=$1} END {printf "cycles a rep: user %.2f M kernel %.2f M, page faults a rep %d", u/1e7, k/1e7, f/10}' "$1"; }
for name in musl lua; do
  for n in 1 2 4 8; do
    mk $name $n blocks $( [ "$name" = musl ] && printf '%s ' "${MUSL_FILES[@]}" || printf '%s ' "${LUA_FILES[@]}" )
  done
  for thp in on off; do
    for n in 1 2 4 8; do
      printf '%s blocks N=%d huge pages %s: ' "$name" "$n" "$thp"
      PARRUN_THP=$thp taskset -c 15 perf stat -x, -e cycles:u,cycles:k,page-faults -o "$OUT/ps.txt" -- "$P/parrun" 9 0 $(for ((i=0;i<n;i++)); do echo "$OUT/$name.$n.blocks/c$i"; done) | tr '\n' ' '
      cyc "$OUT/ps.txt"; echo
    done
  done
  for n in 8; do
    a=$(cd "$OUT/$name.1.blocks/d0" && sha256sum *.o | sort -k2 | sha256sum | cut -c1-16)
    b=$(for ((i=0;i<n;i++)); do (cd "$OUT/$name.$n.blocks/d$i" && sha256sum *.o); done | sort -k2 | sha256sum | cut -c1-16)
    echo "objects $name N=$n (huge pages off, last written): one process $a, split $b, $( [ "$a" = "$b" ] && echo identical || echo DIFFERENT )"
  done
done
# the one-file inputs, to see what small pages cost a single compile
for u in sqlite shell raddbg radbin lnk; do
  args_for $u
  { echo "@dir=$OUT"; echo "$CC"; printf '%s\n' "${ARGS[@]}"; } > "$OUT/one.$u"
  for thp in on off; do
    printf '%s one process huge pages %s: ' "$u" "$thp"
    PARRUN_THP=$thp taskset -c 15 perf stat -x, -e cycles:u,cycles:k,page-faults -o "$OUT/ps.txt" -- "$P/parrun" 9 2 "$OUT/one.$u" | tr '\n' ' '
    cyc "$OUT/ps.txt"; echo
  done
done
