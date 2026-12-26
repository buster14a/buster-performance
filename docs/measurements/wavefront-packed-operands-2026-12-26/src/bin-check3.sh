#!/usr/bin/env bash
# Read the operation selection and the opcode tables from the two input trees.
set -euo pipefail
c=$1/src/buster/compiler
testdir=$2
cat <<'EOF'
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define BUSTER_LIKELY(x) (x)
EOF
sed -n '/^#define BUSTER_WF_TY_\(MASK\|ARRAY \|PTR_MASK\)/p; /^typedef uint64_t WfVal;/,/^#define BUSTER_WF_VAL_FAST_LOCAL /p; /^enum WfCond$/,/^};/p; /^enum WfMopOp$/,/^};/p; /^static inline uint64_t wf_mop_pack(/,/^}/p' "$c/c_wavefront_base.h"
sed -n '/^#define BUSTER_WF_BOP32(/,/^#undef BUSTER_WF_BSLOW/p; /^static const uint8_t wf_cc_lut\[/,/^};/p; /^static const uint32_t wf_load_mop_lut\[/,/^};/p' "$c/c_wavefront_lower.c"
cat <<'EOF'

typedef struct Result {
    uint64_t op[3], top;
    uint32_t count, state;
} Result;

static inline void wf_mop_put(uint64_t *ops, uint32_t i, uint64_t mop) { ops[i] = mop; }
static inline void wf_store_mop32(uint64_t *ops, uint32_t i, uint32_t low, uint32_t high)
{
    ops[i] = low | ((uint64_t)high << 32);
}
EOF
for name in old candidate;do
    src="$c/c_wavefront_walk_expr.c"
    if [[ $name == candidate ]];then
        src=$testdir/c_wavefront_walk_expr.c
        if [ -e "$testdir/c_wavefront_lower.c" ];then
            sed -n '/^#define BUSTER_WF_BIN_/p; /^#define WF_BIN_C(/p; /^static const .* wf_operand_class\[/,/^};/p; /^#undef WF_BIN_C/p; /^static const .* wf_binary_cc\[/,/^};/p' "$testdir/c_wavefront_lower.c"
        fi
    fi
    echo "static __attribute__((noinline)) void $name(Result *r, uint32_t op_packed, WfVal lv, WfVal rv, uint8_t target_reg, uint32_t d_osp)"
    cat <<'EOF'
{
    uint64_t *eng = r->op;
    uint32_t mc = 0;
    WfVal vtop = rv;
    const uint32_t lv_lo = (uint32_t)lv;
    const uint32_t rv_lo = (uint32_t)rv;
    const uint32_t lv_ty = lv_lo >> 8;
    const uint32_t rv_ty = rv_lo >> 8;
EOF
    awk '
      /const uint32_t op_idx = op_packed & 15u/ { on = 1 }
      on && /continue;/ { exit }
      on { sub(/^                        /,"    "); print }
    ' "$src"
    cat <<'EOF'
    }
    r->count = mc;
    r->state = d_osp;
    r->top = vtop;
}
EOF
done
cat <<'EOF'

static unsigned long count;
static unsigned long quick;
static void check(WfVal l, WfVal r, unsigned op, unsigned reg)
{
    Result want, got;
    old(&want, op, l, r, reg, 0x54f1fb19u);
    candidate(&got, op, l, r, reg, 0x54f1fb19u);
    if (got.count != want.count || got.count > 3 || got.state != want.state || got.top != want.top ||
        memcmp(want.op, got.op, got.count * 8) != 0) {
        printf("left %016llx right %016llx op %u reg %u: want %u mops got %u\n",
            (unsigned long long)l, (unsigned long long)r, op, reg, want.count, got.count);
        exit(1);
    }
    count++;
    quick += got.count != 0;
}

int main(void)
{
    const unsigned flags[] = {0, 0x10, 0x20, 0x50, 0x80, 0xd0};
    for (unsigned l = 0; l < 256; l++)
        for (unsigned r = 0; r < 256; r++)
            for (unsigned lf = 0; lf < sizeof(flags)/sizeof(flags[0]); lf++)
                for (unsigned rf = 0; rf < sizeof(flags)/sizeof(flags[0]); rf++)
                    for (unsigned op = 0; op < 16; op++) {
                        WfVal a = UINT64_C(0xffffffff00000000) | (l << 8) | flags[lf] | ((l + lf) & 15u);
                        WfVal b = UINT64_C(0x8000000000000000) | (r << 8) | flags[rf] | ((r + rf) & 15u);
                        check(a, b, op, (op + l) & 15u);
                    }
    printf("%lu checks over low type bytes, %lu fast paths\n", count, quick);
    uint64_t state = 0x8817c1d394ae1981u;
    for (uint32_t ty = 0; ty <= BUSTER_WF_TY_MASK; ty++) {
        state = state * 6364136223846793005ul + 1442695040888963407ul;
        WfVal a = (state & UINT64_C(0xffffffff0000008f)) | (ty << 8) | flags[ty % 6u];
        WfVal b = ((uint64_t)(uint32_t)state << 32) | 0x220u;
        check(a, b, 3u + ty % 6u, 5u);
        check(b, a, 3u + ty % 6u, 5u);
        check(a, b, 11u, 15u);
        check(b, a, 10u, 0u);
    }
    printf("%lu checks total, %lu fast paths, all 24-bit types on each side, zero mismatches\n", count, quick);
    return 0;
}
EOF
