// Raw in-range op0 and op1 tags are features even for non-value fields.
// Bit 7 distinguishes constants that require more than a signed imm32.
static uint32_t tag(const WfOptSoAFunc* s, uint32_t i)
{
    if (i >= s->inst_count) return 0;
    return s->op[i] | ((s->op[i] == WF_IR_OP_ICONST && !wf_b2_fits_i32(s->imm_u64[i])) ? 128u : 0u);
}

static uint32_t key(const WfOptSoAFunc* s, uint32_t i)
{
    return tag(s, i) | ((uint32_t)s->ty[i] << 8) | (tag(s, s->op0[i]) << 16) | (tag(s, s->op1[i]) << 24);
}
