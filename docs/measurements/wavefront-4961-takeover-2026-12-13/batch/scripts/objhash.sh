#!/usr/bin/env bash
# usage: objhash.sh LIST LABEL=BINARY[,FLAG[:FLAG...]]... : compiles the musl units of LIST in one process per arm, each
#   arm in a fresh directory, and prints a combined hash of all objects (name and SHA-256 of each) per arm
set -uo pipefail
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658; M=$C/libc/musl
MF=(-c -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 "-I$M/arch/x86_64" "-I$M/arch/generic" "-I$C/musl-generated/obj/src/internal" "-I$M/src/include" "-I$M/src/internal" "-I$C/musl-generated/obj/include" "-I$M/include")
list="$1"; shift
mapfile -t FILES < "$list"
S=$(mktemp -d /dev/shm/wfoh.XXXXXX)
trap 'rm -rf "$S"' EXIT
for arm in "$@"; do
  l="${arm%%=*}"; rest="${arm#*=}"; b="${rest%%,*}"; flag=""; [ "$rest" != "$b" ] && flag="${rest#*,}"
  fa=(); [ -n "$flag" ] && IFS=: read -ra fa <<< "$flag"
  mkdir -p "$S/$l"; (cd "$S/$l" && taskset -c 2 "$b" "${fa[@]}" "${MF[@]}" "${FILES[@]}" 2> "$S/$l.err") || echo "$l: exit $?"
  n=$(ls "$S/$l"/*.o 2>/dev/null | wc -l)
  h=$(cd "$S/$l" && sha256sum *.o | sha256sum | cut -c1-16)
  echo "$l objects $n hash $h stderr $(wc -c < "$S/$l.err")"
done
