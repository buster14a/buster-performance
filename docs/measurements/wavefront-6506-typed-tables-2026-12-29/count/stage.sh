#!/bin/bash
# Count original driver instructions while the engine's own stage stack is at FILE_SCOPE.
# Pinned Clang 23 -enable-ipra driver assembly. Guard the calling convention and stage offset.
set -euo pipefail
for arm in "$@"; do
    f=$arm.s
    code=$(sed -n '/^wf_perf_switch_cold:/,/^.Lfunc_end/p' "$f")
    grep -Eq 'movl[[:space:]]+%edi, %ebx' <<<"$code"
    grep -Eq 'movl[[:space:]]+%ebx, 20\(' <<<"$code"
    grep -q '^wf_compile_memory:' "$f"
    grep -q '^wf_lower_tile:' "$f"
    ptr=$(sed -nE 's/.*movq[[:space:]]+(eng\+[0-9]+\(%rip\)).*/\1/p' <<<"$code")
    test "$(wc -l <<<"$ptr")" = 1
    test -n "$ptr"
    # Attach a non-NULL, otherwise inactive stage record and replace the counter syscall with its stage update.
    # No hardware readings or wall clocks are taken. Every call to switch and return is still a block boundary.
    sed -e "/^wf_compile_memory:/a\\\\t movq \$g_perf_stages, $ptr" \
        -e '/^wf_perf_switch_cold:/a\\t movl %edi, g_perf_stages+20(%rip)\n\t retq' \
        -e '/incq block_counts+/i\\t cmpl $5, g_perf_stages+20(%rip)\n\t jne 999f' \
        -e '/incq block_counts+/a999:' "$arm.block.s" >"fs-$arm.s"
    ln -sf "$arm.map" "fs-$arm.map"
    clang -no-pie "fs-$arm.s" record.o -lm -o "fs-$arm"
done
