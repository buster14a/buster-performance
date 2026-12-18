#!/usr/bin/env python3
"""Measure exact Clang 23.1.4 -O3 -march=znver5 nm -S & readelf -SW code sizes of .text.wf_hot_be / .text.wf_warm_be
when replacing stock WfMop packing/stores with Direct-to-x86 Template LUT (inline compact, inline fixed, out-of-line)."""
import os, shutil, sys

src_root = sys.argv[1]
out_root = sys.argv[2]

# Generate exact compile-time static const wf_direct_lut[256] matching post-#5239 wf_encode_flush
WF_FMT_RR_SD, WF_FMT_IMM32, WF_FMT_MEM_DS, WF_FMT_CTRL, WF_FMT_PUSHPOP, WF_FMT_0F_DS, WF_FMT_RARE = range(7)
WF_EF_MEM_DISP, WF_EF_SIB_OP, WF_EF_BYTE_DST, WF_EF_IMM8_ALU, WF_EF_MOV_RI, WF_EF_NO_DROP_REX, WF_EF_BYTE_SRC, WF_EF_IMUL_RI = (
    0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80
)
WF_DF_SIB, WF_DF_RARE, WF_DF_BYTE_DST, WF_DF_NO_W, WF_DF_NO_REX, WF_DF_NO_DROP, WF_DF_BYTE_SRC, WF_DF_CTRL = (
    0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80
)

lwfmt = [0]*64
op0 = [0]*64
op1 = [0]*64
ef = [0]*64

def set_op(idx, ln, fmt, b0=0, b1=0, fl=0):
    lwfmt[idx] = ln | (fmt << 4) | (0x80 if fmt >= WF_FMT_RARE else 0)
    op0[idx] = b0
    op1[idx] = b1
    ef[idx] = fl

set_op(0, 0, WF_FMT_RR_SD, 0, 0, WF_EF_NO_DROP_REX)
set_op(1, 0, WF_FMT_RR_SD, 0, 0, WF_EF_NO_DROP_REX)
set_op(2, 1, WF_FMT_CTRL, 0xC3, 0, 0)
set_op(3, 2, WF_FMT_CTRL, 0xC9, 0xC3, 0)
set_op(4, 2, WF_FMT_PUSHPOP, 0x50, 0, WF_EF_NO_DROP_REX)
set_op(5, 2, WF_FMT_PUSHPOP, 0x58, 0, WF_EF_NO_DROP_REX)
for idx, b0 in [(6,0x89),(7,0x01),(8,0x29),(9,0x21),(10,0x09),(11,0x31),(12,0x39),(13,0x85)]:
    set_op(idx, 3, WF_FMT_RR_SD, b0, 0xC0, 0)
set_op(14, 4, WF_FMT_0F_DS, 0xAF, 0xC0, 0)
for idx, b0, b1 in [(15,0xF7,0xD8),(16,0xF7,0xD0),(17,0xD3,0xE0),(18,0xD3,0xE8),(19,0xD3,0xF8)]:
    set_op(idx, 3, WF_FMT_IMM32, b0, b1, 0)
for idx, b1 in [(20,0xE0),(21,0xE8),(22,0xF8)]:
    set_op(idx, 4, WF_FMT_IMM32, 0xC1, b1, 0)
set_op(23, 7, WF_FMT_IMM32, 0xC7, 0xC0, WF_EF_MOV_RI)
for idx, b1 in [(24,0xC0),(25,0xE8),(26,0xE0),(27,0xC8),(28,0xF0),(29,0xF8)]:
    set_op(idx, 7, WF_FMT_IMM32, 0x81, b1, WF_EF_IMM8_ALU)
set_op(30, 7, WF_FMT_MEM_DS, 0x8B, 0x80, WF_EF_MEM_DISP|WF_EF_SIB_OP)
for idx, b0 in [(31,0xB6),(32,0xBE),(33,0xB7),(34,0xBF)]:
    set_op(idx, 8, WF_FMT_0F_DS, b0, 0x80, WF_EF_MEM_DISP|WF_EF_SIB_OP)
