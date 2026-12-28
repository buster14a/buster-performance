#!/bin/bash
# build.sh REPO CLANG OUT: stock buster-cc and the candidate with drivers.flags' flags, and the tools
set -u; cd "$(dirname "$0")"; REPO=$1; CLANG=$2; OUT=$3; mkdir -p "$OUT"
mapfile -d '' -t zen5 < <(cd "$REPO" && BUSTER_TOOLCHAIN=${BUSTER_TOOLCHAIN:-path} BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags 2>/dev/null)
read -r -a CF <<< "$(sed -n 's/^buster-cc compile //p' "$REPO/src/buster/app/drivers.flags" | tr '\n' ' ')"
read -r -a LF <<< "$(sed -n 's/^buster-cc link //p' "$REPO/src/buster/app/drivers.flags" | tr '\n' ' ')"
[ ${#zen5[@]} -gt 3 ] && [ ${#CF[@]} -gt 8 ] && [ ${#LF[@]} -gt 3 ] || { echo "no flags"; exit 1; }
python3 src/make_probe.py "$REPO" "$OUT/probe-tree" || exit 1
(cd "$REPO" && "$CLANG" "${zen5[@]}" "${CF[@]}" -Isrc src/buster/app/cc.c -o "$OUT/buster-cc" "${LF[@]}") & a=$!
"$CLANG" "${zen5[@]}" "${CF[@]}" -I"$OUT/probe-tree/src" "$OUT/probe-tree/src/buster/app/cc.c" -o "$OUT/probe" "${LF[@]}" & b=$!
"$CLANG" -O2 -Wall -Wextra -Werror -ffreestanding -fno-stack-protector -fno-pie -static -nostdlib "-DSTUB_REF=\"${STUB_REF:-/dev/shm/step0/ref}\"" src/stub.c -o "$OUT/stub" & c=$!
"$CLANG" -O2 -Wall -Wextra -Werror src/arms.c -o "$OUT/arms" -lpthread & d=$!
"$CLANG" -O2 -Wall -Wextra -Werror src/thp.c -o "$OUT/thp" & e=$!
s=0; for p in $a $b $c $d $e; do wait $p || s=1; done; [ $s = 0 ] && "$CLANG" --version | head -1 && cat "$REPO/REVISION" && sha256sum "$OUT"/buster-cc "$OUT"/probe "$OUT"/stub && echo "build ok"; exit $s
