#!/usr/bin/env bash
set -euo pipefail
W=$HOME/buster-fast-bench/5723-opencode-deepseek
CLANG=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
cd "$W/src"
LD=(-static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info)
cat > "$W/obj/wrapper_ask.s" <<'ASM'
    .section .text.zzask,"ax",@progbits
    .globl wf_ask_entry
    .type wf_ask_entry,@function
wf_ask_entry:
    movl $0x400000, %edi
    movl $0x200000, %esi
    movl $25, %edx
    movl $28, %eax
    syscall
    jmp wf_cc_start
    .size wf_ask_entry, .-wf_ask_entry
    .section .note.GNU-stack,"",@progbits
ASM
cat > "$W/obj/wrapper_nop.s" <<'ASM'
    .section .text.zzask,"ax",@progbits
    .globl wf_ask_entry
    .type wf_ask_entry,@function
wf_ask_entry:
    movl $0x400000, %edi
    movl $0x200000, %esi
    movl $25, %edx
    movl $28, %eax
    .byte 0x66,0x90
    jmp wf_cc_start
    .size wf_ask_entry, .-wf_ask_entry
    .section .note.GNU-stack,"",@progbits
ASM
[ -f "$W/obj/wf_cc.o" ] || "$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -mllvm -enable-ipra -Isrc -c tools/wavefront/wf_cc.c -o "$W/obj/wf_cc.o"
"$CLANG" "${LD[@]}" -Wl,-e,wf_ask_entry -Wl,-z,noseparate-code -Wl,-z,max-page-size=0x200000 "$W/obj/wf_cc.o" "$W/obj/wrapper_ask.s" "$W/obj/pad_ro.s" -o "$W/bin/askA_ask"
"$CLANG" "${LD[@]}" -Wl,-e,wf_ask_entry -Wl,-z,noseparate-code -Wl,-z,max-page-size=0x200000 "$W/obj/wf_cc.o" "$W/obj/wrapper_nop.s" "$W/obj/pad_ro.s" -o "$W/bin/askA_nop"
ls -l "$W/bin/askA_ask" "$W/bin/askA_nop"
readelf -lW "$W/bin/askA_ask" | grep -E "LOAD|RELRO|STACK"
readelf -lW "$W/bin/askA_nop" | grep -E "LOAD|RELRO|STACK"
sha256sum "$W/bin"/askA_* >> "$W/res/binaries.sha256"