set_op(35, 7, WF_FMT_MEM_DS, 0x63, 0x80, WF_EF_MEM_DISP|WF_EF_SIB_OP)
set_op(36, 7, WF_FMT_MEM_DS, 0x89, 0x80, WF_EF_MEM_DISP|WF_EF_SIB_OP)
set_op(37, 7, WF_FMT_MEM_DS, 0x88, 0x80, WF_EF_MEM_DISP|WF_EF_SIB_OP|WF_EF_BYTE_DST)
set_op(38, 8, WF_FMT_RARE, 0x89, 0x80, WF_EF_MEM_DISP|WF_EF_SIB_OP|WF_EF_NO_DROP_REX)
set_op(39, 7, WF_FMT_MEM_DS, 0x8D, 0x80, WF_EF_MEM_DISP|WF_EF_SIB_OP)
for idx, b0 in [(40,0x8D),(41,0x8B),(42,0x89)]:
    set_op(idx, 7, WF_FMT_MEM_DS, b0, 0x05, 0)
for idx, b0 in [(43,0x03),(44,0x2B),(45,0x23),(46,0x0B),(47,0x33),(48,0x3B)]:
    set_op(idx, 7, WF_FMT_MEM_DS, b0, 0x80, WF_EF_MEM_DISP|WF_EF_SIB_OP)
set_op(49, 5, WF_FMT_RARE, 0, 0, WF_EF_NO_DROP_REX)
set_op(50, 5, WF_FMT_RARE, 0, 0, WF_EF_NO_DROP_REX)
set_op(51, 8, WF_FMT_RARE, 0, 0, WF_EF_NO_DROP_REX)
set_op(52, 6, WF_FMT_CTRL, 0x0F, 0x80, 0)
set_op(53, 5, WF_FMT_CTRL, 0xE9, 0, 0)
set_op(54, 5, WF_FMT_CTRL, 0xE8, 0, 0)
set_op(55, 3, WF_FMT_IMM32, 0xFF, 0xD0, 0)
set_op(56, 3, WF_FMT_MEM_DS, 0x63, 0xC0, 0)
set_op(57, 5, WF_FMT_RARE, 0x8D, 0x44, WF_EF_NO_DROP_REX)
set_op(58, 8, WF_FMT_RARE, 0x83, 0x80, WF_EF_SIB_OP|WF_EF_NO_DROP_REX)
set_op(59, 4, WF_FMT_0F_DS, 0xB6, 0xC0, WF_EF_BYTE_SRC)
set_op(60, 4, WF_FMT_0F_DS, 0xBE, 0xC0, WF_EF_BYTE_SRC)
set_op(61, 4, WF_FMT_0F_DS, 0xB7, 0xC0, 0)
set_op(62, 4, WF_FMT_0F_DS, 0xBF, 0xC0, 0)
set_op(63, 7, WF_FMT_IMM32, 0x69, 0xC0, WF_EF_IMM8_ALU|WF_EF_IMUL_RI)

lut_rows = []
for op in range(64):
    fmt = (lwfmt[op] >> 4) & 7
    is_rare = (lwfmt[op] & 0x80) != 0
    blen = lwfmt[op] & 0x0f
    for cls in range(4):
        df = 0
        if ef[op] & WF_EF_SIB_OP: df |= WF_DF_SIB
        if ef[op] & WF_EF_BYTE_DST: df |= WF_DF_BYTE_DST
        if ef[op] & WF_EF_BYTE_SRC: df |= WF_DF_BYTE_SRC
        if ef[op] & WF_EF_NO_DROP_REX: df |= WF_DF_NO_DROP
        if is_rare: df |= WF_DF_RARE
        ln, o0, o1, mov0 = blen, op0[op], op1[op], False
        if ef[op] & WF_EF_MEM_DISP:
            if cls == 2: o1 = 0x00; ln -= 4
            elif cls == 1: o1 = 0x40; ln -= 3
        if (ef[op] & WF_EF_IMM8_ALU) and cls in (1, 2):
            o0 += 2; ln -= 3
        if (ef[op] & WF_EF_MOV_RI) and cls == 2:
            o0 = 0x31; ln -= 4; mov0 = True
        tmpl, mrm_sh, reg_mode = 0, 16, 0
        if op in (0, 1):
            ln = 0; df |= WF_DF_NO_W | WF_DF_NO_REX
        elif is_rare:
            pass
        elif fmt == WF_FMT_RR_SD:
            tmpl = 0x40 | (o0 << 8) | (o1 << 16)
        elif fmt == WF_FMT_IMM32:
            tmpl = 0x40 | (o0 << 8) | (o1 << 16)
            if mov0: df |= WF_DF_NO_W
            reg_mode = 2 if (mov0 or (ef[op] & WF_EF_IMUL_RI)) else 0
        elif fmt == WF_FMT_MEM_DS:
            tmpl = 0x40 | (o0 << 8) | (o1 << 16); reg_mode = 1
        elif fmt == WF_FMT_0F_DS:
            tmpl = 0x40 | (0x0F << 8) | (o0 << 16) | (o1 << 24); mrm_sh = 24; reg_mode = 1
        elif fmt == WF_FMT_PUSHPOP:
            tmpl = 0x40 | (o0 << 8); ln = 2; df |= WF_DF_NO_W; mrm_sh = 8
        elif fmt == WF_FMT_CTRL:
            tmpl = o0 | (o1 << 8); df |= WF_DF_NO_W | WF_DF_NO_REX | WF_DF_NO_DROP | WF_DF_CTRL
        lut_rows.append(f"    {{ 0x{tmpl:016x}ULL, {ln}u, 0x{df:02x}u, {mrm_sh}u, {reg_mode}u, 0u }},")

