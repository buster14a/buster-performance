// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Bake-Off B4 (#5525 Opt-10.2) shared corpus loader, unified 16B instruction record, ELF64 ET_REL writer, and driver.
#pragma once

#define _GNU_SOURCE
#include <elf.h>
#include <immintrin.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <time.h>

#include <buster/base.h>
#include <buster/compiler/c_wavefront_opt_enc_wide.h>
#include <buster/compiler/host_isa.h>
#include "wf_opt_corpus.h"

// Unified 16-byte instruction record consumed identically by all three B4 arms:
//   - op < 128: Part 1 (WFO0 lifted) & Part 2 (WFENC1) instructions (exact WfCorpusEncInsn layout, plus RAW/RAW_PATCH)
//   - op >= 128: Part 3 (WFEVEX1) vector/EVEX/opmask/disp-boundary instructions (op - 128 == WfWideEncOp)
#define B4_OP_RAW 120u       // width (1..8) raw bytes in disp (lo32) and imm (hi32)
#define B4_OP_RAW_PATCH 121u // 4-byte PC32 label delta (switch jump table entry in .text, label in imm, base_delta in disp)
#define B4_OP_WIDE_BASE 128u // 128 + WfWideEncOp (0..61)

// Extra flag bits in B4Insn.flags (above BUSTER_WF_CORPUS_ENC_F_LABEL = 0x10):
#define B4_F_MEM BUSTER_WF_CORPUS_ENC_F_MEM     // 0x01
#define B4_F_STORE BUSTER_WF_CORPUS_ENC_F_STORE // 0x02
#define B4_F_IMM BUSTER_WF_CORPUS_ENC_F_IMM     // 0x04
#define B4_F_RIP BUSTER_WF_CORPUS_ENC_F_RIP     // 0x08
#define B4_F_LABEL BUSTER_WF_CORPUS_ENC_F_LABEL // 0x10
#define B4_F_REL_ABS32 0x20u                    // disp32 relocated against .rodata (JMP_TABLE)
#define B4_F_REL_RIP_SYM 0x40u                  // RIP-relative sym reloc (for RAW or Part 1)
#define B4_F_REL_CALL 0x80u                     // CALL reloc

#define B4_REG_NONE UINT8_C(0xFF)
#define B4_OUT_SLACK 128u

typedef struct B4Insn B4Insn;
struct B4Insn
{
    uint8_t op;
    uint8_t width;    // Part 1/2: operand bytes; Part 3: WfWideEncInsn.vl_mask
    uint8_t cc_scale; // Part 1/2: cc[3:0] | scale[5:4]; Part 3: WfWideEncInsn.mode_scale
    uint8_t flags;    // Part 1/2: B4_F_*; Part 3: WfWideEncInsn.imm8
    uint8_t reg;      // Part 1/2: reg; Part 3: dst_or_reg
    uint8_t rm;       // Part 1/2: rm/base; Part 3: base_or_rm
    uint8_t index;    // index register (B4_REG_NONE if absent)
    uint8_t vvvv;     // VEX/EVEX vvvv
    int32_t disp;     // displacement, or imm for register-only/branch/raw-lo
    int32_t imm;      // imm32, label id, sym id, table id, or raw-hi
};
_Static_assert(sizeof(B4Insn) == 16u, "B4Insn must be 16 bytes");

typedef struct B4Reloc B4Reloc;
struct B4Reloc
{
    uint32_t offset;
    uint32_t sym_idx;
    uint32_t type; // R_X86_64_*
    uint32_t pad;
    int64_t addend;
};

typedef struct B4Func B4Func;
struct B4Func
{
    uint32_t sym_idx;
    uint32_t insn_first;
    uint32_t insn_count;
    uint32_t label_first;
    uint32_t label_count;
};

typedef struct B4Sym B4Sym;
struct B4Sym
{
    const char* name;
    uint32_t name_len;
    uint32_t value;
    uint32_t size;
    uint16_t shndx; // 0=UNDEF, 1=.text, 2=.rodata
    uint8_t bind;
    uint8_t type;
};

typedef struct B4Unit B4Unit;
struct B4Unit
{
    uint32_t part; // 1, 2, or 3
    uint64_t isa_mask;
    B4Insn* insns;
    uint32_t insn_count;
    uint32_t orig_mop_count; // original mop/record count for per-mop normalization
    uint32_t* label_op;      // label -> op index within its job (func or unit)
    uint32_t label_count;
    B4Func* funcs;
    uint32_t func_count;
    WfCorpusEncTable* tables;
    uint32_t table_count;
    uint32_t* table_entries;
    uint32_t entry_count;
    B4Sym* syms;
    uint32_t sym_count;
    char* str_buf;
    // Backing buffers to free on destroy
    uint8_t* raw_backing;
    char** wide_sym_names;
    uint32_t wide_sym_count;
};

typedef struct B4Job B4Job;
struct B4Job
{
    const B4Insn* insns;
    uint32_t insn_count;
    const uint32_t* label_op; // label -> op index in 0..insn_count
    uint32_t label_count;
    uint32_t* label_off;      // out: label -> byte offset from out
    uint8_t* out;
    uint32_t out_cap;
    uint32_t text_base;
    B4Reloc* relocs;
    uint32_t reloc_cap;
    const uint32_t* table_entry_first; // table_idx -> entry_first (for JMP_TABLE addend)
    uint32_t table_count;
    uint32_t rodata_sym_idx; // sym_idx encoding for .rodata section relocs (UINT32_MAX - 1)
    const uint32_t* fn_op;    // optional: op indices to resolve to byte offsets (only when writing ELF in unit mode)
    uint32_t* fn_off;
    uint32_t fn_off_count;
    uint64_t isa_mask;
    bool relax; // true = encode + rel8/rel32 relax; false = encode-only (all branches rel32)
};

#define B4_SYM_RODATA UINT32_C(0xFFFFFFFE)
#define B4_SYM_TEXT UINT32_C(0xFFFFFFFD)

typedef struct B4Result B4Result;
struct B4Result
{
    uint32_t status; // 0 = OK
    uint32_t fail_op;
    uint32_t bytes;
    uint32_t reloc_count;
    uint32_t branch_count;
    uint32_t long_branches;
    uint32_t relax_rounds;
    uint32_t lane_overflows;
};

static inline void* b4_alloc_aligned(size_t bytes)
{
    const size_t sz = (bytes + 63u) & ~(size_t)63u;
    void* p = NULL;
    if (posix_memalign(&p, 64u, sz == 0u ? 64u : sz) != 0)
    {
        p = NULL;
    }
    return p;
}

static void b4_unit_free(B4Unit* u)
{
    free(u->insns);
    free(u->label_op);
    free(u->funcs);
    free(u->tables);
    free(u->table_entries);
    free(u->syms);
    free(u->str_buf);
    free(u->raw_backing);
    if (u->wide_sym_names != NULL)
    {
        for (uint32_t i = 0u; i < u->wide_sym_count; i += 1u)
        {
            free(u->wide_sym_names[i]);
        }
        free(u->wide_sym_names);
    }
    memset(u, 0, sizeof(*u));
}

// ---------------------------------------------------------------------------
// Load Part 2 (WFENC1)
// ---------------------------------------------------------------------------

