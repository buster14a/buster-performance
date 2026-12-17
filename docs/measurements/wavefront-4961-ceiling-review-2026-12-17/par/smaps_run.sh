#!/usr/bin/env bash
# What an engine has resident when its last unit is compiled: the last object's name is a FIFO, so the compiler
# blocks opening it, and /proc/PID/smaps is read there. Each case with huge pages as the engine asks, and off.
set -uo pipefail
DIR=~/buster-fast-bench/5219-review-claude
CLANG=/home/david/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
P="$DIR/par"
CC="$DIR/base/buster-wf-cc-p0"
"$CLANG" -O2 "$P/thpoff.c" -o "$P/thpoff" || exit 1
OUT=/dev/shm/wf_par_claude
rm -rf "$OUT"; mkdir -p "$OUT"
trap 'rm -rf "$OUT"' EXIT
source "$DIR/scripts/corp.sh"
MUSLF=(-w -std=c99 -D_XOPEN_SOURCE=700 -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal" -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include" -I"$CORP/libc/musl/include" -c)
LUAF=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c)
summ() { # smaps file
  awk '/^[0-9a-f]+-[0-9a-f]+ / {name=$6; if (name=="") name="anon"; range=$1}
       /^Size:/ {s=$2} /^Rss:/ {r=$2} /^AnonHugePages:/ {h=$2}
       /^VmFlags:/ {printf "%8d %8d %8d %s %s\n", r, s, h, name, range; tr+=r; ts+=s; th+=h; if (r>0) n+=1}
       END {printf "%8d %8d %8d TOTAL (%d mappings with resident pages)\n", tr, ts, th, n}' "$1" | sort -k1,1nr | head -${2:-14}
}
one() { # label thp lastobj -- args...
  local label="$1" thp="$2" last="$3"; shift 4
  local d="$OUT/run"; rm -rf "$d"; mkdir -p "$d"
  mkfifo "$d/$last"
  local -a pre=(); [ "$thp" = off ] && pre=("$P/thpoff")
  ( cd "$d" && exec taskset -c 2 "${pre[@]}" "$CC" "$@" ) &
  local pid=$!
  sleep 0.4
  cat "/proc/$pid/smaps" > "$OUT/smaps.txt" 2>/dev/null
  local st; st=$(awk '{print $3}' "/proc/$pid/stat" 2>/dev/null)
  cat "$d/$last" > /dev/null
  wait $pid; local rc=$?
  echo "== $label, huge pages $thp (state at capture $st, exit $rc): resident kB, mapped kB, in huge pages kB"
  summ "$OUT/smaps.txt" "${TOP:-14}"
}
printf 'int x;\n' > "$OUT/x.c"
mapfile -t L8 < <(printf '%s\n' "${LUA_FILES[@]}" | head -5)
mapfile -t M8 < <(printf '%s\n' "${MUSL_FILES[@]}" | head -167)
lastobj() { basename "${1%.c}.o"; }
for thp in on off; do
  one "int x;" $thp x.o -- -c "$OUT/x.c" -o x.o
  one "Lua, first 5 units" $thp "$(lastobj "${L8[-1]}")" -- "${LUAF[@]}" "${L8[@]}"
  one "Lua, 33 units" $thp "$(lastobj "${LUA_FILES[-1]}")" -- "${LUAF[@]}" "${LUA_FILES[@]}"
  one "musl, first 167 units" $thp "$(lastobj "${M8[-1]}")" -- "${MUSLF[@]}" "${M8[@]}"
  one "musl, 1,336 units" $thp "$(lastobj "${MUSL_FILES[-1]}")" -- "${MUSLF[@]}" "${MUSL_FILES[@]}"
done