lut_c = "typedef struct WfV4cLutE { uint64_t tmpl; uint8_t len, flags, mrm_sh, reg_mode; uint32_t pad; } WfV4cLutE;\n"
lut_c += "static const WfV4cLutE wf_v4c_direct_lut[256] __attribute__((aligned(64))) = {\n" + "\n".join(lut_rows) + "\n};\n"

slow_stub = r'''
BUSTER_WF_PRESERVE_COLD
static void wf_v4c_direct_slow_cold(WfEngine* eng, uint64_t mop)
{
    const uint32_t tp = eng->text_used;
    memcpy(eng->text + tp, &mop, 8u);
    eng->text_used = tp + 6u;
}
'''

variants = {
    "lut_inline_compact": lut_c + slow_stub + r'''
static inline __attribute__((always_inline)) void wf_v4c_emit_direct(WfEngine* eng, uint64_t mop)
{
    const uint32_t lo = (uint32_t)mop;
    const int32_t imm = (int32_t)(uint32_t)(mop >> 32);
    const uint32_t op = lo & 0x3fu;
    const uint32_t dst = (lo >> 8) & 15u;
    const uint32_t src = (lo >> 12) & 15u;
    const uint32_t fl = (lo >> 20) & 15u;
    const uint32_t cls = (uint32_t)((int32_t)(int8_t)imm == imm) + (uint32_t)(imm == 0 && (src & 7u) != 5u);
    const WfV4cLutE e = wf_v4c_direct_lut[(op << 2) | cls];
    if (BUSTER_UNLIKELY(fl != 0u || (e.flags & 0x02u) != 0u || ((e.flags & 0x01u) != 0u && (src & 7u) == 4u)))
    {
        wf_v4c_direct_slow_cold(eng, mop);
    }
    else
    {
        const uint32_t r_reg = (e.reg_mode == 0u) ? src : dst;
        const uint32_t r_rm = (e.reg_mode == 1u) ? src : dst;
        const uint32_t rex_w = (((lo >> 3) & 8u) & ((e.flags & 0x08u) != 0u ? 0u : 8u));
        const uint32_t rex_bits = ((e.flags & 0x10u) != 0u) ? 0u : (rex_w | ((r_reg >> 3) << 2) | (r_rm >> 3));
        const uint32_t mrm_bits = ((r_reg & 7u) << 3) | (r_rm & 7u);
        uint64_t bytes = e.tmpl | (uint64_t)rex_bits | (((uint64_t)mrm_bits | ((uint64_t)(uint32_t)imm << 8)) << e.mrm_sh);
        const uint32_t reg_b = (src << 4) | dst;
        const uint32_t keep = e.flags & ((reg_b & 0x44u) | 0x20u);
        const uint32_t drop = (uint32_t)((uint8_t)bytes == 0x40u && keep == 0u);
        bytes >>= (drop << 3);
        const uint32_t tp = eng->text_used;
        memcpy(eng->text + tp, &bytes, 8u);
        eng->text_used = tp + (uint32_t)e.len - drop;
    }
}
''',
    "lut_inline_fixed": lut_c + slow_stub + r'''
// Best-case lower bound: direct inline LUT WITHOUT #5239 compact narrowing or bare-REX omission!
static inline __attribute__((always_inline)) void wf_v4c_emit_direct(WfEngine* eng, uint64_t mop)
{
    const uint32_t lo = (uint32_t)mop;
    const uint32_t imm = (uint32_t)(mop >> 32);
    const uint32_t op = lo & 0x3fu;
    const uint32_t dst = (lo >> 8) & 15u;
    const uint32_t src = (lo >> 12) & 15u;
    const uint32_t fl = (lo >> 20) & 15u;
    const WfV4cLutE e = wf_v4c_direct_lut[op << 2];
    if (BUSTER_UNLIKELY(fl != 0u || (e.flags & 0x02u) != 0u || ((e.flags & 0x01u) != 0u && (src & 7u) == 4u)))
    {
        wf_v4c_direct_slow_cold(eng, mop);
    }
    else
    {
        const uint32_t r_reg = (e.reg_mode == 0u) ? src : dst;
        const uint32_t r_rm = (e.reg_mode == 1u) ? src : dst;
        const uint32_t rex_w = (((lo >> 3) & 8u) & ((e.flags & 0x08u) != 0u ? 0u : 8u));
        const uint32_t rex_bits = ((e.flags & 0x10u) != 0u) ? 0u : (rex_w | ((r_reg >> 3) << 2) | (r_rm >> 3));
        const uint32_t mrm_bits = ((r_reg & 7u) << 3) | (r_rm & 7u);
        const uint64_t bytes = e.tmpl | (uint64_t)rex_bits | (((uint64_t)mrm_bits | ((uint64_t)imm << 8)) << e.mrm_sh);
        const uint32_t tp = eng->text_used;
        memcpy(eng->text + tp, &bytes, 8u);
        eng->text_used = tp + (uint32_t)e.len;
    }
}
''',
    "lut_outofline_pm": lut_c + slow_stub + r'''
BUSTER_WF_HOT_BE_PM
static void wf_v4c_emit_direct_pm(WfEngine* eng, uint64_t mop)
{
    const uint32_t lo = (uint32_t)mop;
    const int32_t imm = (int32_t)(uint32_t)(mop >> 32);
    const uint32_t op = lo & 0x3fu;
    const uint32_t dst = (lo >> 8) & 15u;
    const uint32_t src = (lo >> 12) & 15u;
    const uint32_t fl = (lo >> 20) & 15u;
    const uint32_t cls = (uint32_t)((int32_t)(int8_t)imm == imm) + (uint32_t)(imm == 0 && (src & 7u) != 5u);
    const WfV4cLutE e = wf_v4c_direct_lut[(op << 2) | cls];
    if (BUSTER_UNLIKELY(fl != 0u || (e.flags & 0x02u) != 0u || ((e.flags & 0x01u) != 0u && (src & 7u) == 4u)))
    {
        wf_v4c_direct_slow_cold(eng, mop);
    }
    else
    {
        const uint32_t r_reg = (e.reg_mode == 0u) ? src : dst;
        const uint32_t r_rm = (e.reg_mode == 1u) ? src : dst;
        const uint32_t rex_w = (((lo >> 3) & 8u) & ((e.flags & 0x08u) != 0u ? 0u : 8u));
        const uint32_t rex_bits = ((e.flags & 0x10u) != 0u) ? 0u : (rex_w | ((r_reg >> 3) << 2) | (r_rm >> 3));
        const uint32_t mrm_bits = ((r_reg & 7u) << 3) | (r_rm & 7u);
        uint64_t bytes = e.tmpl | (uint64_t)rex_bits | (((uint64_t)mrm_bits | ((uint64_t)(uint32_t)imm << 8)) << e.mrm_sh);
        const uint32_t reg_b = (src << 4) | dst;
        const uint32_t keep = e.flags & ((reg_b & 0x44u) | 0x20u);
        const uint32_t drop = (uint32_t)((uint8_t)bytes == 0x40u && keep == 0u);
        bytes >>= (drop << 3);
        const uint32_t tp = eng->text_used;
        memcpy(eng->text + tp, &bytes, 8u);
        eng->text_used = tp + (uint32_t)e.len - drop;
    }
}
static inline __attribute__((always_inline)) void wf_v4c_emit_direct(WfEngine* eng, uint64_t mop)
{
    wf_v4c_emit_direct_pm(eng, mop);
}
''',
}