static bool b4_load_part2(const char* path, bool per_func, B4Unit* u)
{
    memset(u, 0, sizeof(*u));
    const char* why = NULL;
    WfCorpusEnc e;
    bool ok = wf_corpus_enc_load(path, &e, &why);
    if (!ok)
    {
        fprintf(stderr, "b4: failed to load Part 2 '%s': %s\n", path, why != NULL ? why : "unknown");
    }
    else
    {
        u->part = 2u;
        u->isa_mask = BUSTER_WF_ISA_MASK_ZNVER5;
        u->raw_backing = e.raw;
        u->orig_mop_count = e.hdr->insn_count;
        u->func_count = e.hdr->func_count;
        u->table_count = e.hdr->table_count;
        u->entry_count = e.hdr->entry_count;
        u->sym_count = e.hdr->sym_count;
        u->label_count = e.hdr->label_count;

        u->insns = (B4Insn*)b4_alloc_aligned(((size_t)e.hdr->insn_count + 64u) * sizeof(B4Insn));
        u->label_op = (uint32_t*)b4_alloc_aligned(((size_t)u->label_count + 64u) * sizeof(uint32_t));
        u->funcs = (B4Func*)calloc(u->func_count + 1u, sizeof(B4Func));
        u->tables = (WfCorpusEncTable*)malloc(((size_t)u->table_count + 1u) * sizeof(WfCorpusEncTable));
        u->table_entries = (uint32_t*)malloc(((size_t)u->entry_count + 1u) * sizeof(uint32_t));
        u->syms = (B4Sym*)calloc(u->sym_count + 1u, sizeof(B4Sym));
        ok = u->insns != NULL && u->label_op != NULL && u->funcs != NULL && u->tables != NULL && u->table_entries != NULL &&
             u->syms != NULL;
        if (ok)
        {
            if (u->table_count != 0u)
            {
                memcpy(u->tables, e.tables, (size_t)u->table_count * sizeof(WfCorpusEncTable));
            }
            if (u->entry_count != 0u)
            {
                memcpy(u->table_entries, e.entries, (size_t)u->entry_count * sizeof(uint32_t));
            }
            for (uint32_t i = 0u; i < u->sym_count; i += 1u)
            {
                u->syms[i] = (B4Sym){
                    .name = e.str + e.syms[i].name_off,
                    .name_len = e.syms[i].name_len,
                    .shndx = 0u,
                    .bind = e.syms[i].is_global != 0u ? STB_GLOBAL : STB_LOCAL,
                    .type = STT_NOTYPE,
                };
            }
            memset(u->label_op, 0xFF, ((size_t)u->label_count + 1u) * sizeof(uint32_t));
            // Remap per-function labels if per_func is true so each function's job has compact 0..fn_labels-1 labels.
            uint32_t* lbl_remap = per_func ? (uint32_t*)malloc(((size_t)u->label_count + 1u) * sizeof(uint32_t)) : NULL;
            if (per_func && lbl_remap == NULL)
            {
                ok = false;
            }
            else
            {
                if (lbl_remap != NULL)
                {
                    memset(lbl_remap, 0xFF, ((size_t)u->label_count + 1u) * sizeof(uint32_t));
                }
                uint32_t out_n = 0u;
                uint32_t lbl_cursor = 0u;
                const WfCorpusEncInsn* in = e.insns;
                for (uint32_t f = 0u; f < u->func_count; f += 1u)
                {
                    const uint32_t fn_in_n = e.funcs[f].insn_count;
                    const uint32_t fn_first = out_n;
                    const uint32_t fn_lbl_first = lbl_cursor;
                    for (uint32_t i = 0u; i < fn_in_n; i += 1u)
                    {
                        const WfCorpusEncInsn rec = in[i];
                        if (rec.op == WF_ENC_LABEL)
                        {
                            const uint32_t lid = (uint32_t)rec.imm;
                            if (per_func)
                            {
                                const uint32_t local_id = lbl_cursor - fn_lbl_first;
                                lbl_remap[lid] = lbl_cursor;
                                u->label_op[lbl_cursor] = out_n - fn_first;
                                lbl_cursor += 1u;
                                (void)local_id;
                            }
                            else
                            {
                                u->label_op[lid] = out_n;
                            }
                        }
                        else
                        {
                            B4Insn b;
                            memcpy(&b, &rec, sizeof(b));
                            u->insns[out_n] = b;
                            out_n += 1u;
                        }
                    }
                    u->funcs[f] = (B4Func){
                        .sym_idx = e.funcs[f].sym_idx,
                        .insn_first = fn_first,
                        .insn_count = out_n - fn_first,
                        .label_first = fn_lbl_first,
                        .label_count = lbl_cursor - fn_lbl_first,
                    };
                    u->syms[e.funcs[f].sym_idx].shndx = 1u;
                    u->syms[e.funcs[f].sym_idx].type = STT_FUNC;
                    in += fn_in_n;
                }
                u->insn_count = out_n;
                if (per_func)
                {
                    // Rewrite branch / RIP-label targets to local label indices within their function.
                    for (uint32_t f = 0u; f < u->func_count; f += 1u)
                    {
                        const uint32_t fn_first = u->funcs[f].insn_first;
                        const uint32_t fn_n = u->funcs[f].insn_count;
                        const uint32_t fn_lbl_first = u->funcs[f].label_first;
                        for (uint32_t i = 0u; i < fn_n; i += 1u)
                        {
                            B4Insn* const b = &u->insns[fn_first + i];
                            const bool is_br = b->op == WF_ENC_JMP || b->op == WF_ENC_JCC;
                            const bool is_rip_lbl = (b->flags & (B4_F_MEM | B4_F_RIP | B4_F_LABEL)) == (B4_F_MEM | B4_F_RIP | B4_F_LABEL);
                            if (is_br || is_rip_lbl)
                            {
                                b->imm = (int32_t)(lbl_remap[(uint32_t)b->imm] - fn_lbl_first);
                            }
                        }
                    }
                    // Also remap table_entries to packed global label_off indices (lbl_remap[lid]).
                    for (uint32_t i = 0u; i < u->entry_count; i += 1u)
                    {
                        u->table_entries[i] = lbl_remap[u->table_entries[i]];
                    }
                    u->label_count = lbl_cursor;
                    free(lbl_remap);
                }
                // Pad tail with zeros for safe 64-wide loads.
                memset(u->insns + u->insn_count, 0, 64u * sizeof(B4Insn));
            }
        }
    }
    return ok;
}

// ---------------------------------------------------------------------------
// Load Part 3 (WFEVEX1)
// ---------------------------------------------------------------------------

static bool b4_load_part3(const char* path, uint32_t repeat, B4Unit* u)
{
    memset(u, 0, sizeof(*u));
    uint64_t isa = 0u;
    WfWideEncInsn* winsns = NULL;
    uint32_t wcount = 0u;
    char** wsyms = NULL;
    uint32_t wscount = 0u;
    bool ok = wf_wide_enc_fixture_read(path, &isa, &winsns, &wcount, &wsyms, &wscount);
    if (!ok)
    {
        fprintf(stderr, "b4: failed to load Part 3 '%s'\n", path);
    }
    else
    {
        const uint32_t rep = repeat == 0u ? 1u : repeat;
        const uint32_t total = wcount * rep;
        u->part = 3u;
        u->isa_mask = isa;
        u->insn_count = total;
        u->orig_mop_count = total;
        u->wide_sym_names = wsyms;
        u->wide_sym_count = wscount;
        u->insns = (B4Insn*)b4_alloc_aligned(((size_t)total + 64u) * sizeof(B4Insn));
        u->funcs = (B4Func*)calloc(1u, sizeof(B4Func));
        // Symbols: [0] is the defined function symbol ("wf_wide_evex_parity_corpus"), [1..wscount-1] are external reloc syms
        u->sym_count = wscount;
        u->syms = (B4Sym*)calloc(u->sym_count + 1u, sizeof(B4Sym));
        ok = u->insns != NULL && u->funcs != NULL && u->syms != NULL;
        if (ok)
        {
            for (uint32_t r = 0u; r < rep; r += 1u)
            {
                for (uint32_t i = 0u; i < wcount; i += 1u)
                {
                    const WfWideEncInsn w = winsns[i];
                    u->insns[r * wcount + i] = (B4Insn){
                        .op = (uint8_t)(B4_OP_WIDE_BASE + w.op),
                        .width = w.vl_mask,
                        .cc_scale = w.mode_scale,
                        .flags = w.imm8,
                        .reg = w.dst_or_reg,
                        .rm = w.base_or_rm,
                        .index = w.index,
                        .vvvv = w.vvvv,
                        .disp = w.disp,
                        .imm = (int32_t)w.sym_idx,
                    };
                }
            }
            memset(u->insns + total, 0, 64u * sizeof(B4Insn));
            for (uint32_t i = 0u; i < wscount; i += 1u)
            {
                u->syms[i] = (B4Sym){
                    .name = wsyms[i],
                    .name_len = (uint32_t)strlen(wsyms[i]),
                    .shndx = i == 0u ? 1u : 0u,
                    .bind = STB_GLOBAL,
                    .type = i == 0u ? STT_FUNC : STT_NOTYPE,
                };
            }
            u->funcs[0] = (B4Func){
                .sym_idx = 0u,
                .insn_first = 0u,
                .insn_count = total,
            };
            u->func_count = 1u;
        }
        free(winsns);
    }
    return ok;
}

// ---------------------------------------------------------------------------
// Load Part 1 (WFO0) — lifts -O0 8-byte WfMop stream into exact B4Insn stream
// ---------------------------------------------------------------------------

