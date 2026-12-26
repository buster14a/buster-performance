#!/usr/bin/env bash
# Run with the parent tree and the candidate's c_wavefront_walk_expr.c.
set -euo pipefail
c=$1/src/buster/compiler
cat <<'EOF'
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
EOF
sed -n '/^#define BUSTER_WF_TY_MASK /p; /^typedef uint64_t WfVal;/,/^#define BUSTER_WF_VAL_FAST_LOCAL /p; /)) WfVal wf_val_pack(/,/^}/p; /)) uint8_t wf_val_reg(/,/^}/p; /^static inline int32_t wf_val_disp(/,/^}/p' "$c/c_wavefront_base.h"
for name in old candidate;do
    src="$c/c_wavefront_walk_expr.c"
    if [[ $name == candidate ]];then src=$2;fi
    arg=is_arr
    if [[ $name == candidate ]];then arg=is_arrow; fi
    echo "static __attribute__((noinline)) WfVal $name(WfVal vtop, WfVal mf, bool $arg, uint8_t sv)"
    echo '{'
    awk '
      /base_reg = wf_val_reg\(vtop\)/ { on = 1 }
      on && /p \+= 2u/ { exit }
      on && !/wf_member_lookup|wf_mop_put|mc \+=/ { sub(/^                            /,"    "); print }
    ' "$src"
    echo '    (void)base_reg;'
    echo '    return vtop;'
    echo '}'
done
cat <<'EOF'
static unsigned long count;
static unsigned long wrapped;
static void check(WfVal base, WfVal member, bool arrow, uint8_t tmp)
{
    WfVal want = old(base, member, arrow, tmp);
    WfVal got = candidate(base, member, arrow, tmp);
    if (got != want) {
        printf("base %016llx member %016llx arrow %d tmp %d, want %016llx got %016llx\n",
            (unsigned long long)base, (unsigned long long)member, arrow, tmp,
            (unsigned long long)want, (unsigned long long)got);
        exit(1);
    }
    count++;
    wrapped += !arrow && (uint32_t)(got >> 32) < (uint32_t)(member >> 32);
}

int main(void)
{
    static const uint32_t offsets[] = {0, 1, 7, 127, 128, 0x7fffffffu, 0x80000000u, 0xffffff80u, 0xfffffffeu, 0xffffffffu};
    static const uint32_t types[] = {0, 1, 2, 0xffff, 0x800000, 0xffffff};
    for (unsigned low = 0; low < 256; low++)
        for (unsigned tmp = 0; tmp < 16; tmp++)
            for (unsigned i = 0; i < sizeof(offsets)/sizeof(offsets[0]); i++)
                for (unsigned j = 0; j < sizeof(offsets)/sizeof(offsets[0]); j++)
                    for (unsigned k = 0; k < sizeof(types)/sizeof(types[0]); k++) {
                        WfVal base = wf_val_pack(low, low, ~types[k], (int32_t)offsets[i]);
                        WfVal mf = wf_val_pack(0, BUSTER_WF_VAL_LVAL, types[k], (int32_t)offsets[j]);
                        check(base, mf, false, tmp);
                        check(base, mf, true, tmp);
                    }
    printf("%lu boundary cases, %lu with unsigned displacement wraparound\n", count, wrapped);
    uint64_t state = 0xe50ba49b4f8d37a1u;
    for (uint32_t type = 0; type <= BUSTER_WF_TY_MASK; type++) {
        state = state * 6364136223846793005ul + 1442695040888963407ul;
        WfVal base = state;
        WfVal mf = wf_val_pack(0, BUSTER_WF_VAL_LVAL, type, (int32_t)(uint32_t)state);
        check(base, mf, false, (state >> 26) & 15u);
        check(base, mf, true, (state >> 26) & 15u);
    }
    printf("%lu checks over all 24-bit types and both operators, %lu wraps, zero mismatches\n", count, wrapped);
    return 0;
}
EOF