old_emit_block = '''static inline __attribute__((always_inline)) void wf_mop_put(WfEngine* eng, uint32_t idx, uint64_t mop)
{
    eng->mops[idx] = mop;
}

// Single 8-byte AoS MicroOp store (replaces dual 4-byte disp32 stores -> 3x smaller emitter code, 2x fewer store uops!).
static inline __attribute__((always_inline)) void wf_store_mop32(WfEngine* eng, uint32_t mc, uint32_t lo, uint32_t hi)
{
    eng->mops[mc] = (uint64_t)lo | ((uint64_t)hi << 32);
}

static inline __attribute__((always_inline)) void wf_emit_mop_fast(WfEngine* eng, uint64_t mop)
{
    const uint32_t c = eng->mop_count;
    eng->mops[c] = mop;
    eng->mop_count = c + 1u;
}

static inline __attribute__((always_inline)) void wf_maybe_flush_mops(WfEngine* eng)
{
    if (BUSTER_UNLIKELY(eng->mop_count >= BUSTER_WF_MOP_MID_FLUSH_AT))
    {
        wf_encode_flush(eng);
    }
}

static inline void wf_emit_mop(WfEngine* eng, uint64_t mop)
{
    const uint32_t c = eng->mop_count;
    eng->mops[c] = mop;
    eng->mop_count = c + 1u;
    if (BUSTER_UNLIKELY(c + 1u >= BUSTER_WF_MOP_MID_FLUSH_AT))
    {
        wf_encode_flush(eng);
    }
}'''