// -O0 opcode values from c_wavefront_base.h (read-only constants; -O0 encoder stays +0 B untouched)
#define B4_O0_NOP 0u
#define B4_O0_LABEL 1u
#define B4_O0_RET 2u
#define B4_O0_LEAVE_RET 3u
#define B4_O0_PUSH_R 4u
#define B4_O0_POP_R 5u
#define B4_O0_MOV_RR 6u
#define B4_O0_ADD_RR 7u
#define B4_O0_SUB_RR 8u
#define B4_O0_AND_RR 9u
#define B4_O0_OR_RR 10u
#define B4_O0_XOR_RR 11u
#define B4_O0_CMP_RR 12u
#define B4_O0_TEST_RR 13u
#define B4_O0_IMUL_RR 14u
#define B4_O0_NEG_R 15u
#define B4_O0_NOT_R 16u
#define B4_O0_SHL_CL 17u
#define B4_O0_SHR_CL 18u
#define B4_O0_SAR_CL 19u
#define B4_O0_SHL_RI 20u
#define B4_O0_SHR_RI 21u
#define B4_O0_SAR_RI 22u
#define B4_O0_MOV_RI32 23u
#define B4_O0_ADD_RI 24u
#define B4_O0_SUB_RI 25u
#define B4_O0_AND_RI 26u
#define B4_O0_OR_RI 27u
#define B4_O0_XOR_RI 28u
#define B4_O0_CMP_RI 29u
#define B4_O0_LOAD_DISP 30u
#define B4_O0_LOAD_DISP8U 31u
#define B4_O0_LOAD_DISP8S 32u
#define B4_O0_LOAD_DISP16U 33u
#define B4_O0_LOAD_DISP16S 34u
#define B4_O0_LOAD_DISP32S 35u
#define B4_O0_STORE_DISP 36u
#define B4_O0_STORE_DISP8 37u
#define B4_O0_STORE_DISP16 38u
#define B4_O0_LEA_DISP 39u
#define B4_O0_LEA_RIP 40u
#define B4_O0_LOAD_RIP 41u
#define B4_O0_MOVUPS_STORE 42u
#define B4_O0_ADD_MEM 43u
#define B4_O0_SUB_MEM 44u
#define B4_O0_AND_MEM 45u
#define B4_O0_OR_MEM 46u
#define B4_O0_XOR_MEM 47u
#define B4_O0_CMP_MEM 48u
#define B4_O0_CDQ_IDIV 49u
#define B4_O0_XOR_DIV 50u
#define B4_O0_SETCC 51u
#define B4_O0_JCC_REL32 52u
#define B4_O0_JMP_REL32 53u
#define B4_O0_CALL_REL32 54u
#define B4_O0_CALL_REG 55u
#define B4_O0_MOVSXD_RR 56u
#define B4_O0_LEA_SIB 57u
#define B4_O0_ADD_MI8 58u
#define B4_O0_MOVZX8_RR 59u
#define B4_O0_MOVSX8_RR 60u
#define B4_O0_MOVZX16_RR 61u
#define B4_O0_MOVSX16_RR 62u
#define B4_O0_IMUL_RI 63u

