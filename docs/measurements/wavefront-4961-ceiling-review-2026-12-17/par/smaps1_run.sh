#!/usr/bin/env bash
# smaps_run.sh for the one-unit inputs. What an engine has resident when its last unit is compiled: the last object's name is a FIFO, so the compiler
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
TOP=22
for u in sqlite raddbg; do
  for thp in on off; do
    args_for $u
    unset 'ARGS[-1]'; unset 'ARGS[-1]'
    one "$u" $thp o.o -- "${ARGS[@]}" -o o.o
  done
done
