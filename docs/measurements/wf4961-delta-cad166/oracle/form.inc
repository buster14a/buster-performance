// Every binary operand contributes two bitsets of possible failures. A
// failure survives only if the other operand also contributes its bit and
// the operator checks it. Lower bits carry the selected load, promoted type,
// assignment width, immediate widening and a mask for the original WfVal.
#define BUSTER_WF_FORM_CHECK UINT32_C(0xffff8800)
#define BUSTER_WF_FORM_INDEX UINT32_C(0x7730)
#define BUSTER_WF_FORM_WIDTH(t) (((t) & 3u) == 3u ? 3u : 2u)
#define BUSTER_WF_FORM_PROMOTE(t) (((t) & 2u) == 0u ? 2u : (t))
// Cross conditions by bit. 0 and 1 are a width mismatch in opposite
// directions, 2 two immediates, 3 a narrow memory RHS, 4 and 5 pointers,
// 6 a narrow register assignment, 7 a narrow assignment with a live result.
#define BUSTER_WF_FORM(t, ptr, storage, op, narrow) \
    ((uint64_t)(((ptr) ? BUSTER_WF_TY_ARRAY << 8 : BUSTER_WF_FORM_CHECK) | (op) | (BUSTER_WF_FORM_WIDTH(t) << 6) | \
                (((ptr) ? 7u : BUSTER_WF_FORM_PROMOTE(t)) << 8) | (((t) & 3u) << 12) | \
                (((storage) == 2 && (t) == 2u) ? 0x4000u : 0u)) | \
     ((uint64_t)((((t) & 3u) == 3u ? 2u : 1u) | ((storage) == 2 ? 4u : 0u) | 8u | ((ptr) ? 16u : 0u) | 32u | \
                 (((t) & 2u) == 0u ? ((storage) == 1 ? 128u : 192u) : 0u)) << 32) | \
     ((uint64_t)((((t) & 3u) == 3u ? 1u : (((storage) == 2 && (t) == 2u) ? 0u : 2u)) | ((storage) == 2 ? 4u : 0u) | \
                 ((narrow) && (storage) == 1 ? 8u : 0u) | 16u | ((ptr) ? 32u : 0u) | 192u) << 40))
#define BUSTER_WF_FORM_ROW(t, ptr, mem) \
    BUSTER_WF_FORM(t, ptr, 0, WF_MOP_MOV_RR, 0), BUSTER_WF_FORM(t, ptr, 1, mem, ((t) & 2u) == 0u), \
    BUSTER_WF_FORM(t, ptr, 2, WF_MOP_MOV_RI32, 0), UINT64_MAX
#define BUSTER_WF_FORM_PTR BUSTER_WF_FORM_ROW(3u, 1, WF_MOP_LOAD_DISP)
#define BUSTER_WF_FORM_PTR_N \
    BUSTER_WF_FORM(3u, 1, 0, WF_MOP_MOV_RR, 0), BUSTER_WF_FORM(3u, 1, 1, WF_MOP_LOAD_DISP, 1), \
    BUSTER_WF_FORM(3u, 1, 2, WF_MOP_MOV_RI32, 0), UINT64_MAX
#define BUSTER_WF_FORM_GROUP BUSTER_WF_FORM_PTR_N, BUSTER_WF_FORM_PTR_N, BUSTER_WF_FORM_PTR, BUSTER_WF_FORM_PTR
static const uint64_t wf_operand_form[256] __attribute__((aligned(64))) = {
    BUSTER_WF_FORM_ROW(0u, 0, WF_MOP_LOAD_DISP8S),
    BUSTER_WF_FORM_ROW(1u, 0, WF_MOP_LOAD_DISP16S),
    BUSTER_WF_FORM_ROW(2u, 0, WF_MOP_LOAD_DISP),
    BUSTER_WF_FORM_ROW(3u, 0, WF_MOP_LOAD_DISP),
    BUSTER_WF_FORM_ROW(4u, 0, WF_MOP_LOAD_DISP8U),
    BUSTER_WF_FORM_ROW(5u, 0, WF_MOP_LOAD_DISP16U),
    BUSTER_WF_FORM_ROW(6u, 0, WF_MOP_LOAD_DISP),
    BUSTER_WF_FORM_ROW(7u, 0, WF_MOP_LOAD_DISP),
    BUSTER_WF_FORM_GROUP, BUSTER_WF_FORM_GROUP,
    BUSTER_WF_FORM_GROUP, BUSTER_WF_FORM_GROUP,
    BUSTER_WF_FORM_GROUP, BUSTER_WF_FORM_GROUP,
    BUSTER_WF_FORM_GROUP, BUSTER_WF_FORM_GROUP,
    BUSTER_WF_FORM_GROUP, BUSTER_WF_FORM_GROUP,
    BUSTER_WF_FORM_GROUP, BUSTER_WF_FORM_GROUP,
    BUSTER_WF_FORM_GROUP, BUSTER_WF_FORM_GROUP,
};
#undef BUSTER_WF_FORM_GROUP
#undef BUSTER_WF_FORM_PTR_N
#undef BUSTER_WF_FORM_PTR
#undef BUSTER_WF_FORM_ROW
#undef BUSTER_WF_FORM
#undef BUSTER_WF_FORM_PROMOTE
#undef BUSTER_WF_FORM_WIDTH