static bool b4_load_part1(const char* path, B4Unit* u)
{
    memset(u, 0, sizeof(*u));
    const char* why = NULL;
    WfCorpusO0 o;
    bool ok = wf_corpus_o0_load(path, &o, &why);
    if (!ok)
    {
        fprintf(stderr, "b4: failed to load Part 1 '%s': %s\n", path, why != NULL ? why : "unknown");
    }
    else
    {
        u->part = 1u;
        u->isa_mask = BUSTER_WF_ISA_MASK_X86_64;
        u->raw_backing = o.raw;
        u->orig_mop_count = o.hdr->mop_count;
        uint32_t total_labels = 0u;
        for (uint32_t t = 0u; t < o.hdr->tile_count; t += 1u)
        {
            total_labels += o.tiles[t].label_count;
        }
        // Upper bound: each macro-mop (LEAVE_RET, CDQ_IDIV, XOR_DIV, SETCC) expands to 2 insns
        const uint32_t cap = o.hdr->mop_count * 2u + 64u;
        u->insns = (B4Insn*)b4_alloc_aligned((size_t)cap * sizeof(B4Insn));
        u->label_op = (uint32_t*)b4_alloc_aligned(((size_t)total_labels + 64u) * sizeof(uint32_t));
        u->funcs = (B4Func*)calloc(o.hdr->func_count + 1u, sizeof(B4Func));
        u->sym_count = o.hdr->sym_count;
        u->syms = (B4Sym*)calloc(u->sym_count + 1u, sizeof(B4Sym));
        ok = u->insns != NULL && u->label_op != NULL && u->funcs != NULL && u->syms != NULL;
        if (ok)
        {
            for (uint32_t i = 0u; i < u->sym_count; i += 1u)
            {
                const WfCorpusO0Sym s = o.syms[i];
                u->syms[i] = (B4Sym){
                    .name = o.str + s.name_off,
                    .name_len = s.name_len,
                    .value = s.value,
                    .size = s.size,
                    .shndx = s.shndx,
                    .bind = s.bind,
                    .type = s.type,
                };
            }
            memset(u->label_op, 0xFF, ((size_t)total_labels + 1u) * sizeof(uint32_t));
            uint32_t out_n = 0u;
            uint32_t mop_at = 0u;
            uint32_t fn_at = 0u;
            uint32_t lbl_base = 0u;
            for (uint32_t t = 0u; t < o.hdr->tile_count; t += 1u)
            {
                const WfCorpusO0Tile tile = o.tiles[t];
                for (uint32_t i = 0u; i < tile.mop_count; i += 1u)
                {
                    const uint64_t mop = o.mops[mop_at + i];
                    const uint32_t lo = (uint32_t)mop;
                    const uint32_t op = lo & 0x3Fu;
                    const uint8_t is64 = (uint8_t)(((lo >> 6) & 1u) != 0u ? 8u : 4u);
                    const uint8_t dst = (uint8_t)((lo >> 8) & 15u);
                    const uint8_t src = (uint8_t)((lo >> 12) & 15u);
                    const uint8_t aux = (uint8_t)((lo >> 16) & 15u);
                    const uint8_t fl = (uint8_t)((lo >> 20) & 0xFFu);
                    const int32_t imm = (int32_t)(uint32_t)(mop >> 32);

                    if ((fl & 0x04u) != 0u) // BUSTER_WF_MOP_FLAG_LABEL
                    {
                        const uint32_t lid = (uint32_t)imm;
                        if (lid < tile.label_count)
                        {
                            u->label_op[lbl_base + lid] = out_n;
                        }
                    }
                    else if ((fl & 0x08u) != 0u) // BUSTER_WF_MOP_FLAG_RAW
                    {
                        if ((fl & 0x02u) != 0u) // RAW | BRANCH: 4-byte PC32 jump-table entry
                        {
                            u->insns[out_n++] = (B4Insn){
                                .op = B4_OP_RAW_PATCH,
                                .width = 4u,
                                .reg = B4_REG_NONE,
                                .rm = B4_REG_NONE,
                                .index = B4_REG_NONE,
                                .vvvv = B4_REG_NONE,
                                .disp = 0,
                                .imm = (int32_t)(lbl_base + (uint32_t)imm),
                            };
                        }
                        else if ((aux & 7u) != 0u)
                        {
                            u->insns[out_n++] = (B4Insn){
                                .op = B4_OP_RAW,
                                .width = (uint8_t)(aux & 7u),
                                .reg = B4_REG_NONE,
                                .rm = B4_REG_NONE,
                                .index = B4_REG_NONE,
                                .vvvv = B4_REG_NONE,
                                .disp = imm,
                                .imm = 0,
                            };
                        }
                    }
                    else if (op == B4_O0_NOP)
                    {
                        // 0-byte NOP
                    }
                    else if (op == B4_O0_RET)
                    {
                        u->insns[out_n++] = (B4Insn){ .op = WF_ENC_RET, .reg = B4_REG_NONE, .rm = B4_REG_NONE, .index = B4_REG_NONE, .vvvv = B4_REG_NONE };
                    }
                    else if (op == B4_O0_LEAVE_RET)
                    {
                        u->insns[out_n++] = (B4Insn){ .op = WF_ENC_LEAVE, .reg = B4_REG_NONE, .rm = B4_REG_NONE, .index = B4_REG_NONE, .vvvv = B4_REG_NONE };
                        u->insns[out_n++] = (B4Insn){ .op = WF_ENC_RET, .reg = B4_REG_NONE, .rm = B4_REG_NONE, .index = B4_REG_NONE, .vvvv = B4_REG_NONE };
                    }
                    else if (op == B4_O0_PUSH_R)
                    {
                        u->insns[out_n++] = (B4Insn){ .op = WF_ENC_PUSH, .width = 8u, .reg = B4_REG_NONE, .rm = dst, .index = B4_REG_NONE, .vvvv = B4_REG_NONE };
                    }
                    else if (op == B4_O0_POP_R)
                    {
                        u->insns[out_n++] = (B4Insn){ .op = WF_ENC_POP, .width = 8u, .reg = B4_REG_NONE, .rm = dst, .index = B4_REG_NONE, .vvvv = B4_REG_NONE };
                    }
                    else if (op == B4_O0_MOV_RR)
                    {
                        u->insns[out_n++] = (B4Insn){ .op = WF_ENC_MOV, .width = is64, .flags = B4_F_STORE, .reg = src, .rm = dst, .index = B4_REG_NONE, .vvvv = B4_REG_NONE };
                    }
                    else if (op >= B4_O0_ADD_RR && op <= B4_O0_CMP_RR)
                    {
                        static const uint8_t map[6] = { WF_ENC_ADD, WF_ENC_SUB, WF_ENC_AND, WF_ENC_OR, WF_ENC_XOR, WF_ENC_CMP };
                        u->insns[out_n++] = (B4Insn){ .op = map[op - B4_O0_ADD_RR], .width = is64, .flags = B4_F_STORE, .reg = src, .rm = dst, .index = B4_REG_NONE, .vvvv = B4_REG_NONE };
                    }
                    else if (op == B4_O0_TEST_RR)
                    {
                        u->insns[out_n++] = (B4Insn){ .op = WF_ENC_TEST, .width = is64, .flags = B4_F_STORE, .reg = src, .rm = dst, .index = B4_REG_NONE, .vvvv = B4_REG_NONE };
                    }
                    else if (op == B4_O0_IMUL_RR)
                    {
                        u->insns[out_n++] = (B4Insn){ .op = WF_ENC_IMUL, .width = is64, .reg = dst, .rm = src, .index = B4_REG_NONE, .vvvv = B4_REG_NONE };
                    }
                    else if (op == B4_O0_NEG_R || op == B4_O0_NOT_R)
                    {
                        u->insns[out_n++] = (B4Insn){ .op = op == B4_O0_NEG_R ? WF_ENC_NEG : WF_ENC_NOT, .width = is64, .reg = B4_REG_NONE, .rm = dst, .index = B4_REG_NONE, .vvvv = B4_REG_NONE };
                    }
                    else if (op >= B4_O0_SHL_CL && op <= B4_O0_SAR_CL)
                    {
                        static const uint8_t map[3] = { WF_ENC_SHL, WF_ENC_SHR, WF_ENC_SAR };
                        u->insns[out_n++] = (B4Insn){ .op = map[op - B4_O0_SHL_CL], .width = is64, .reg = B4_REG_NONE, .rm = dst, .index = B4_REG_NONE, .vvvv = B4_REG_NONE };
                    }
                    else if (op >= B4_O0_SHL_RI && op <= B4_O0_SAR_RI)
                    {
                        static const uint8_t map[3] = { WF_ENC_SHL, WF_ENC_SHR, WF_ENC_SAR };
                        u->insns[out_n++] = (B4Insn){ .op = map[op - B4_O0_SHL_RI], .width = is64, .flags = B4_F_IMM, .reg = B4_REG_NONE, .rm = dst, .index = B4_REG_NONE, .vvvv = B4_REG_NONE, .imm = imm };
                    }
                    else if (op == B4_O0_MOV_RI32)
                    {
                        if (imm == 0)
                        {
                            // -O0 wf_encode_flush lowers MOV_RI32 r, 0 -> xorl %r32, %r32 (31 C0+r)
                            u->insns[out_n++] = (B4Insn){ .op = WF_ENC_XOR, .width = 4u, .flags = B4_F_STORE, .reg = dst, .rm = dst, .index = B4_REG_NONE, .vvvv = B4_REG_NONE };
                        }
                        else
                        {
                            u->insns[out_n++] = (B4Insn){ .op = WF_ENC_MOV, .width = is64, .flags = B4_F_IMM, .reg = B4_REG_NONE, .rm = dst, .index = B4_REG_NONE, .vvvv = B4_REG_NONE, .imm = imm };
                        }
                    }
                    else if (op >= B4_O0_ADD_RI && op <= B4_O0_CMP_RI)
                    {
                        static const uint8_t map[6] = { WF_ENC_ADD, WF_ENC_SUB, WF_ENC_AND, WF_ENC_OR, WF_ENC_XOR, WF_ENC_CMP };
                        u->insns[out_n++] = (B4Insn){ .op = map[op - B4_O0_ADD_RI], .width = is64, .flags = B4_F_IMM, .reg = B4_REG_NONE, .rm = dst, .index = B4_REG_NONE, .vvvv = B4_REG_NONE, .imm = imm };
                    }
                    else if (op == B4_O0_LOAD_DISP)
                    {
                        u->insns[out_n++] = (B4Insn){ .op = WF_ENC_MOV, .width = is64, .flags = B4_F_MEM, .reg = dst, .rm = src, .index = B4_REG_NONE, .vvvv = B4_REG_NONE, .disp = imm };
                    }
                    else if (op == B4_O0_LOAD_DISP8U || op == B4_O0_LOAD_DISP8S || op == B4_O0_LOAD_DISP16U || op == B4_O0_LOAD_DISP16S || op == B4_O0_LOAD_DISP32S)
                    {
                        static const uint8_t map[5] = { WF_ENC_MOVZX8, WF_ENC_MOVSX8, WF_ENC_MOVZX16, WF_ENC_MOVSX16, WF_ENC_MOVSXD };
                        const uint8_t w = op == B4_O0_LOAD_DISP32S ? 8u : is64;
                        u->insns[out_n++] = (B4Insn){ .op = map[op - B4_O0_LOAD_DISP8U], .width = w, .flags = B4_F_MEM, .reg = dst, .rm = src, .index = B4_REG_NONE, .vvvv = B4_REG_NONE, .disp = imm };
                    }
                    else if (op == B4_O0_STORE_DISP || op == B4_O0_STORE_DISP8 || op == B4_O0_STORE_DISP16)
                    {
                        // In -O0 WF_FMT_MEM_DS: dst is ModRM.reg (value to store), src is ModRM.rm (base address)!
                        const uint8_t w = op == B4_O0_STORE_DISP8 ? 1u : op == B4_O0_STORE_DISP16 ? 2u : is64;
                        u->insns[out_n++] = (B4Insn){ .op = WF_ENC_MOV, .width = w, .flags = B4_F_MEM | B4_F_STORE, .reg = dst, .rm = src, .index = B4_REG_NONE, .vvvv = B4_REG_NONE, .disp = imm };
                    }
                    else if (op == B4_O0_LEA_DISP)
                    {
                        u->insns[out_n++] = (B4Insn){ .op = WF_ENC_LEA, .width = is64, .flags = B4_F_MEM, .reg = dst, .rm = src, .index = B4_REG_NONE, .vvvv = B4_REG_NONE, .disp = imm };
                    }
                    else if (op == B4_O0_LEA_RIP)
                    {
                        if ((fl & 0x02u) != 0u) // BRANCH flag -> RIP-relative label (switch table in .text)
                        {
                            u->insns[out_n++] = (B4Insn){ .op = WF_ENC_LEA, .width = 8u, .flags = B4_F_MEM | B4_F_RIP | B4_F_LABEL, .reg = dst, .rm = B4_REG_NONE, .index = B4_REG_NONE, .vvvv = B4_REG_NONE, .disp = 0, .imm = (int32_t)(lbl_base + (uint32_t)imm) };
                        }
                        else if (aux != 0u) // .rodata + imm
                        {
                            u->insns[out_n++] = (B4Insn){ .op = WF_ENC_LEA, .width = 8u, .flags = B4_F_MEM | B4_F_RIP, .reg = dst, .rm = B4_REG_NONE, .index = B4_REG_NONE, .vvvv = B4_REG_NONE, .disp = imm, .imm = (int32_t)B4_SYM_RODATA };
                        }
                        else // sym_idx = imm
                        {
                            u->insns[out_n++] = (B4Insn){ .op = WF_ENC_LEA, .width = 8u, .flags = B4_F_MEM | B4_F_RIP, .reg = dst, .rm = B4_REG_NONE, .index = B4_REG_NONE, .vvvv = B4_REG_NONE, .disp = 0, .imm = imm };
                        }
                    }
                    else if (op == B4_O0_LOAD_RIP)
                    {
                        u->insns[out_n++] = (B4Insn){ .op = WF_ENC_MOV, .width = is64, .flags = B4_F_MEM | B4_F_RIP, .reg = dst, .rm = B4_REG_NONE, .index = B4_REG_NONE, .vvvv = B4_REG_NONE, .disp = 0, .imm = imm };
                    }
                    else if (op == B4_O0_MOVUPS_STORE)
                    {
                        // SSE2 movups %xmm_dst, disp(%gpr_src) via Part 3 wide op WF_WENC_MOVUPS_STORE
                        u->insns[out_n++] = (B4Insn){
                            .op = (uint8_t)(B4_OP_WIDE_BASE + WF_WENC_MOVUPS_STORE),
                            .width = 0u,
                            .cc_scale = wf_wenc_pack_mode_scale(WF_WENC_ADDR_BASE, 0u, false),
                            .flags = 0u,
                            .reg = dst,
                            .rm = src,
                            .index = 0u,
                            .vvvv = 0u,
                            .disp = imm,
                            .imm = 0,
                        };
                    }
                    else if (op >= B4_O0_ADD_MEM && op <= B4_O0_CMP_MEM)
                    {
                        static const uint8_t map[6] = { WF_ENC_ADD, WF_ENC_SUB, WF_ENC_AND, WF_ENC_OR, WF_ENC_XOR, WF_ENC_CMP };
                        u->insns[out_n++] = (B4Insn){ .op = map[op - B4_O0_ADD_MEM], .width = is64, .flags = B4_F_MEM, .reg = dst, .rm = src, .index = B4_REG_NONE, .vvvv = B4_REG_NONE, .disp = imm };
                    }
                    else if (op == B4_O0_CDQ_IDIV)
                    {
                        u->insns[out_n++] = (B4Insn){ .op = is64 == 8u ? WF_ENC_CQO : WF_ENC_CDQ, .reg = B4_REG_NONE, .rm = B4_REG_NONE, .index = B4_REG_NONE, .vvvv = B4_REG_NONE };
                        u->insns[out_n++] = (B4Insn){ .op = WF_ENC_IDIV, .width = is64, .reg = B4_REG_NONE, .rm = src, .index = B4_REG_NONE, .vvvv = B4_REG_NONE };
                    }
                    else if (op == B4_O0_XOR_DIV)
                    {
                        u->insns[out_n++] = (B4Insn){ .op = WF_ENC_XOR, .width = 4u, .flags = B4_F_STORE, .reg = 2u, .rm = 2u, .index = B4_REG_NONE, .vvvv = B4_REG_NONE };
                        u->insns[out_n++] = (B4Insn){ .op = WF_ENC_DIV, .width = is64, .reg = B4_REG_NONE, .rm = src, .index = B4_REG_NONE, .vvvv = B4_REG_NONE };
                    }
                    else if (op == B4_O0_SETCC)
                    {
                        // -O0 WF_MOP_SETCC emits setcc %dst8 + movzbl %dst8, %dst32!
                        u->insns[out_n++] = (B4Insn){ .op = WF_ENC_SETCC, .width = 1u, .cc_scale = aux, .reg = B4_REG_NONE, .rm = dst, .index = B4_REG_NONE, .vvvv = B4_REG_NONE };
                        u->insns[out_n++] = (B4Insn){ .op = WF_ENC_MOVZX8, .width = 4u, .reg = dst, .rm = dst, .index = B4_REG_NONE, .vvvv = B4_REG_NONE };
                    }
                    else if (op == B4_O0_JCC_REL32)
                    {
                        u->insns[out_n++] = (B4Insn){ .op = WF_ENC_JCC, .cc_scale = aux, .reg = B4_REG_NONE, .rm = B4_REG_NONE, .index = B4_REG_NONE, .vvvv = B4_REG_NONE, .imm = (int32_t)(lbl_base + (uint32_t)imm) };
                    }
                    else if (op == B4_O0_JMP_REL32)
                    {
                        u->insns[out_n++] = (B4Insn){ .op = WF_ENC_JMP, .reg = B4_REG_NONE, .rm = B4_REG_NONE, .index = B4_REG_NONE, .vvvv = B4_REG_NONE, .imm = (int32_t)(lbl_base + (uint32_t)imm) };
                    }
                    else if (op == B4_O0_CALL_REL32)
                    {
                        u->insns[out_n++] = (B4Insn){ .op = WF_ENC_CALL, .reg = B4_REG_NONE, .rm = B4_REG_NONE, .index = B4_REG_NONE, .vvvv = B4_REG_NONE, .imm = imm };
                    }
                    else if (op == B4_O0_CALL_REG)
                    {
                        u->insns[out_n++] = (B4Insn){ .op = WF_ENC_CALL_RM, .width = 8u, .reg = B4_REG_NONE, .rm = dst, .index = B4_REG_NONE, .vvvv = B4_REG_NONE };
                    }
                    else if (op == B4_O0_MOVSXD_RR)
                    {
                        u->insns[out_n++] = (B4Insn){ .op = WF_ENC_MOVSXD, .width = 8u, .reg = dst, .rm = src, .index = B4_REG_NONE, .vvvv = B4_REG_NONE };
                    }
                    else if (op == B4_O0_LEA_SIB)
                    {
                        // -O0 LEA_SIB: scale=(lo>>6)&3, dst=dst, base=src, index=aux, disp=0
                        const uint8_t scale = (uint8_t)((lo >> 6) & 3u);
                        u->insns[out_n++] = (B4Insn){ .op = WF_ENC_LEA, .width = 8u, .cc_scale = (uint8_t)(scale << 4), .flags = B4_F_MEM, .reg = dst, .rm = src, .index = aux, .vvvv = B4_REG_NONE, .disp = 0 };
                    }
                    else if (op == B4_O0_ADD_MI8)
                    {
                        const int32_t s4 = (int32_t)(aux ^ 8u) - 8;
                        u->insns[out_n++] = (B4Insn){ .op = WF_ENC_ADD, .width = is64, .flags = B4_F_MEM | B4_F_IMM, .reg = B4_REG_NONE, .rm = src, .index = B4_REG_NONE, .vvvv = B4_REG_NONE, .disp = imm, .imm = s4 };
                    }
                    else if (op == B4_O0_MOVZX8_RR || op == B4_O0_MOVSX8_RR || op == B4_O0_MOVZX16_RR || op == B4_O0_MOVSX16_RR)
                    {
                        static const uint8_t map[4] = { WF_ENC_MOVZX8, WF_ENC_MOVSX8, WF_ENC_MOVZX16, WF_ENC_MOVSX16 };
                        u->insns[out_n++] = (B4Insn){ .op = map[op - B4_O0_MOVZX8_RR], .width = is64, .reg = dst, .rm = src, .index = B4_REG_NONE, .vvvv = B4_REG_NONE };
                    }
                    else if (op == B4_O0_IMUL_RI)
                    {
                        u->insns[out_n++] = (B4Insn){ .op = WF_ENC_IMUL_IMM, .width = is64, .reg = dst, .rm = dst, .index = B4_REG_NONE, .vvvv = B4_REG_NONE, .imm = imm };
                    }
                    else
                    {
                        fprintf(stderr, "b4_load_part1: unhandled -O0 mop op=%u fl=0x%x\n", op, fl);
                        ok = false;
                    }
                }
                for (uint32_t f = 0u; f < tile.func_count; f += 1u)
                {
                    const WfCorpusO0Func fn = o.funcs[fn_at + f];
                    const uint32_t s_op = u->label_op[lbl_base + fn.start_label];
                    const uint32_t e_op = u->label_op[lbl_base + fn.end_label];
                    u->funcs[fn_at + f] = (B4Func){
                        .sym_idx = fn.sym_idx,
                        .insn_first = s_op,
                        .insn_count = e_op - s_op,
                        .label_first = lbl_base + fn.start_label,
                        .label_count = lbl_base + fn.end_label,
                    };
                }
                mop_at += tile.mop_count;
                fn_at += tile.func_count;
                lbl_base += tile.label_count;
            }
            u->insn_count = out_n;
            u->label_count = total_labels;
            u->func_count = o.hdr->func_count;
            memset(u->insns + out_n, 0, 64u * sizeof(B4Insn));
        }
    }
    return ok;
}

