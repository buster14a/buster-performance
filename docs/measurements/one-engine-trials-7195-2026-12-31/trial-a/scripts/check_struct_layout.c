// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Trial A5 (#7195) C struct-layout and field-offset verifier (one-off analysis tool; not committed to buster).
#define BUSTER_WF_ENABLE_TRACE 0
#include <buster/compiler/unit.c>
#if defined(BUSTER_WF_OPT_CODEGEN) && BUSTER_WF_OPT_CODEGEN
#include <buster/compiler/opt/codegen.c>
#endif
#include <stdio.h>

int main(void)
{
    printf("BUSTER_WF_OPT=%d BUSTER_WF_OPT_FIELDS_ONLY=%d\n", (int)BUSTER_WF_OPT, (int)BUSTER_WF_OPT_FIELDS_ONLY);
    printf("sizeof(WfJumpName)=%zu\n", sizeof(WfJumpName));
    printf("sizeof(WfJumpNames)=%zu\n", sizeof(WfJumpNames));
    printf("sizeof(WfJumpFacts)=%zu\n", sizeof(WfJumpFacts));
    printf("sizeof(WfEngine)=%zu\n", sizeof(WfEngine));
    printf("sizeof(WfStaticFront)=%zu\n", sizeof(WfStaticFront));
    printf("sizeof(WfFrontBelow)=%zu\n", sizeof(WfFrontBelow));
    printf("BUSTER_WF_ENGINE_HOT_BYTES=%zu\n", (size_t)BUSTER_WF_ENGINE_HOT_BYTES);
    printf("offsetof(WfJumpName,placed)=%zu\n", offsetof(WfJumpName, placed));
#if BUSTER_WF_OPT || BUSTER_WF_OPT_FIELDS_ONLY
    printf("offsetof(WfJumpName,whole)=%zu\n", offsetof(WfJumpName, whole));
    printf("offsetof(WfJumpFacts,stored)=%zu\n", offsetof(WfJumpFacts, stored));
    printf("offsetof(WfJumpFacts,repeat)=%zu\n", offsetof(WfJumpFacts, repeat));
    printf("offsetof(WfJumpFacts,repeats_known)=%zu\n", offsetof(WfJumpFacts, repeats_known));
    printf("offsetof(WfEngine,opt)=%zu\n", offsetof(WfEngine, opt));
    printf("offsetof(WfEngine,b1_refused)=%zu\n", offsetof(WfEngine, b1_refused));
    printf("offsetof(WfEngine,b1_error)=%zu\n", offsetof(WfEngine, b1_error));
#else
    printf("offsetof(WfJumpName,whole)=ABSENT\n");
    printf("offsetof(WfJumpFacts,stored)=ABSENT\n");
    printf("offsetof(WfJumpFacts,repeat)=ABSENT\n");
    printf("offsetof(WfJumpFacts,repeats_known)=ABSENT\n");
    printf("offsetof(WfEngine,opt)=ABSENT\n");
    printf("offsetof(WfEngine,b1_refused)=ABSENT\n");
    printf("offsetof(WfEngine,b1_error)=ABSENT\n");
#endif
    printf("offsetof(WfEngine,jumps)=%zu\n", offsetof(WfEngine, jumps));
    printf("offsetof(WfEngine,param_align_cap)=%zu\n", offsetof(WfEngine, param_align_cap));
    printf("offsetof(WfEngine,enum_const_pool)=%zu\n", offsetof(WfEngine, enum_const_pool));
    printf("offsetof(WfEngine,cur_fn_name_id)=%zu\n", offsetof(WfEngine, cur_fn_name_id));
    printf("offsetof(WfEngine,undo)=%zu\n", offsetof(WfEngine, undo));
    printf("offsetof(WfEngine,tu_target_mask)=%zu\n", offsetof(WfEngine, tu_target_mask));
    printf("offsetof(WfStaticFront,low)=%zu\n", offsetof(WfStaticFront, low));
    printf("offsetof(WfStaticFront,eng)=%zu\n", offsetof(WfStaticFront, eng));
    printf("offsetof(WfStaticFront,rest)=%zu\n", offsetof(WfStaticFront, rest));
    printf("offsetof(WfStaticFront,reserve)=%zu\n", offsetof(WfStaticFront, reserve));
    printf("offsetof(WfStaticFront,slab)=%zu\n", offsetof(WfStaticFront, slab));
    return 0;
}
