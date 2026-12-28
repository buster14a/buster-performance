// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Exercise the same encoder, event translation and .eh_frame writers as the driver.
// The driver itself currently requests function alignment only.
#define BUSTER_WF_ENABLE_TRACE 0
#define BUSTER_WF_OPT 1
#define BUSTER_WF_IR_SINK 1
#define BUSTER_WF_OPT_CODEGEN 1
#include <buster/compiler/unit.c>
#include <buster/compiler/opt/codegen.c>
#include <assert.h>

static WfEngine engine;
static WfOptPhysMop ops[128];
static unsigned char text[1024], fde[1024];
static WfOptEncWork work;
static WfOptIrArena arena;

int main(void)
{
    assert(wf_opt_ir_arena_init(&arena, 2u << 20));
    assert(wf_opt_enc_work_init(&work, &arena, 128));
    const uint8_t none = BUSTER_WF_EMIT_NONE;
    WfOptEmitEh events[4] = {0};
    WfOptEncAlign aligns[3] = {0};
    uint32_t labels[3], offsets[3];
    WfOptEncReloc relocs[8];
    const uint8_t exit_op[] = { WF_MACH_JMP_REL, WF_MOP2_JMP_IND, WF_MOP2_RET, WF_MOP2_RET };
    const uint8_t sizes[] = { 5, 3, 1, 1 };
    // rex push rbp, mov rbp,rsp, test edi,edi. Three branches to the next three arms.
    ops[0] = wf_ke_mop(WF_MACH_RAW, 7, none, none, none);
    ops[0].disp = (int32_t)0x89485540u;
    ops[0].imm32 = 0xff85e5;
    for (unsigned i = 0; i != 3; ++i)
    {
        ops[1+i] = wf_ke_mop(WF_MOP2_JCC, 0, none, none, none);
        ops[1+i].cc_scale = 4+i*2;
        ops[1+i].disp = i;
        labels[i] = 6+2*i;
        aligns[i].op_idx = labels[i];
        aligns[i].align_log2 = 6;
    }
    for (unsigned i = 0; i != 4; ++i)
    {
        const unsigned k = 5+2*i;
        ops[k-1] = wf_ke_mop(WF_MACH_LEAVE, 0, none, none, none);
        ops[k] = wf_ke_mop(exit_op[i], 0, none, i == 1 ? BUSTER_WF_B2_GPR_R11 : none, none);
        events[i].kind = WF_EMIT_EH_RET;
        events[i].op_idx = k;
    }
    const WfOptEmitOut emit = { .eh_events = events, .eh_event_count = 4 };
    const WfOptEncJob job = {
        .ops = ops, .op_count = 12, .label_op = labels, .label_count = 3, .label_off = offsets,
        .aligns = aligns, .align_count = 3, .out = text, .out_cap = sizeof(text),
        .relocs = relocs, .reloc_cap = 8,
    };
    const WfOptEncResult r = wf_opt_enc_job(&job, &work);
    assert(r.status == WF_ENC_OK && r.long_branches == 1 && r.reloc_count == 1);
    assert(r.bytes == 194 && offsets[0] == 64 && offsets[1] == 128 && offsets[2] == 192);
    wf_opt_codegen_record_eh(&engine, &emit, &job, &work, r.long_branches, true, 0, r.bytes);
    assert(engine.eh_event_count == 4);
    printf("long branches %u, alignment bytes %u\n",r.long_branches,r.align_pad_bytes);
    for (unsigned i = 0; i != 4; ++i)
    {
        const WfEhEvent ev = engine.eh_events[i];
        const unsigned off = ev.text_off;
        const unsigned next = i < 3 ? offsets[i] : r.bytes;
        assert(ev.exit_size == sizes[i] && text[off-1] == 0xc9);
        assert(ev.kind == (i == 3 ? WF_EH_EV_RET_END : WF_EH_EV_RET_MID));
        assert(i == 0 ? text[off] == 0xe9 && relocs[0].offset == off+1 && relocs[0].type == BUSTER_WF_ENC_RELOC_PLT32 :
               i == 1 ? memcmp(text+off, "\x41\xff\xe3", 3) == 0 : text[off] == 0xc3);
        printf("exit %#x, length %u, end %#x, pad %u, next %#x\n",off,ev.exit_size,off+sizes[i],next-off-sizes[i],next);
    }
    const uint32_t len = wf_eh_measure_special(&engine, 0, r.bytes, 0, false, 0, 4);
    assert(len == wf_eh_write_special(&engine, 0, r.bytes, 0, false, 0, 4, sizeof(wf_eh_cie), fde));
    FILE *f = fopen("text.bin", "wb");
    assert(f && fwrite(text,1,r.bytes,f) == r.bytes && !fclose(f));
    f = fopen("frame.bin", "wb");
    assert(f && fwrite(wf_eh_cie,1,sizeof(wf_eh_cie),f) == sizeof(wf_eh_cie));
    // Fill the FDE's normally relocated PC-relative initial location so readelf displays offsets from zero.
    const int32_t origin = -(int32_t)(sizeof(wf_eh_cie)+8);
    memcpy(fde+8,&origin,4);
    assert(fwrite(fde,1,len,f) == len && !fclose(f));
    return 0;
}