// ---------------------------------------------------------------------------
// Standalone ELF64 ET_REL writer (supports .text, .rodata/.data/.bss, relocs, symtab)
// ---------------------------------------------------------------------------

static bool b4_write_elf(
    const char* path, const B4Unit* u, const uint8_t* text, uint32_t text_len, const B4Reloc* relocs, uint32_t reloc_count,
    const uint32_t* fn_starts, const uint32_t* fn_sizes, const uint32_t* label_off)
{
    bool ok = false;
    const bool part1 = u->part == 1u;
    const bool has_tables = u->entry_count != 0u;
    const bool has_rodata = has_tables || part1;
    const uint32_t rodata_len = has_tables ? u->entry_count * 8u : 0u;
    const uint32_t rodata_reloc_count = u->entry_count;

    // Build .shstrtab
    static const char shstrtab[] =
        "\0.text\0.rela.text\0.rodata\0.rela.rodata\0.data\0.bss\0.symtab\0.strtab\0.shstrtab\0.note.GNU-stack\0";
    const uint32_t shstr_text = 1u;
    const uint32_t shstr_rela_text = 7u;
    const uint32_t shstr_rodata = 18u;
    const uint32_t shstr_rela_rodata = 26u;
    const uint32_t shstr_data = 39u;
    const uint32_t shstr_bss = 45u;
    const uint32_t shstr_symtab = 50u;
    const uint32_t shstr_strtab = 58u;
    const uint32_t shstr_shstrtab = 66u;
    const uint32_t shstr_note = 76u;

    // Section layout:
    //   Part 1:  1=.text, 2=.rodata, 3=.data, 4=.bss, 5=.rela.text, 6=.symtab, 7=.strtab, 8=.shstrtab, 9=.note.GNU-stack
    //   Part 2/3 (tables): 1=.text, 2=.rela.text, 3=.rodata, 4=.rela.rodata, 5=.symtab, 6=.strtab, 7=.shstrtab, 8=.note
    //   Part 2/3 (no tbl): 1=.text, 2=.rela.text, 3=.symtab, 4=.strtab, 5=.shstrtab, 6=.note
    const uint16_t sec_text = 1u;
    const uint16_t sec_rodata = part1 ? 2u : (has_tables ? 3u : 0u);
    const uint16_t sec_data = part1 ? 3u : 0u;
    const uint16_t sec_bss = part1 ? 4u : 0u;
    const uint16_t sec_rela_text = part1 ? 5u : 2u;
    const uint16_t sec_rela_rodata = has_tables ? 4u : 0u;
    const uint16_t sec_symtab = part1 ? 6u : (has_tables ? 5u : 3u);
    const uint16_t sec_strtab = (uint16_t)(sec_symtab + 1u);
    const uint16_t sec_shstrtab = (uint16_t)(sec_symtab + 2u);
    const uint16_t sec_note = (uint16_t)(sec_symtab + 3u);
    const uint16_t shnum = (uint16_t)(sec_note + 1u);

    uint32_t* const sym_map = (uint32_t*)calloc(u->sym_count + 1u, sizeof(uint32_t));
    uint32_t* const sym_val = (uint32_t*)calloc(u->sym_count + 1u, sizeof(uint32_t));
    uint32_t* const sym_sz = (uint32_t*)calloc(u->sym_count + 1u, sizeof(uint32_t));
    uint8_t* const sym_is_fn = (uint8_t*)calloc(u->sym_count + 1u, 1u);
    if (sym_map != NULL && sym_val != NULL && sym_sz != NULL && sym_is_fn != NULL)
    {
        for (uint32_t f = 0u; f < u->func_count; f += 1u)
        {
            const uint32_t si = u->funcs[f].sym_idx;
            if (si < u->sym_count)
            {
                sym_val[si] = fn_starts[f];
                sym_sz[si] = fn_sizes[f];
                sym_is_fn[si] = 1u;
            }
        }
        const uint32_t sec_sym_text = 1u;
        const uint32_t sec_sym_rodata = has_rodata ? 2u : 0u;
        const uint32_t base_syms = part1 ? 5u : (has_tables ? 3u : 2u);
        uint32_t max_elf_syms = base_syms + u->sym_count + 4u;
        Elf64_Sym* const esyms = (Elf64_Sym*)calloc(max_elf_syms, sizeof(Elf64_Sym));
        WfCorpusVec strtab = { 0 };
        (void)wf_corpus_vec_add(&strtab, 1u, 1u); // leading '\0'

        if (esyms != NULL && !strtab.failed)
        {
            uint32_t es_n = 1u;
            esyms[es_n++] = (Elf64_Sym){ .st_info = ELF64_ST_INFO(STB_LOCAL, STT_SECTION), .st_shndx = sec_text };
            if (has_rodata)
            {
                esyms[es_n++] = (Elf64_Sym){ .st_info = ELF64_ST_INFO(STB_LOCAL, STT_SECTION), .st_shndx = sec_rodata };
            }
            if (part1)
            {
                esyms[es_n++] = (Elf64_Sym){ .st_info = ELF64_ST_INFO(STB_LOCAL, STT_SECTION), .st_shndx = sec_data };
                esyms[es_n++] = (Elf64_Sym){ .st_info = ELF64_ST_INFO(STB_LOCAL, STT_SECTION), .st_shndx = sec_bss };
            }
            for (uint32_t pass = 0u; pass < 2u; pass += 1u)
            {
                const uint8_t want_bind = pass == 0u ? STB_LOCAL : STB_GLOBAL;
                for (uint32_t i = 0u; i < u->sym_count; i += 1u)
                {
                    if (part1 && i == 0u)
                    {
                        continue;
                    }
                    const B4Sym s = u->syms[i];
                    const bool is_local = s.bind == STB_LOCAL;
                    if ((pass == 0u && !is_local) || (pass == 1u && is_local))
                    {
                        continue;
                    }
                    uint16_t shndx = SHN_UNDEF;
                    uint64_t val = 0u;
                    uint64_t sz = 0u;
                    uint8_t stype = s.type;
                    if (sym_is_fn[i] != 0u)
                    {
                        shndx = sec_text;
                        val = sym_val[i];
                        sz = sym_sz[i];
                        stype = STT_FUNC;
                    }
                    else if (part1 && s.shndx >= 2u && s.shndx <= 4u)
                    {
                        shndx = s.shndx; // exact match: 2=.rodata, 3=.data, 4=.bss
                        val = s.value;
                        sz = s.size;
                    }
                    uint32_t name_off = 0u;
                    if (s.name_len != 0u)
                    {
                        name_off = strtab.count;
                        char* const dst = (char*)wf_corpus_vec_add(&strtab, s.name_len + 1u, 1u);
                        if (dst != NULL)
                        {
                            memcpy(dst, s.name, s.name_len);
                            dst[s.name_len] = '\0';
                        }
                    }
                    sym_map[i] = es_n;
                    esyms[es_n++] = (Elf64_Sym){
                        .st_name = name_off,
                        .st_info = ELF64_ST_INFO(want_bind, stype),
                        .st_other = STV_DEFAULT,
                        .st_shndx = shndx,
                        .st_value = val,
                        .st_size = sz,
                    };
                }
            }
            uint32_t first_global = es_n;
            for (uint32_t i = 1u; i < es_n; i += 1u)
            {
                if (ELF64_ST_BIND(esyms[i].st_info) != STB_LOCAL)
                {
                    first_global = i;
                    break;
                }
            }

            Elf64_Rela* const trel = (Elf64_Rela*)calloc((size_t)reloc_count + 1u, sizeof(Elf64_Rela));
            Elf64_Rela* const rrel = has_tables ? (Elf64_Rela*)calloc((size_t)rodata_reloc_count + 1u, sizeof(Elf64_Rela)) : NULL;
            uint8_t* const rodata = has_tables ? (uint8_t*)calloc((size_t)rodata_len + 1u, 1u) : NULL;

            if (trel != NULL && (!has_tables || (rrel != NULL && rodata != NULL)) && !strtab.failed)
            {
                for (uint32_t i = 0u; i < reloc_count; i += 1u)
                {
                    const B4Reloc r = relocs[i];
                    uint32_t esym = 0u;
                    if (r.sym_idx == B4_SYM_RODATA)
                    {
                        esym = sec_sym_rodata;
                    }
                    else if (r.sym_idx == B4_SYM_TEXT)
                    {
                        esym = sec_sym_text;
                    }
                    else if (r.sym_idx < u->sym_count)
                    {
                        esym = sym_map[r.sym_idx];
                    }
                    trel[i] = (Elf64_Rela){
                        .r_offset = r.offset,
                        .r_info = ELF64_R_INFO(esym, r.type),
                        .r_addend = r.addend,
                    };
                }
                for (uint32_t i = 0u; i < rodata_reloc_count; i += 1u)
                {
                    rrel[i] = (Elf64_Rela){
                        .r_offset = (uint64_t)i * 8u,
                        .r_info = ELF64_R_INFO(sec_sym_text, R_X86_64_64),
                        .r_addend = (int64_t)label_off[u->table_entries[i]],
                    };
                }

                // Layout file sections
                uint64_t off = sizeof(Elf64_Ehdr);
                const uint64_t off_text = (off + 15u) & ~UINT64_C(15);
                off = off_text + text_len;
                const uint64_t off_rela_text = (off + 7u) & ~UINT64_C(7);
                off = off_rela_text + (uint64_t)reloc_count * sizeof(Elf64_Rela);
                uint64_t off_rodata = off;
                uint64_t off_rela_rodata = off;
                if (has_tables)
                {
                    off_rodata = (off + 7u) & ~UINT64_C(7);
                    off = off_rodata + rodata_len;
                    off_rela_rodata = (off + 7u) & ~UINT64_C(7);
                    off = off_rela_rodata + (uint64_t)rodata_reloc_count * sizeof(Elf64_Rela);
                }
                const uint64_t off_symtab = (off + 7u) & ~UINT64_C(7);
                off = off_symtab + (uint64_t)es_n * sizeof(Elf64_Sym);
                const uint64_t off_strtab = off;
                off = off_strtab + strtab.count;
                const uint64_t off_shstrtab = off;
                off = off_shstrtab + sizeof(shstrtab);
                const uint64_t off_shdrs = (off + 7u) & ~UINT64_C(7);
                const uint64_t total_size = off_shdrs + (uint64_t)shnum * sizeof(Elf64_Shdr);

                uint8_t* const img = (uint8_t*)calloc(1u, (size_t)total_size);
                if (img != NULL)
                {
                    Elf64_Ehdr* const eh = (Elf64_Ehdr*)(void*)img;
                    memcpy(eh->e_ident, ELFMAG, SELFMAG);
                    eh->e_ident[EI_CLASS] = ELFCLASS64;
                    eh->e_ident[EI_DATA] = ELFDATA2LSB;
                    eh->e_ident[EI_VERSION] = EV_CURRENT;
                    eh->e_type = ET_REL;
                    eh->e_machine = EM_X86_64;
                    eh->e_version = EV_CURRENT;
                    eh->e_shoff = off_shdrs;
                    eh->e_ehsize = sizeof(Elf64_Ehdr);
                    eh->e_shentsize = sizeof(Elf64_Shdr);
                    eh->e_shnum = shnum;
                    eh->e_shstrndx = sec_shstrtab;

                    if (text_len != 0u)
                    {
                        memcpy(img + off_text, text, text_len);
                    }
                    if (reloc_count != 0u)
                    {
                        memcpy(img + off_rela_text, trel, (size_t)reloc_count * sizeof(Elf64_Rela));
                    }
                    if (has_tables)
                    {
                        memcpy(img + off_rodata, rodata, rodata_len);
                        memcpy(img + off_rela_rodata, rrel, (size_t)rodata_reloc_count * sizeof(Elf64_Rela));
                    }
                    memcpy(img + off_symtab, esyms, (size_t)es_n * sizeof(Elf64_Sym));
                    memcpy(img + off_strtab, strtab.data, strtab.count);
                    memcpy(img + off_shstrtab, shstrtab, sizeof(shstrtab));

                    Elf64_Shdr* const sh = (Elf64_Shdr*)(void*)(img + off_shdrs);
                    sh[sec_text] = (Elf64_Shdr){ .sh_name = shstr_text, .sh_type = SHT_PROGBITS, .sh_flags = SHF_ALLOC | SHF_EXECINSTR, .sh_offset = off_text, .sh_size = text_len, .sh_addralign = 16u };
                    sh[sec_rela_text] = (Elf64_Shdr){ .sh_name = shstr_rela_text, .sh_type = SHT_RELA, .sh_flags = SHF_INFO_LINK, .sh_offset = off_rela_text, .sh_size = (uint64_t)reloc_count * sizeof(Elf64_Rela), .sh_link = sec_symtab, .sh_info = sec_text, .sh_addralign = 8u, .sh_entsize = sizeof(Elf64_Rela) };
                    if (has_rodata)
                    {
                        sh[sec_rodata] = (Elf64_Shdr){ .sh_name = shstr_rodata, .sh_type = SHT_PROGBITS, .sh_flags = SHF_ALLOC, .sh_offset = off_rodata, .sh_size = rodata_len, .sh_addralign = 8u };
                    }
                    if (has_tables)
                    {
                        sh[sec_rela_rodata] = (Elf64_Shdr){ .sh_name = shstr_rela_rodata, .sh_type = SHT_RELA, .sh_flags = SHF_INFO_LINK, .sh_offset = off_rela_rodata, .sh_size = (uint64_t)rodata_reloc_count * sizeof(Elf64_Rela), .sh_link = sec_symtab, .sh_info = sec_rodata, .sh_addralign = 8u, .sh_entsize = sizeof(Elf64_Rela) };
                    }
                    if (part1)
                    {
                        sh[sec_data] = (Elf64_Shdr){ .sh_name = shstr_data, .sh_type = SHT_PROGBITS, .sh_flags = SHF_ALLOC | SHF_WRITE, .sh_offset = off_rodata, .sh_size = 0u, .sh_addralign = 8u };
                        sh[sec_bss] = (Elf64_Shdr){ .sh_name = shstr_bss, .sh_type = SHT_NOBITS, .sh_flags = SHF_ALLOC | SHF_WRITE, .sh_offset = off_rodata, .sh_size = 0u, .sh_addralign = 8u };
                    }
                    sh[sec_symtab] = (Elf64_Shdr){ .sh_name = shstr_symtab, .sh_type = SHT_SYMTAB, .sh_offset = off_symtab, .sh_size = (uint64_t)es_n * sizeof(Elf64_Sym), .sh_link = sec_strtab, .sh_info = first_global, .sh_addralign = 8u, .sh_entsize = sizeof(Elf64_Sym) };
                    sh[sec_strtab] = (Elf64_Shdr){ .sh_name = shstr_strtab, .sh_type = SHT_STRTAB, .sh_offset = off_strtab, .sh_size = strtab.count, .sh_addralign = 1u };
                    sh[sec_shstrtab] = (Elf64_Shdr){ .sh_name = shstr_shstrtab, .sh_type = SHT_STRTAB, .sh_offset = off_shstrtab, .sh_size = sizeof(shstrtab), .sh_addralign = 1u };
                    sh[sec_note] = (Elf64_Shdr){ .sh_name = shstr_note, .sh_type = SHT_PROGBITS, .sh_offset = off_shdrs, .sh_size = 0u, .sh_addralign = 1u };

                    FILE* const fp = fopen(path, "wb");
                    if (fp != NULL)
                    {
                        ok = fwrite(img, 1u, (size_t)total_size, fp) == (size_t)total_size;
                        ok = fclose(fp) == 0 && ok;
                    }
                    free(img);
                }
            }
            free(trel);
            free(rrel);
            free(rodata);
        }
        free(esyms);
        free(strtab.data);
    }
    free(sym_map);
    free(sym_val);
    free(sym_sz);
    free(sym_is_fn);
    return ok;
}