new_emit_block = '''static inline __attribute__((always_inline)) void wf_mop_put(WfEngine* eng, uint32_t idx, uint64_t mop)
{
    (void)idx;
    wf_v4c_emit_direct(eng, mop);
}

static inline __attribute__((always_inline)) void wf_store_mop32(WfEngine* eng, uint32_t mc, uint32_t lo, uint32_t hi)
{
    (void)mc;
    wf_v4c_emit_direct(eng, (uint64_t)lo | ((uint64_t)hi << 32));
}

static inline __attribute__((always_inline)) void wf_emit_mop_fast(WfEngine* eng, uint64_t mop)
{
    wf_v4c_emit_direct(eng, mop);
}

static inline __attribute__((always_inline)) void wf_maybe_flush_mops(WfEngine* eng)
{
    (void)eng;
}

static inline void wf_emit_mop(WfEngine* eng, uint64_t mop)
{
    wf_v4c_emit_direct(eng, mop);
}'''

old_em_raw = '''static inline __attribute__((always_inline)) void wf_em_raw(WfEngine* eng, uint32_t lo, uint32_t hi)
{
    const uint32_t c = eng->mop_count;
    eng->mops[c] = (uint64_t)lo | ((uint64_t)hi << 32);
    eng->mop_count = c + 1u;
}'''

new_em_raw = '''static inline __attribute__((always_inline)) void wf_em_raw(WfEngine* eng, uint32_t lo, uint32_t hi)
{
    wf_v4c_emit_direct(eng, (uint64_t)lo | ((uint64_t)hi << 32));
}'''

os.makedirs(out_root, exist_ok=True)
for vname, vhdr in variants.items():
    vdir = os.path.join(out_root, vname)
    if os.path.exists(vdir):
        shutil.rmtree(vdir)
    shutil.copytree(src_root, vdir)
    enc_p = os.path.join(vdir, "src/buster/compiler/c_wavefront_encode.c")
    et = open(enc_p).read()
    assert old_emit_block in et
    et = et.replace(old_emit_block, vhdr + "\n" + new_emit_block, 1)
    open(enc_p, "w").write(et)

    low_p = os.path.join(vdir, "src/buster/compiler/c_wavefront_lower.c")
    lt = open(low_p).read()
    assert old_em_raw in lt
    lt = lt.replace(old_em_raw, new_em_raw, 1)
    open(low_p, "w").write(lt)
    print("Generated L1I code-size probe:", vdir)
