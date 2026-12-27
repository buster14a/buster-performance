#!/bin/bash
set -euo pipefail
variant=$1
cc=$(cat bin/clang.path)
mapfile -d '' -t cpu <bin/cpu.flags
flags=("${cpu[@]}" -std=gnu17 -Wall -Wextra -Werror -fno-strict-aliasing -ffp-contract=off -fno-pie -O3)
sha256sum control/{places.sh,count.h} text/*.[ch] text/*.sh
"$cc" "${flags[@]}" -c text/scan.c -o "bin/$variant.o"
"$cc" "${flags[@]}" -c text/measure.c -o "bin/$variant-meter.o"
"$cc" "${flags[@]}" -static text/plain.c text/test.c "bin/$variant.o" -o "bin/$variant-test"
for pad in 0 1056 2112 3168; do
    "$cc" -static "bin/pad$pad.o" "bin/$variant.o" "bin/$variant-meter.o" -o "bin/$variant$pad"
done
sha256sum "bin/$variant"{-test,0,1056,2112,3168}
bash control/places.sh "bin/$variant" t_scan resolve insert
