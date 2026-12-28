#!/bin/bash
# pair.sh NAME: streams, objects and B2's sanitizer self-test of base and head
set -euo pipefail
# K has inputs/ of fetch-pinned and the source trees p-NAME/base and p-NAME/head; R is this record.
: "${K:?}" "${R:?}"
A=$K/p-$1; S=src/buster/compiler/opt/x86_64/emit.c
cd $A/base
mapfile -d '' -t zen5 < <(BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags)
read -ra optc <<< "$(sed -n 's/^buster-opt compile //p' src/buster/app/drivers.flags)"
read -ra optl <<< "$(sed -n 's/^buster-opt link //p' src/buster/app/drivers.flags)"
for arm in base head; do
  dst=$A/dump-$arm; mkdir -p "$dst/$(dirname $S)"
  sed '/^static bool wf_opt_emit_func(/i #include <ke-stream.h>
       /^    out->refused = e.refused;/a\
  ke_stream(\&e, arena);
  ' $A/$arm/$S > $dst/$S
  test "$(grep -c 'ke_stream(&e, arena);' $dst/$S)" = 1
  (cd $A/$arm; clang "${zen5[@]}" "${optc[@]}" -I$dst/src -I$R/kit -Isrc src/buster/app/opt.c -o $A/stream-$arm "${optl[@]}"
   clang -std=c17 -O1 "${zen5[@]}" -gline-tables-only -fno-strict-aliasing -fsanitize=address,undefined -fno-omit-frame-pointer -Wall -Wextra -Werror -Wno-unused-function -Isrc src/tests/compiler/opt/b2.c -o $A/b2-$arm -lm)
  (cd $A/$arm; ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 $A/b2-$arm --self-test > $A/b2-$arm.log 2>&1; echo "$1 b2 $arm exit $?") || { echo "$1 b2 $arm FAILED"; tail -5 $A/b2-$arm.log; exit 1; }
done
(cd $A/base; clang -std=c17 -O2 -Isrc $R/kit/streams.c -o $A/streams)
mkdir -p "$K/inputs/raddebugger/build"
for m in '' ver; do
  args=(); [ -n "$m" ] && args=(--opt-verify)
  for arm in base head; do out=$A/out-$arm$m; "$A/streams" "$K/inputs" "$A/stream-$arm" "$out" "${args[@]}" > "$out.log" 2> "$out.err"; done
  cmp "$A/out-base$m.log" "$A/out-head$m.log"; diff -qr "$A/out-base$m" "$A/out-head$m" && echo "$1$m identical"
done
