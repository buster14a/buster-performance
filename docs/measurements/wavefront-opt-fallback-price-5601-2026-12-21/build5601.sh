#!/usr/bin/env bash
# Builds the patched wf_opt_b1_test (buster 611c174 + finalize-only.patch) at three placements. Run under exclusive.sh.
set -euo pipefail
W="$HOME/buster-fast-bench/5601-fallback-price"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
mkdir -p "$W/bin" "$W/meta"
{ "$CLANG" --version | head -n 2; uname -a; echo "buster=611c174 + finalize-only.patch"; sha256sum "$W/finalize-only.patch"; } > "$W/meta/env.txt"
"$CLANG" -O3 -march=znver5 -fno-strict-aliasing -DNDEBUG -g -c -I"$W/tree/src" "$W/tree/tools/wavefront/wf_opt_b1_test.c" -o "$W/bin/b1.o"
readelf -SW "$W/bin/b1.o" | grep -E "\.text" > "$W/meta/text_sections.txt"
for pad in 0 512 1024; do
    cat > "$W/bin/pad_${pad}.s" <<ASM
.section .text,"ax",@progbits
.globl wf_pad_text_${pad}
wf_pad_text_${pad}:
.space ${pad}, 0xcc
.section .text.wf_hot_fe,"ax",@progbits
.space ${pad}, 0xcc
.section .text.wf_warm_fe,"ax",@progbits
.space ${pad}, 0xcc
.section .text.wf_hot_be,"ax",@progbits
.space ${pad}, 0xcc
.section .text.wf_warm_be,"ax",@progbits
.space ${pad}, 0xcc
.section .text.wf_hot_enc,"ax",@progbits
.space ${pad}, 0xcc
.section .text.wf_opt_b1,"ax",@progbits
.space ${pad}, 0xcc
.section .text.wf_opt_ssa,"ax",@progbits
.space ${pad}, 0xcc
ASM
    "$CLANG" -c "$W/bin/pad_${pad}.s" -o "$W/bin/pad_${pad}.o"
    "$CLANG" "$W/bin/pad_${pad}.o" "$W/bin/b1.o" -o "$W/bin/b1_p${pad}" -lm
done
sha256sum "$W"/bin/b1_p* > "$W/meta/bin_sha256.txt"
echo BUILD5601_OK
