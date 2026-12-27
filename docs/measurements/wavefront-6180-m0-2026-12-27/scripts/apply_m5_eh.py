#!/usr/bin/env python3
"""Throwaway M5 full-instruction .eh_frame patch for #6180 M0 pricing on 9700X.
Adds exact epilogue (ret: CFA=rsp+8, restore rbp + saved callee regs) and realigned stub/epilogue CFI rows.
NEVER committed to buster/main before owner decision.
"""
import sys

def patch_encode(path):
    with open(path, 'r') as f:
        s = f.read()

    old_measure_block = """static const uint8_t wf_eh_fde_size[6] __attribute__((section(".rodata.wf_eh"), aligned(16))) = {
    28u, 28u, 32u, 32u, 36u, 36u,
};"""
    assert old_measure_block in s, "missing wf_eh_fde_size"

    # Insert M5 helper tables & functions right after wf_eh_realign_row
    anchor = """static const uint8_t wf_eh_realign_row[BUSTER_WF_EH_REALIGN_CFI] __attribute__((section(".rodata.wf_eh"))) = {
    0x47u, 0x0fu, 0x05u, 0x76u, 0x00u, 0x06u, 0x23u, 0x10u,
};"""
    assert anchor in s, "missing wf_eh_realign_row"

    m5_helpers = anchor + """

// M0 throwaway M5 full-instruction .eh_frame epilogue tables:
// At ret (fn + size - 1, right after `leave`): DW_CFA_def_cfa rsp, 8 (0c 07 08), DW_CFA_restore rbp (c6),
// plus DW_CFA_restore for each pushed callee-saved reg in push order (rbx=3, r13=13, r14=14, r15=15, r12=12).
static const uint8_t wf_eh_m5_ret_cfi[6][16] __attribute__((section(".rodata.wf_eh"), aligned(16))) = {
    { 0x0cu, 0x07u, 0x08u, 0xc6u, 0,0,0,0,0,0,0,0,0,0,0,0 },
    { 0x0cu, 0x07u, 0x08u, 0xc6u, 0xc3u, 0,0,0,0,0,0,0,0,0,0,0 },
    { 0x0cu, 0x07u, 0x08u, 0xc6u, 0xc3u, 0xcdu, 0,0,0,0,0,0,0,0,0,0 },
    { 0x0cu, 0x07u, 0x08u, 0xc6u, 0xc3u, 0xcdu, 0xceu, 0,0,0,0,0,0,0,0,0 },
    { 0x0cu, 0x07u, 0x08u, 0xc6u, 0xc3u, 0xcdu, 0xceu, 0xcfu, 0,0,0,0,0,0,0,0 },
    { 0x0cu, 0x07u, 0x08u, 0xc6u, 0xc3u, 0xcdu, 0xceu, 0xcfu, 0xccu, 0,0,0,0,0,0,0 },
};
static const uint8_t wf_eh_m5_ret_len[6] __attribute__((section(".rodata.wf_eh"))) = {
    4u, 5u, 6u, 7u, 8u, 9u,
};

static inline uint32_t wf_eh_m5_adv_len(uint32_t delta)
{
    if (delta <= 63u) return 1u;
    if (delta <= 255u) return 2u;
    if (delta <= 65535u) return 3u;
    return 5u;
}

static inline uint32_t wf_eh_m5_put_adv(uint8_t* dst, uint32_t delta)
{
    if (delta <= 63u)
    {
        dst[0] = (uint8_t)(0x40u | delta);
        return 1u;
    }
    if (delta <= 255u)
    {
        dst[0] = 0x02u;
        dst[1] = (uint8_t)delta;
        return 2u;
    }
    if (delta <= 65535u)
    {
        dst[0] = 0x03u;
        dst[1] = (uint8_t)(delta & 0xffu);
        dst[2] = (uint8_t)((delta >> 8) & 0xffu);
        return 3u;
    }
    dst[0] = 0x04u;
    memcpy(dst + 1u, &delta, 4u);
    return 5u;
}

static inline uint32_t wf_eh_m5_ord_rec(uint32_t assigned, uint32_t size)
{
    const uint32_t prol = 5u + (assigned != 0u ? 2u * assigned : 0u);
    if (size <= prol + 1u)
    {
        return wf_eh_fde_size[assigned];
    }
    const uint32_t delta = (size - 1u) - prol;
    const uint32_t raw = 17u + (uint32_t)wf_eh_fde_cfi_len[assigned] + wf_eh_m5_adv_len(delta) + (uint32_t)wf_eh_m5_ret_len[assigned];
    return (raw + 3u) & ~3u;
}
"""
    s = s.replace(anchor, m5_helpers, 1)

    # Update wf_eh_frame_measure to use wf_eh_m5_ord_rec(assigned, size)
    old_m1 = "                total += wf_eh_fde_size[assigned];"
    assert s.count(old_m1) == 2, f"expected 2 occurrences of old_m1, got {s.count(old_m1)}"
    s = s.replace(old_m1, "                total += wf_eh_m5_ord_rec(assigned, size);")

    # Update wf_eh_mark_realigned to add full realigned M5 rows size delta over ord_rec
    old_realign = """        uint32_t value = 0u;
        memcpy(&value, syms + (entry & 0xfffffu) + 4u, sizeof(value));
        if (wf_eh_realigned(eng->text + value, assigned) != 0u)
        {
            list[fi] = entry | (1u << 23u);
            extra += (uint32_t)wf_eh_fde_realign_size[assigned] - (uint32_t)wf_eh_fde_size[assigned];
        }"""
    new_realign = """        uint32_t value = 0u;
        uint32_t size = 0u;
        memcpy(&value, syms + (entry & 0xfffffu) + 4u, sizeof(value));
        memcpy(&size, syms + (entry & 0xfffffu) + 8u, sizeof(size));
        if (wf_eh_realigned(eng->text + value, assigned) != 0u)
        {
            list[fi] = entry | (1u << 23u);
            const uint32_t ord_rec = wf_eh_m5_ord_rec(assigned, size);
            // Realigned M5 FDE: prologue + realign_row(8) + mov rbp,[rbp] restore(adv<=5 + 3) + ret(adv<=5 + 4+a) + stub_start(adv=1 + 3 + 2*a) + stub_set_rbp(adv<=2 + 7)
            const uint32_t r_rec = (17u + (uint32_t)wf_eh_fde_cfi_len[assigned] + 8u + 48u + 3u) & ~3u;
            extra += (r_rec - ord_rec);
        }"""
    assert old_realign in s, "missing old_realign"
    s = s.replace(old_realign, new_realign, 1)

    # Update wf_eh_frame_write to emit M5 epilogue row (branchless ZMM store + compact epilogue append)
    old_write = """        uint32_t rec = wf_eh_fde_size[assigned];
        if (BUSTER_UNLIKELY(realign != 0u))
        {
            rec = wf_eh_fde_realign_size[assigned];
            const uint32_t len = rec - 4u;
            memcpy(p, &len, sizeof(len));
            memcpy(p + 17u + wf_eh_fde_cfi_len[assigned], wf_eh_realign_row, sizeof(wf_eh_realign_row));
        }"""
    new_write = """        uint32_t rec = wf_eh_m5_ord_rec(assigned, size);
        if (BUSTER_LIKELY(realign == 0u))
        {
            const uint32_t prol = 5u + (assigned != 0u ? 2u * assigned : 0u);
            if (BUSTER_LIKELY(size > prol + 1u))
            {
                const uint32_t len = rec - 4u;
                memcpy(p, &len, sizeof(len));
                uint8_t* ep = p + 17u + wf_eh_fde_cfi_len[assigned];
                ep += wf_eh_m5_put_adv(ep, (size - 1u) - prol);
                memcpy(ep, wf_eh_m5_ret_cfi[assigned], wf_eh_m5_ret_len[assigned]);
            }
        }
        else
        {
            const uint32_t r_rec = (17u + (uint32_t)wf_eh_fde_cfi_len[assigned] + 8u + 48u + 3u) & ~3u;
            rec = r_rec;
            if (r_rec > 64u) memset(p + 64u, 0, r_rec - 64u);
            const uint32_t len = rec - 4u;
            memcpy(p, &len, sizeof(len));
            uint8_t* ep = p + 17u + wf_eh_fde_cfi_len[assigned];
            memcpy(ep, wf_eh_realign_row, sizeof(wf_eh_realign_row));
            ep += sizeof(wf_eh_realign_row);
            // Parse stub offset from jmp rel32 at fn + 5 + 2*assigned
            const uint32_t joff = 5u + 2u * assigned;
            int32_t rel = 0;
            memcpy(&rel, eng->text + value + joff + 1u, 4u);
            const uint32_t stub = (uint32_t)((int32_t)(joff + 5u) + rel);
            const uint32_t cur_pc = joff + 7u;
            const uint32_t after_mov_rbp = stub > 2u + 4u * assigned ? stub - 2u - 4u * assigned : cur_pc;
            if (after_mov_rbp > cur_pc && stub >= 2u && size > stub + 5u)
            {
                // 1) After `mov rbp, [rbp]`: CFA = rbp + 16
                ep += wf_eh_m5_put_adv(ep, after_mov_rbp - cur_pc);
                ep[0] = 0x0cu; ep[1] = 0x06u; ep[2] = 0x10u; ep += 3u;
                // 2) After `leave` (at `ret` = stub - 1): CFA = rsp + 8, restore rbp + saved regs
                ep += wf_eh_m5_put_adv(ep, (stub - 1u) - after_mov_rbp);
                memcpy(ep, wf_eh_m5_ret_cfi[assigned], wf_eh_m5_ret_len[assigned]);
                ep += wf_eh_m5_ret_len[assigned];
                // 3) Stub start (stub): CFA = rbp + 16, rbp & saved regs at slots again
                ep += wf_eh_m5_put_adv(ep, 1u);
                ep[0] = 0x0cu; ep[1] = 0x06u; ep[2] = 0x10u; ep[3] = 0x86u; ep[4] = 0x02u; ep += 5u;
                static const uint8_t save_ops[5][2] = { {0x83,3}, {0x8d,4}, {0x8e,5}, {0x8f,6}, {0x8c,7} };
                for (uint32_t si = 0u; si < assigned; si++) { ep[0] = save_ops[si][0]; ep[1] = save_ops[si][1]; ep += 2u; }
                // 4) Stub after `mov rbp, r11` (at size - 5): CFA = [rbp] + 16
                ep += wf_eh_m5_put_adv(ep, (size - 5u) - stub);
                memcpy(ep, wf_eh_realign_row + 1u, sizeof(wf_eh_realign_row) - 1u);
                ep += sizeof(wf_eh_realign_row) - 1u;
            }
        }"""
    assert old_write in s, "missing old_write"
    s = s.replace(old_write, new_write, 1)

    with open(path, 'w') as f:
        f.write(s)
    print(f"patched M5 .eh_frame into {path}")

if __name__ == '__main__':
    patch_encode(sys.argv[1])
