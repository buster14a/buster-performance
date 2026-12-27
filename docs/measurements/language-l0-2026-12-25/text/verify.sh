#!/bin/bash
# Untimed verification. Usage from the L0 directory with two scratch paths.
set -euo pipefail
export LC_ALL=C
input=$(realpath "$1")
out=$(realpath -m "$2")
B=$(realpath "$3")
mkdir -p "$out"
mapfile -d '' -t cpu < <(cd "$B"; BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags)
c=("${cpu[@]}" -Wall -Wextra -Werror -fno-pie -no-pie -std=gnu17 -fno-strict-aliasing -ffp-contract=off -Itext)
cmp programs/results/inputs.lock "$input/inputs.lock"
(cd "$input"; sha256sum --quiet -c inputs.lock; for f in *.sha256; do sha256sum --quiet -c "$f"; done)
clang "${c[@]}" -O3 text/{scan,plain,test}.c -o "$out/check"
clang "${c[@]}" -O1 -fsanitize=address,undefined -fno-sanitize-recover=all text/{scan,plain,test}.c -o "$out/sanitized"
export ASAN_OPTIONS=quarantine_size_mb=16:detect_leaks=1
for prog in check sanitized; do
    echo "$prog"
    "$out/$prog" "$input"/all/*.bbb
    "$out/$prog" "$input"/{1-64,65-256,257-1024,1025-up,global,cast,pointer,vector,none,bank64,bank128,bank256,native}/*.bbb "$input/edges.bbb" programs/sanity.bbb
    "$out/$prog" "$input/negative/"{1..20}.bbb "$input/negative/"{22..25}.bbb
    "$out/$prog" --two "$input/negative/21.bbb"
    "$out/$prog"
done
"$out/check" --extra
# Mutation control. Equality with a single '=' must change the stream.
sed 's/k, binary | assign, k, _mm512_set1_epi8(T_NE - T_NOT)/k, binary | assign, k, _mm512_set1_epi8(0)/' text/scan.c > "$out/changed.c"
if cmp -s text/scan.c "$out/changed.c"; then exit 1; fi
clang "${c[@]}" -O3 "$out/changed.c" text/{plain,test}.c -o "$out/mutation"
printf 'a == b\n' > "$out/probe.bbb"
if "$out/mutation" "$out/probe.bbb" > "$out/reject" 2>&1; then exit 1; fi
grep '^corpus .* mismatches 1$' "$out/reject" | sed 's/^/expected-mutation /'