// Part 1 ELF writer that transplants OUR encoded .text, OUR .rela.text, and OUR function st_value/st_size
// onto a reference ELF's .rodata/.data/.bss/.rela.data/.symtab/.strtab (omitting .eh_frame), used ONLY during
// --out verification (never timed).
static bool b4_write_elf_transplant(
    const char* path, const char* ref_path, const B4Unit* u, const uint8_t* text, uint32_t text_len,
    const B4Reloc* relocs, uint32_t reloc_count, const uint32_t* fn_starts, const uint32_t* fn_sizes)
{
    bool ok = false;
    FILE* const rfp = fopen(ref_path, "rb");
    if (rfp != NULL)
    {
        fseek(rfp, 0, SEEK_END);
        const long rsz_l = ftell(rfp);
        rewind(rfp);
        uint8_t* const ref = rsz_l > (long)sizeof(Elf64_Ehdr) ? (uint8_t*)malloc((size_t)rsz_l) : NULL;
        const bool rread = ref != NULL && fread(ref, 1u, (size_t)rsz_l, rfp) == (size_t)rsz_l;
        fclose(rfp);

        if (rread)
        {
            const Elf64_Ehdr* const reh = (const Elf64_Ehdr*)(const void*)ref;
            const Elf64_Shdr* const rsh = (const Elf64_Shdr*)(const void*)(ref + reh->e_shoff);
            const char* const rshstr = (const char*)(ref + rsh[reh->e_shstrndx].sh_offset);

            uint16_t sec_text = 0u;
            uint16_t sec_rela_text = 0u;
            uint16_t sec_symtab = 0u;
            uint16_t sec_strtab = 0u;
            uint16_t keep_shnum = reh->e_shnum;
            for (uint16_t s = 1u; s < reh->e_shnum; s += 1u)
            {
                const char* const nm = rshstr + rsh[s].sh_name;
                if (strcmp(nm, ".text") == 0)
                {
                    sec_text = s;
                }
                else if (strcmp(nm, ".rela.text") == 0)
                {
                    sec_rela_text = s;
                }
                else if (strcmp(nm, ".symtab") == 0)
                {
                    sec_symtab = s;
                }
                else if (strcmp(nm, ".strtab") == 0)
                {
                    sec_strtab = s;
                }
                else if (strcmp(nm, ".eh_frame") == 0 && s < keep_shnum)
                {
                    keep_shnum = s;
                }
            }

            if (sec_text != 0u && sec_rela_text != 0u && sec_symtab != 0u && sec_strtab != 0u)
            {
                const uint32_t rsym_count = (uint32_t)(rsh[sec_symtab].sh_size / sizeof(Elf64_Sym));
                const char* const rstr = (const char*)(ref + rsh[sec_strtab].sh_offset);
                Elf64_Sym* const esyms = (Elf64_Sym*)malloc((size_t)rsym_count * sizeof(Elf64_Sym));
                uint32_t* const sym_map = (uint32_t*)calloc(u->sym_count + 1u, sizeof(uint32_t));
                Elf64_Rela* const trel = (Elf64_Rela*)calloc((size_t)reloc_count + 1u, sizeof(Elf64_Rela));
                if (esyms != NULL && sym_map != NULL && trel != NULL)
                {
                    memcpy(esyms, ref + rsh[sec_symtab].sh_offset, (size_t)rsym_count * sizeof(Elf64_Sym));
                    uint32_t sec_sym_text = 1u;
                    uint32_t sec_sym_rodata = 2u;
                    for (uint32_t j = 1u; j < rsym_count; j += 1u)
                    {
                        if (ELF64_ST_TYPE(esyms[j].st_info) == STT_SECTION)
                        {
                            const char* const snm = rshstr + rsh[esyms[j].st_shndx].sh_name;
                            if (strcmp(snm, ".text") == 0)
                            {
                                sec_sym_text = j;
                            }
                            else if (strcmp(snm, ".rodata") == 0)
                            {
                                sec_sym_rodata = j;
                            }
                        }
                    }
                    // Map u->syms[i] -> ref symtab index by exact (name, bind, shndx) then fallback name.
                    uint8_t* const claimed = (uint8_t*)calloc(rsym_count, 1u);
                    if (claimed != NULL)
                    {
                        for (uint32_t i = 1u; i < u->sym_count; i += 1u)
                        {
                            const B4Sym s = u->syms[i];
                            uint32_t found = 0u;
                            for (uint32_t pass = 0u; pass < 2u && found == 0u; pass += 1u)
                            {
                                for (uint32_t j = 1u; j < rsym_count; j += 1u)
                                {
                                    if (claimed[j] != 0u || ELF64_ST_TYPE(esyms[j].st_info) == STT_SECTION)
                                    {
                                        continue;
                                    }
                                    const char* const rnm = rstr + esyms[j].st_name;
                                    if (strlen(rnm) == s.name_len && memcmp(rnm, s.name, s.name_len) == 0)
                                    {
                                        if (pass == 1u || ELF64_ST_BIND(esyms[j].st_info) == s.bind)
                                        {
                                            found = j;
                                            claimed[j] = 1u;
                                            break;
                                        }
                                    }
                                }
                            }
                            sym_map[i] = found;
                        }
                        free(claimed);
                    }
                    // Update defined function st_value & st_size with our encoded offsets!
                    for (uint32_t f = 0u; f < u->func_count; f += 1u)
                    {
                        const uint32_t si = u->funcs[f].sym_idx;
                        if (si < u->sym_count && sym_map[si] != 0u)
                        {
                            esyms[sym_map[si]].st_value = fn_starts[f];
                            esyms[sym_map[si]].st_size = fn_sizes[f];
                        }
                    }
                    // Build our .rela.text pointing at ref symtab indices
                    for (uint32_t i = 0u; i < reloc_count; i += 1u)
                    {
                        const B4Reloc r = relocs[i];
                        uint32_t esym = 0u;
                        if (r.sym_idx == B4_SYM_RODATA)
                        {
                            esym = sec_sym_rodata;
                        }
                        else if (r.sym_idx == B4_SYM_TEXT)
                        {
                            esym = sec_sym_text;
                        }
                        else if (r.sym_idx < u->sym_count)
                        {
                            esym = sym_map[r.sym_idx];
                        }
                        trel[i] = (Elf64_Rela){
                            .r_offset = r.offset,
                            .r_info = ELF64_R_INFO(esym, r.type),
                            .r_addend = r.addend,
                        };
                    }

                    // Layout output ELF preserving sections 0..keep_shnum-1
                    Elf64_Shdr* const osh = (Elf64_Shdr*)calloc(keep_shnum, sizeof(Elf64_Shdr));
                    if (osh != NULL)
                    {
                        memcpy(osh, rsh, (size_t)keep_shnum * sizeof(Elf64_Shdr));
                        uint64_t off = sizeof(Elf64_Ehdr);
                        for (uint16_t s = 1u; s < keep_shnum; s += 1u)
                        {
                            const uint64_t align = osh[s].sh_addralign > 1u ? osh[s].sh_addralign : 1u;
                            off = (off + align - 1u) & ~(align - 1u);
                            osh[s].sh_offset = off;
                            if (s == sec_text)
                            {
                                osh[s].sh_size = text_len;
                            }
                            else if (s == sec_rela_text)
                            {
                                osh[s].sh_size = (uint64_t)reloc_count * sizeof(Elf64_Rela);
                            }
                            if (osh[s].sh_type != SHT_NOBITS)
                            {
                                off += osh[s].sh_size;
                            }
                        }
                        const uint64_t off_shdrs = (off + 7u) & ~UINT64_C(7);
                        const uint64_t total_sz = off_shdrs + (uint64_t)keep_shnum * sizeof(Elf64_Shdr);
                        uint8_t* const img = (uint8_t*)calloc(1u, (size_t)total_sz);
                        if (img != NULL)
                        {
                            Elf64_Ehdr eh = *reh;
                            eh.e_shoff = off_shdrs;
                            eh.e_shnum = keep_shnum;
                            memcpy(img, &eh, sizeof(eh));
                            for (uint16_t s = 1u; s < keep_shnum; s += 1u)
                            {
                                if (osh[s].sh_type == SHT_NOBITS || osh[s].sh_size == 0u)
                                {
                                    continue;
                                }
                                if (s == sec_text)
                                {
                                    memcpy(img + osh[s].sh_offset, text, text_len);
                                }
                                else if (s == sec_rela_text)
                                {
                                    memcpy(img + osh[s].sh_offset, trel, (size_t)osh[s].sh_size);
                                }
                                else if (s == sec_symtab)
                                {
                                    memcpy(img + osh[s].sh_offset, esyms, (size_t)osh[s].sh_size);
                                }
                                else
                                {
                                    memcpy(img + osh[s].sh_offset, ref + rsh[s].sh_offset, (size_t)osh[s].sh_size);
                                }
                            }
                            memcpy(img + off_shdrs, osh, (size_t)keep_shnum * sizeof(Elf64_Shdr));
                            FILE* const fp = fopen(path, "wb");
                            if (fp != NULL)
                            {
                                ok = fwrite(img, 1u, (size_t)total_sz, fp) == (size_t)total_sz;
                                ok = fclose(fp) == 0 && ok;
                            }
                            free(img);
                        }
                        free(osh);
                    }
                }
                free(esyms);
                free(sym_map);
                free(trel);
            }
        }
        free(ref);
    }
    return ok;
}

static inline uint64_t b4_now_ns(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * UINT64_C(1000000000) + (uint64_t)ts.tv_nsec;
}
