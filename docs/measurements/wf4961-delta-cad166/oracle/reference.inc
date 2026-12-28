// The fast binary path needs three facts from each operand. Bits 0..2 are the promoted type, 3..5
// the class for wf_load_mop_lut. Bits 11..31 select the parts of the packed WfVal that rule out a
// comparison. Other operators always test the whole mask. The two operand lookups are independent.
#define BUSTER_WF_BIN_CHECK ((BUSTER_WF_TY_MASK & ~7u) << 8)
#define BUSTER_WF_BIN_INT(t) (BUSTER_WF_BIN_CHECK | ((t) << 3) | (((t) & 2u) == 0u ? 2u : (t)))
static const uint32_t wf_operand_class[128] __attribute__((aligned(64))) = {
    BUSTER_WF_BIN_INT(0u), BUSTER_WF_BIN_INT(1u), BUSTER_WF_BIN_INT(2u), BUSTER_WF_BIN_INT(3u),
    BUSTER_WF_BIN_INT(4u), BUSTER_WF_BIN_INT(5u), BUSTER_WF_BIN_INT(6u), BUSTER_WF_BIN_INT(7u),
    [8 ... 15] = BUSTER_WF_BIN_CHECK, // bit 3 set, no pointer depth, always slow
    // A pointer compares as an unsigned long and loads as a long. Arrays still need the slow path.
    [16 ... 127] = (BUSTER_WF_TY_ARRAY << 8) | (3u << 3) | 7u,
};
#undef BUSTER_WF_BIN_INT
static const uint32_t wf_load_mop_lut[24] __attribute__((aligned(64))) = {
    WF_MOP_MOV_RR | (2u << 6), WF_MOP_MOV_RR | (2u << 6), WF_MOP_MOV_RR | (2u << 6), WF_MOP_MOV_RR | (3u << 6),
    WF_MOP_MOV_RR | (2u << 6), WF_MOP_MOV_RR | (2u << 6), WF_MOP_MOV_RR | (2u << 6), WF_MOP_MOV_RR | (3u << 6),
    WF_MOP_LOAD_DISP8S | (2u << 6), WF_MOP_LOAD_DISP16S | (2u << 6), WF_MOP_LOAD_DISP | (2u << 6), WF_MOP_LOAD_DISP | (3u << 6),
    WF_MOP_LOAD_DISP8U | (2u << 6), WF_MOP_LOAD_DISP16U | (2u << 6), WF_MOP_LOAD_DISP | (2u << 6), WF_MOP_LOAD_DISP | (3u << 6),
    WF_MOP_MOV_RI32 | (2u << 6), WF_MOP_MOV_RI32 | (2u << 6), WF_MOP_MOV_RI32 | (2u << 6), WF_MOP_MOV_RI32 | (3u << 6),
    WF_MOP_MOV_RI32 | (2u << 6), WF_MOP_MOV_RI32 | (2u << 6), WF_MOP_MOV_RI32 | (2u << 6), WF_MOP_MOV_RI32 | (3u << 6),
};
