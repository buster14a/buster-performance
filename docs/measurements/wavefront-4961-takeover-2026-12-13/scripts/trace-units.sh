#!/usr/bin/env bash
# usage: trace-units.sh CC_TR FIXCMP_TXT : runs the traced driver on every unit fixcmp.sh listed as differing and
# prints, per unit, the counts of each traced new code path
set -uo pipefail
cc="$1"; list="$2"
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658; M=$C/libc/musl
MF="-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$M/arch/x86_64 -I$M/arch/generic -I$C/musl-generated/obj/src/internal -I$M/src/include -I$M/src/internal -I$C/musl-generated/obj/include -I$M/include"
S=$(mktemp -d /dev/shm/wftr.XXXXXX); trap 'rm -rf "$S"' EXIT
grep '^  /' "$list" | while read -r f; do
  case "$f" in
    */sqlite/*) fl="-w -I$C/sqlite" ;;
    */lua-5.4.8/*) fl="-w -DLUA_COMPAT_5_3 -DLUA_USE_LINUX" ;;
    */musl/*) fl="$MF" ;;
    *) fl="-w" ;;
  esac
  "$cc" -c $fl "$f" -o "$S/x.o" 2> "$S/tr.txt" || echo "failed $f"
  summary=$(grep '^TR ' "$S/tr.txt" | awk '{k=$2; if (k=="JOIN-T"||k=="JOIN-F") k=k" "$3; c[k]++} END {for (k in c) printf "%s=%d; ", k, c[k]}')
  echo "$(basename "$f"): ${summary:-NONE}"
done
