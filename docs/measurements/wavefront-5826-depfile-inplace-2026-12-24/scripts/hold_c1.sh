#!/usr/bin/env bash
set -euo pipefail
D=$HOME/buster-fast-bench/5826-agy
H=$D/head
O=$D/out
CLANG_BIN=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin
export PATH="$CLANG_BIN:$PATH"
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658

cd "$H"
echo "=== wf_gates --only build,self,musl ==="
"$O/wf_gates" --only build,self,musl --corpus "$C"

echo "=== ASan+UBSan+LSan on driver fixture & musl -MD ==="
mapfile -d '' -t zen5 < <(BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags)
clang -O1 -g "${zen5[@]}" -fno-strict-aliasing -fsanitize=address,undefined -fno-omit-frame-pointer -Wall -Wextra -Werror -Isrc tools/wavefront/wf_cc.c -o "$O/buster-wf-cc-asan"
clang -O1 -g "${zen5[@]}" -fno-strict-aliasing -fsanitize=address,undefined -fno-omit-frame-pointer -Wall -Wextra -Werror -Isrc tools/wavefront/wf_driver.c -o "$O/buster-wf-asan" -lm

ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1 \
    "$O/wf_gates" --fixture driver "$O/buster-wf-cc-asan" clang "$O/buster-wf-asan"

mapfile -t MUSL < "$O/musl.list"
MF=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
    -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic \
    -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include \
    -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include \
    -I$C/libc/musl/include)
W=/dev/shm/5826-asan
rm -rf "$W"; mkdir -p "$W"
(cd "$W" && ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1 "$O/buster-wf-cc-asan" -MD "${MF[@]}" -c "${MUSL[@]}")
(cd "$W" && ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1 "$O/buster-wf-cc-asan" -MD "${MF[@]}" -c "${MUSL[@]}")
rm -rf "$W"
echo "ASan+UBSan+LSan driver + musl -MD (new & ovw): PASS"

echo "=== Clang Static Analyzer check on wf_cc.c ==="
read -r -a cc_compile < <(sed -n 's/^buster-wf-cc compile //p' tools/wavefront/drivers.flags)
clang --analyze -Xanalyzer -analyzer-output=text "${zen5[@]}" -O2 -fno-strict-aliasing -Isrc tools/wavefront/wf_cc.c -o /dev/null
echo "Clang Static Analyzer wf_cc.c: PASS"
