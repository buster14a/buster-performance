#!/usr/bin/env bash
# A batch divided among N processes that share nothing, each on its own core (CPUs 0..N-1), against the batch in one
# process; and each share alone on CPU 2, to separate what a share costs from what running them together costs.
# Cycles are perf stat's over the parent and its children, divided by the 10 repetitions (9 timed and 1 warm-up).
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
mk() { # name N mode files... ; mode: rr (round robin) or blocks (contiguous)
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
cyc() { # perf stat csv -> "user M kernel M"
  awk -F, '$3 ~ /cycles:u/ {u=$1} $3 ~ /cycles:k/ {k=$1} END {printf "cycles a rep: user %.2f M kernel %.2f M", u/1e7, k/1e7}' "$1"
}
for n in 1 2 4 8; do
  mk musl $n blocks "${MUSL_FILES[@]}"
  mk musl $n rr "${MUSL_FILES[@]}"
  mk lua $n rr "${LUA_FILES[@]}"
  mk lua $n blocks "${LUA_FILES[@]}"
done
echo "units: musl ${#MUSL_FILES[@]}, lua ${#LUA_FILES[@]}"
for name in musl lua; do
  for mode in blocks rr; do
    for n in 1 2 4 8; do
      printf '%s %s N=%d together: ' "$name" "$mode" "$n"
      taskset -c 15 perf stat -x, -e cycles:u,cycles:k -o "$OUT/ps.txt" -- "$P/parrun" 9 0 $(for ((i=0;i<n;i++)); do echo "$OUT/$name.$n.$mode/c$i"; done) | tr '\n' ' '
      cyc "$OUT/ps.txt"; echo
      if [ "$n" != 1 ]; then
        for ((i=0;i<n;i++)); do
          printf '   share %d alone on CPU 2 (%d units): ' "$i" "$(( $(wc -l < "$OUT/$name.$n.$mode/c$i") - $( [ "$name" = musl ] && echo $(( ${#MUSLF[@]} + 2 )) || echo $(( ${#LUAF[@]} + 2 )) ) ))"
          taskset -c 15 perf stat -x, -e cycles:u,cycles:k -o "$OUT/ps.txt" -- "$P/parrun" 9 2 "$OUT/$name.$n.$mode/c$i" | tr '\n' ' '
          cyc "$OUT/ps.txt"; echo
        done
      fi
    done
  done
done
# every object the split writes is the object the one-process batch writes
for name in musl lua; do
  for mode in blocks rr; do
    for n in 2 4 8; do
      a=$(cd "$OUT/$name.1.$mode/d0" && sha256sum *.o | sha256sum | cut -c1-16)
      b=$(for ((i=0;i<n;i++)); do (cd "$OUT/$name.$n.$mode/d$i" && sha256sum *.o); done | sort -k2 | sha256sum | cut -c1-16)
      c=$(cd "$OUT/$name.1.$mode/d0" && sha256sum *.o | sort -k2 | sha256sum | cut -c1-16)
      echo "objects $name $mode N=$n: one process $c, split $b, $( [ "$b" = "$c" ] && echo identical || echo DIFFERENT ) ($(ls "$OUT/$name.1.$mode/d0" | wc -l) files)"
    done
  done
done
