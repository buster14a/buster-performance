#!/usr/bin/env bash
# usage: pair-batch.sh RAWFILE REPS SET ARM...  ARM = LABEL=BINARY or LABEL=BINARY,FLAG[:FLAG...] (flags split on :)  (SET = syn, musl, ctest or lua)
# Times whole batches (one process each), interleaved, with every binary copied fresh.
set -euo pipefail
D=$HOME/buster-fast-bench/wf-4961-claude
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658; M=$C/libc/musl
raw="$1"; reps="$2"; set_="$3"; shift 3
if [ "$set_" = musl ]; then
  FL=(-c -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 "-I$M/arch/x86_64" "-I$M/arch/generic" "-I$C/musl-generated/obj/src/internal" "-I$M/src/include" "-I$M/src/internal" "-I$C/musl-generated/obj/include" "-I$M/include")
  if [ "${MUSL_LIST:-}" != "" ]; then mapfile -t FILES < "$MUSL_LIST"; else mapfile -t FILES < "$D/musl.files"; fi
elif [ "$set_" = ctest ]; then
  FL=(-c -w)
  mapfile -t FILES < <(ls "$HOME"/buster-fast-bench/wf-c-testsuite/tests/single-exec/*.c)
elif [ "$set_" = lua ]; then
  FL=(-c -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX)
  mapfile -t FILES < <(ls "$HOME"/buster-fast-bench/wf-m1/corpora/lua-5.4.8/src/*.c | grep -v luac.c)
else
  SY=$HOME/buster-fast-bench/wf-vs-tape-agy/synth/syn_headers_200
  FL=(-c -w "-I$SY/inc")
  mapfile -t FILES < <(ls "$SY"/*.c)
fi
S=$(mktemp -d /dev/shm/wf4961pb.XXXXXX)
trap "rm -rf $S" EXIT
args=(); first=1
for arm in "$@"; do
  l="${arm%%=*}"; rest="${arm#*=}"; b="${rest%%,*}"; flag=""; [ "$rest" != "$b" ] && flag="${rest#*,}"
  cp --reflink=never "$b" "$S/$l.bin"; sync
  [ $first -eq 0 ] && args+=(":::")
  first=0
  if [ -n "$flag" ]; then IFS=: read -ra fa <<< "$flag"; args+=("$l" "$S/$l.bin" "${fa[@]}" "${FL[@]}" "${FILES[@]}"); else args+=("$l" "$S/$l.bin" "${FL[@]}" "${FILES[@]}"); fi
done
cd "$S"
cat /proc/loadavg
$D/bin/wf_bench --cpu 2 --reps "$reps" --raw "$raw" --pair -- "${args[@]}"
cat /proc/loadavg
