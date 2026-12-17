// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Exact #5213 pre-build census analyzer (standard .o contract, 0C).
// Reads probe_census TSV output, builds exact per-TU reachability graph to classify every
// static / static inline function definition as referenced vs unreferenced, checks active
// preprocessor directives, unbalanced-brace macros, and stricter soundness conditions, and
// optionally emits exact skippable raw-byte spans for counterfactual 9700X perf runs.

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

typedef struct TuRec TuRec;
struct TuRec
{
    uint32_t tu_id;
    char path[512];
    uint32_t is_unity;
    uint32_t pre_restored;
    uint64_t main_src_bytes;
    uint64_t lexed_bytes;
    uint64_t skipped_if_bytes;
    uint64_t raw_toks;
    uint64_t intern_toks;
    uint64_t intern_idents;
    uint64_t exp_toks;
    uint64_t mac_exps;
    uint64_t total_mops;
    uint32_t text_used;
    uint64_t inl_store_tsc;
    uint64_t defer_cold_tsc;
    uint64_t tsc_lex;
    uint64_t tsc_intern;
    uint64_t tsc_pp;
    uint64_t tsc_struct;
    uint64_t tsc_file_scope;
    uint64_t tsc_func_body;
    uint64_t tsc_encode;
};

typedef struct FnRec FnRec;
struct FnRec
{
    uint32_t fn_idx;
    char name[160];
    uint8_t is_static, is_inline, is_weak, is_keep, has_alias;
    uint8_t was_deferred, was_lowered, mac_gen_changed;
    uint32_t body_exp_toks, raw_bytes;
    uint8_t brace_from_macro, same_file, in_include, file_is_hdr;
    uint32_t file_rel_start, file_rel_end;
    uint32_t n_dir_define, n_dir_undef, n_dir_include, n_dir_if, n_dir_other;
    uint8_t warp_ok, raw_has_hash, raw_has_line_hash, raw_has_unbal_mac;
    uint8_t raw_has_counter, raw_has_pragma_op, raw_has_digraph, raw_has_splice;
    uint32_t raw_tok_cnt, raw_ident_cnt;
    uint32_t raw_active_obj_macs, raw_active_fn_macs_call, raw_active_fn_macs_nocall;
    uint32_t actual_mac_exps;
    uint32_t sym_idx, text_off, text_size;
    uint8_t elf_bind;
    uint64_t defer_tsc, inl_store_tsc, lower_tsc, fn_mops;
    char file_path[256];
    uint8_t tu_reachable;
};

typedef struct SymRec SymRec;
struct SymRec
{
    uint32_t sym_idx;
    char name[192];
    uint8_t bind, type;
    uint16_t shndx;
    uint32_t value, size;
};

typedef struct RelRec RelRec;
struct RelRec
{
    uint32_t offset;
    uint32_t target_sym;
    int32_t addend;
    uint32_t rtype;
    int32_t owner_fn;
};

typedef struct AliasRec AliasRec;
struct AliasRec
{
    uint32_t asym, tsym;
    uint8_t bind;
};

typedef struct TuBuf TuBuf;
struct TuBuf
{
    TuRec tu;
    FnRec* fns;
    uint32_t fn_cnt, fn_cap;
    SymRec* syms;
    uint32_t sym_cnt, sym_cap;
    RelRec* rts;
    uint32_t rt_cnt, rt_cap;
    RelRec* rds;
    uint32_t rd_cnt, rd_cap;
    AliasRec* als;
    uint32_t al_cnt, al_cap;
};

typedef struct Agg Agg;
struct Agg
{
    uint64_t tu_count;
    uint64_t unity_tus;
    uint64_t pre_restored_tus;
    uint64_t total_lexed_bytes;
    uint64_t total_skipped_if_bytes;
    uint64_t total_raw_toks;
    uint64_t total_intern_toks;
    uint64_t total_intern_idents;
    uint64_t total_exp_toks;
    uint64_t total_mac_exps;
    uint64_t total_mops;
    uint64_t total_text_bytes;
    uint64_t total_inl_store_tsc;
    uint64_t total_defer_cold_tsc;
    uint64_t tsc_lex, tsc_intern, tsc_pp, tsc_struct, tsc_file_scope, tsc_func_body, tsc_encode;

    // Function classification
    uint64_t total_fns;
    uint64_t static_all_cnt, static_all_bytes, static_all_exp_toks;
    uint64_t static_plain_cnt, static_inl_cnt;
    uint64_t static_hdr_cnt, static_hdr_bytes, static_hdr_exp_toks;
    uint64_t static_c_cnt, static_c_bytes, static_c_exp_toks;

    uint64_t ref_static_cnt, ref_static_bytes, ref_static_exp_toks;
    uint64_t ref_deferred_cnt, ref_deferred_mac_gen_chg;

    // Unreferenced static + static inline (standard .o contract)
    uint64_t unref_cnt, unref_plain_cnt, unref_inl_cnt;
    uint64_t unref_hdr_cnt, unref_c_cnt;
    uint64_t unref_already_unemit_cnt, unref_stock_lowered_cnt;
    uint64_t unref_bytes, unref_exp_toks, unref_raw_toks, unref_raw_idents, unref_mac_exps;
    uint64_t unref_defer_tsc, unref_inl_store_tsc, unref_lower_tsc, unref_mops, unref_text_bytes;

    // Blocking reasons among unreferenced
    uint64_t blk_active_dir_cnt, blk_active_dir_bytes;
    uint64_t blk_dir_define, blk_dir_undef, blk_dir_include, blk_dir_if, blk_dir_other;
    uint64_t blk_raw_line_hash_only; // inactive #if 0 etc.
    uint64_t blk_unbal_or_macro_brace_cnt, blk_unbal_or_macro_brace_bytes;
    uint64_t blk_brace_from_macro, blk_unbal_mac_exp, blk_warp_fail, blk_cross_file;

    // Cleanly skippable (directive-free + brace-balanced + warp_ok)
    uint64_t skip_cnt, skip_plain_cnt, skip_inl_cnt;
    uint64_t skip_hdr_cnt, skip_hdr_bytes, skip_hdr_exp_toks;
    uint64_t skip_c_cnt, skip_c_bytes, skip_c_exp_toks;
    uint64_t skip_already_unemit_cnt, skip_stock_lowered_cnt;
    uint64_t skip_bytes, skip_exp_toks, skip_raw_toks, skip_raw_idents, skip_mac_exps;
    uint64_t skip_defer_tsc, skip_inl_store_tsc, skip_lower_tsc, skip_mops, skip_text_bytes;

    // Stricter soundness check (Claude/GPT-6: dir-free + no '#', no active macro names, no _Pragma/digraph/splice/__COUNTER__)
    uint64_t strict_cnt, strict_bytes, strict_exp_toks;
    uint64_t strict_hdr_cnt, strict_hdr_bytes, strict_hdr_exp_toks;
    uint64_t strict_fail_active_mac_cnt, strict_fail_hash_cnt, strict_fail_splice_cnt, strict_fail_other_cnt;
    uint64_t strict_fn_nocall_saved_cnt; // bodies saved by requiring '(' after fn-like macro names
};

static void tubuf_reset(TuBuf* tb)
{
    memset(&tb->tu, 0, sizeof(tb->tu));
    tb->fn_cnt = 0u;
    tb->sym_cnt = 0u;
    tb->rt_cnt = 0u;
    tb->rd_cnt = 0u;
    tb->al_cnt = 0u;
}

static uint32_t find_sym_containing(const TuBuf* tb, uint16_t shndx, uint32_t off)
{
    for (uint32_t i = 0u; i < tb->sym_cnt; i += 1u)
    {
        const SymRec* const s = &tb->syms[i];
        if (s->shndx == shndx && s->size > 0u && off >= s->value && off < s->value + s->size)
        {
            return s->sym_idx;
        }
    }
    return 0u;
}

static void process_tu(TuBuf* tb, Agg* a, FILE* skip_fp, bool conservative_data_roots)
{
    if (tb->tu.tu_id == 0u)
    {
        return;
    }
    a->tu_count += 1u;
    a->unity_tus += tb->tu.is_unity ? 1u : 0u;
    a->pre_restored_tus += tb->tu.pre_restored ? 1u : 0u;
    a->total_lexed_bytes += tb->tu.lexed_bytes;
    a->total_skipped_if_bytes += tb->tu.skipped_if_bytes;
    a->total_raw_toks += tb->tu.raw_toks;
    a->total_intern_toks += tb->tu.intern_toks;
    a->total_intern_idents += tb->tu.intern_idents;
    a->total_exp_toks += tb->tu.exp_toks;
    a->total_mac_exps += tb->tu.mac_exps;
    a->total_mops += tb->tu.total_mops;
    a->total_text_bytes += tb->tu.text_used;
    a->total_inl_store_tsc += tb->tu.inl_store_tsc;
    a->total_defer_cold_tsc += tb->tu.defer_cold_tsc;
    a->tsc_lex += tb->tu.tsc_lex;
    a->tsc_intern += tb->tu.tsc_intern;
    a->tsc_pp += tb->tu.tsc_pp;
    a->tsc_struct += tb->tu.tsc_struct;
    a->tsc_file_scope += tb->tu.tsc_file_scope;
    a->tsc_func_body += tb->tu.tsc_func_body;
    a->tsc_encode += tb->tu.tsc_encode;

    // Build exact TU-local reachability over ELF symbols (1..max_sym_idx)
    uint32_t max_sym = 0u;
    for (uint32_t i = 0u; i < tb->sym_cnt; i += 1u)
    {
        if (tb->syms[i].sym_idx > max_sym)
        {
            max_sym = tb->syms[i].sym_idx;
        }
    }
    uint8_t* const sym_live = (uint8_t*)calloc((size_t)max_sym + 2u, 1u);
    uint32_t* const fn_by_sym = (uint32_t*)malloc(((size_t)max_sym + 2u) * sizeof(uint32_t));
    for (uint32_t i = 0u; i <= max_sym; i += 1u)
    {
        fn_by_sym[i] = UINT32_MAX;
    }
    for (uint32_t i = 0u; i < tb->fn_cnt; i += 1u)
    {
        const FnRec* const fn = &tb->fns[i];
        if (fn->was_lowered && fn->sym_idx != 0u && fn->sym_idx <= max_sym)
        {
            fn_by_sym[fn->sym_idx] = i;
        }
    }

    // Seed roots under standard .o contract:
    // 1. All STB_GLOBAL / STB_WEAK defined symbols (functions and data!)
    for (uint32_t i = 0u; i < tb->sym_cnt; i += 1u)
    {
        const SymRec* const s = &tb->syms[i];
        if (s->shndx != 0u && s->bind != 0u) // STB_GLOBAL(1) or STB_WEAK(2)
        {
            sym_live[s->sym_idx] = 1u;
        }
    }
    // 2. All functions marked used/constructor/destructor/alias-target
    for (uint32_t i = 0u; i < tb->fn_cnt; i += 1u)
    {
        const FnRec* const fn = &tb->fns[i];
        if (fn->is_keep && fn->sym_idx != 0u && fn->sym_idx <= max_sym)
        {
            sym_live[fn->sym_idx] = 1u;
        }
    }
    // 3. Global/static initializers: conservatively mark any unowned .rela.data target (or all file-scope .rela.data if conservative)
    for (uint32_t i = 0u; i < tb->rd_cnt; i += 1u)
    {
        const RelRec* const r = &tb->rds[i];
        if (r->owner_fn < 0)
        {
            const uint32_t owner_data = find_sym_containing(tb, 3u, r->offset);
            if (conservative_data_roots || owner_data == 0u || sym_live[owner_data])
            {
                uint32_t tgt = r->target_sym;
                if ((tgt & UINT32_C(0x80000000)) != 0u)
                {
                    const uint32_t sec = tgt & UINT32_C(0x7fffffff);
                    if (sec == 1u) { tgt = find_sym_containing(tb, 1u, (uint32_t)r->addend); }
                    else if (sec == 3u) { tgt = find_sym_containing(tb, 3u, (uint32_t)r->addend); }
                    else { tgt = 0u; }
                }
                if (tgt != 0u && tgt <= max_sym)
                {
                    sym_live[tgt] = 1u;
                }
            }
        }
    }

    // Pre-map each .rela.text to its owning function sym_idx, and .rela.data to its owning data sym_idx
    uint32_t* const rt_owner = (uint32_t*)malloc(((size_t)tb->rt_cnt + 1u) * sizeof(uint32_t));
    for (uint32_t i = 0u; i < tb->rt_cnt; i += 1u)
    {
        rt_owner[i] = find_sym_containing(tb, 1u, tb->rts[i].offset);
    }
    uint32_t* const rd_owner = (uint32_t*)malloc(((size_t)tb->rd_cnt + 1u) * sizeof(uint32_t));
    for (uint32_t i = 0u; i < tb->rd_cnt; i += 1u)
    {
        rd_owner[i] = find_sym_containing(tb, 3u, tb->rds[i].offset);
    }

    // Fixed-point propagation
    bool changed = true;
    while (changed)
    {
        changed = false;
        for (uint32_t i = 0u; i < tb->al_cnt; i += 1u)
        {
            const uint32_t as = tb->als[i].asym;
            const uint32_t ts = tb->als[i].tsym;
            if (as <= max_sym && ts <= max_sym && sym_live[as] && !sym_live[ts])
            {
                sym_live[ts] = 1u;
                changed = true;
            }
        }
        for (uint32_t i = 0u; i < tb->rt_cnt; i += 1u)
        {
            const uint32_t own = rt_owner[i];
            if (own == 0u || own > max_sym || !sym_live[own])
            {
                continue;
            }
            uint32_t tgt = tb->rts[i].target_sym;
            if ((tgt & UINT32_C(0x80000000)) != 0u)
            {
                const uint32_t sec = tgt & UINT32_C(0x7fffffff);
                if (sec == 1u) { tgt = find_sym_containing(tb, 1u, (uint32_t)tb->rts[i].addend); }
                else if (sec == 3u) { tgt = find_sym_containing(tb, 3u, (uint32_t)tb->rts[i].addend); }
                else { tgt = 0u; }
            }
            if (tgt != 0u && tgt <= max_sym && !sym_live[tgt])
            {
                sym_live[tgt] = 1u;
                changed = true;
            }
        }
        for (uint32_t i = 0u; i < tb->rd_cnt; i += 1u)
        {
            const RelRec* const r = &tb->rds[i];
            bool live_src = false;
            if (r->owner_fn >= 0 && (uint32_t)r->owner_fn < tb->fn_cnt)
            {
                const uint32_t fsym = tb->fns[r->owner_fn].sym_idx;
                live_src = (fsym != 0u && fsym <= max_sym && sym_live[fsym] != 0u);
            }
            else if (rd_owner[i] != 0u && rd_owner[i] <= max_sym && sym_live[rd_owner[i]])
            {
                live_src = true;
            }
            if (!live_src)
            {
                continue;
            }
            uint32_t tgt = r->target_sym;
            if ((tgt & UINT32_C(0x80000000)) != 0u)
            {
                const uint32_t sec = tgt & UINT32_C(0x7fffffff);
                if (sec == 1u) { tgt = find_sym_containing(tb, 1u, (uint32_t)r->addend); }
                else if (sec == 3u) { tgt = find_sym_containing(tb, 3u, (uint32_t)r->addend); }
                else { tgt = 0u; }
            }
            if (tgt != 0u && tgt <= max_sym && !sym_live[tgt])
            {
                sym_live[tgt] = 1u;
                changed = true;
            }
        }
    }

    // Aggregate per-function stats
    for (uint32_t i = 0u; i < tb->fn_cnt; i += 1u)
    {
        FnRec* const fn = &tb->fns[i];
        a->total_fns += 1u;
        const bool live = fn->was_lowered && fn->sym_idx != 0u && fn->sym_idx <= max_sym && sym_live[fn->sym_idx] != 0u;
        fn->tu_reachable = live ? 1u : 0u;

        if (!fn->is_static)
        {
            continue;
        }
        a->static_all_cnt += 1u;
        a->static_all_bytes += fn->raw_bytes;
        a->static_all_exp_toks += fn->body_exp_toks;
        if (fn->is_inline) { a->static_inl_cnt += 1u; } else { a->static_plain_cnt += 1u; }
        if (fn->file_is_hdr)
        {
            a->static_hdr_cnt += 1u;
            a->static_hdr_bytes += fn->raw_bytes;
            a->static_hdr_exp_toks += fn->body_exp_toks;
        }
        else
        {
            a->static_c_cnt += 1u;
            a->static_c_bytes += fn->raw_bytes;
            a->static_c_exp_toks += fn->body_exp_toks;
        }

        if (live)
        {
            a->ref_static_cnt += 1u;
            a->ref_static_bytes += fn->raw_bytes;
            a->ref_static_exp_toks += fn->body_exp_toks;
            if (fn->was_deferred)
            {
                a->ref_deferred_cnt += 1u;
                if (fn->mac_gen_changed) { a->ref_deferred_mac_gen_chg += 1u; }
            }
            continue;
        }

        // UNREFERENCED static / static inline under standard .o contract!
        a->unref_cnt += 1u;
        if (fn->is_inline) { a->unref_inl_cnt += 1u; } else { a->unref_plain_cnt += 1u; }
        if (fn->file_is_hdr) { a->unref_hdr_cnt += 1u; } else { a->unref_c_cnt += 1u; }
        if (!fn->was_lowered) { a->unref_already_unemit_cnt += 1u; } else { a->unref_stock_lowered_cnt += 1u; }
        a->unref_bytes += fn->raw_bytes;
        a->unref_exp_toks += fn->body_exp_toks;
        a->unref_raw_toks += fn->raw_tok_cnt;
        a->unref_raw_idents += fn->raw_ident_cnt;
        a->unref_mac_exps += fn->actual_mac_exps;
        a->unref_defer_tsc += fn->defer_tsc;
        a->unref_inl_store_tsc += fn->inl_store_tsc;
        a->unref_lower_tsc += fn->lower_tsc;
        a->unref_mops += fn->fn_mops;
        a->unref_text_bytes += fn->text_size;

        const bool has_act_dir = (fn->n_dir_define + fn->n_dir_undef + fn->n_dir_include + fn->n_dir_if + fn->n_dir_other) > 0u;
        const bool bad_brace = (fn->brace_from_macro != 0u) || (fn->raw_has_unbal_mac != 0u) ||
                               (fn->same_file == 0u) || (fn->warp_ok == 0u);
        if (has_act_dir)
        {
            a->blk_active_dir_cnt += 1u;
            a->blk_active_dir_bytes += fn->raw_bytes;
            if (fn->n_dir_define > 0u) { a->blk_dir_define += 1u; }
            if (fn->n_dir_undef > 0u) { a->blk_dir_undef += 1u; }
            if (fn->n_dir_include > 0u) { a->blk_dir_include += 1u; }
            if (fn->n_dir_if > 0u) { a->blk_dir_if += 1u; }
            if (fn->n_dir_other > 0u) { a->blk_dir_other += 1u; }
        }
        else if (fn->raw_has_line_hash)
        {
            a->blk_raw_line_hash_only += 1u;
        }
        if (bad_brace)
        {
            a->blk_unbal_or_macro_brace_cnt += 1u;
            a->blk_unbal_or_macro_brace_bytes += fn->raw_bytes;
            if (fn->brace_from_macro) { a->blk_brace_from_macro += 1u; }
            if (fn->raw_has_unbal_mac) { a->blk_unbal_mac_exp += 1u; }
            if (fn->same_file && !fn->warp_ok) { a->blk_warp_fail += 1u; }
            if (!fn->same_file && !fn->brace_from_macro) { a->blk_cross_file += 1u; }
        }

        // Skippable under directive-free + brace-balanced criterion
        const bool skippable = !has_act_dir && !fn->raw_has_line_hash && !bad_brace;
        if (skippable)
        {
            a->skip_cnt += 1u;
            if (fn->is_inline) { a->skip_inl_cnt += 1u; } else { a->skip_plain_cnt += 1u; }
            if (!fn->was_lowered) { a->skip_already_unemit_cnt += 1u; } else { a->skip_stock_lowered_cnt += 1u; }
            a->skip_bytes += fn->raw_bytes;
            a->skip_exp_toks += fn->body_exp_toks;
            a->skip_raw_toks += fn->raw_tok_cnt;
            a->skip_raw_idents += fn->raw_ident_cnt;
            a->skip_mac_exps += fn->actual_mac_exps;
            a->skip_defer_tsc += fn->defer_tsc;
            a->skip_inl_store_tsc += fn->inl_store_tsc;
            a->skip_lower_tsc += fn->lower_tsc;
            a->skip_mops += fn->fn_mops;
            a->skip_text_bytes += fn->text_size;
            if (fn->file_is_hdr)
            {
                a->skip_hdr_cnt += 1u;
                a->skip_hdr_bytes += fn->raw_bytes;
                a->skip_hdr_exp_toks += fn->body_exp_toks;
            }
            else
            {
                a->skip_c_cnt += 1u;
                a->skip_c_bytes += fn->raw_bytes;
                a->skip_c_exp_toks += fn->body_exp_toks;
            }

            // Stricter soundness check (Claude/GPT-6: no '#', no active macro names, no _Pragma/digraph/splice/__COUNTER__)
            const bool active_mac = (fn->raw_active_obj_macs > 0u) || (fn->raw_active_fn_macs_call > 0u);
            const bool strict_ok = !active_mac && !fn->raw_has_hash && !fn->raw_has_pragma_op &&
                                   !fn->raw_has_digraph && !fn->raw_has_splice && !fn->raw_has_counter;
            if (strict_ok)
            {
                a->strict_cnt += 1u;
                a->strict_bytes += fn->raw_bytes;
                a->strict_exp_toks += fn->body_exp_toks;
                if (fn->file_is_hdr)
                {
                    a->strict_hdr_cnt += 1u;
                    a->strict_hdr_bytes += fn->raw_bytes;
                    a->strict_hdr_exp_toks += fn->body_exp_toks;
                }
                if (fn->raw_active_fn_macs_nocall > 0u)
                {
                    a->strict_fn_nocall_saved_cnt += 1u;
                }
            }
            else
            {
                if (active_mac) { a->strict_fail_active_mac_cnt += 1u; }
                else if (fn->raw_has_hash) { a->strict_fail_hash_cnt += 1u; }
                else if (fn->raw_has_splice) { a->strict_fail_splice_cnt += 1u; }
                else { a->strict_fail_other_cnt += 1u; }
            }

            if (skip_fp != NULL && fn->raw_bytes >= 2u && fn->file_path[0] != '\0')
            {
                // Emit exact file-relative byte span for counterfactual oracle-strip timing
                // Format: file_path \t rel_start \t rel_end \t was_lowered \t file_is_hdr \t strict_ok
                fprintf(skip_fp, "%s\t%u\t%u\t%u\t%u\t%u\n",
                        fn->file_path, fn->file_rel_start, fn->file_rel_end,
                        (unsigned)fn->was_lowered, (unsigned)fn->file_is_hdr, strict_ok ? 1u : 0u);
            }
        }
    }

    free(sym_live);
    free(fn_by_sym);
    free(rt_owner);
    free(rd_owner);
}

int main(int argc, char** argv)
{
    if (argc < 3)
    {
        fprintf(stderr, "usage: %s <label> <census.tsv> [--emit-skips out.tsv] [--strict-data-gc]\n", argv[0]);
        return 1;
    }
    const char* const label = argv[1];
    const char* const tsv_path = argv[2];
    const char* skip_out = NULL;
    bool conservative_data_roots = true;
    for (int i = 3; i < argc; i += 1)
    {
        if (strcmp(argv[i], "--emit-skips") == 0 && i + 1 < argc)
        {
            skip_out = argv[++i];
        }
        else if (strcmp(argv[i], "--strict-data-gc") == 0)
        {
            conservative_data_roots = false;
        }
    }

    FILE* const fp = fopen(tsv_path, "r");
    if (fp == NULL)
    {
        perror("fopen");
        return 1;
    }
    FILE* const skip_fp = skip_out != NULL ? fopen(skip_out, "w") : NULL;

    TuBuf tb;
    memset(&tb, 0, sizeof(tb));
    tb.fn_cap = 16384u; tb.fns = (FnRec*)malloc(tb.fn_cap * sizeof(FnRec));
    tb.sym_cap = 32768u; tb.syms = (SymRec*)malloc(tb.sym_cap * sizeof(SymRec));
    tb.rt_cap = 131072u; tb.rts = (RelRec*)malloc(tb.rt_cap * sizeof(RelRec));
    tb.rd_cap = 65536u; tb.rds = (RelRec*)malloc(tb.rd_cap * sizeof(RelRec));
    tb.al_cap = 1024u; tb.als = (AliasRec*)malloc(tb.al_cap * sizeof(AliasRec));

    Agg agg;
    memset(&agg, 0, sizeof(agg));

    char line[4096];
    while (fgets(line, sizeof(line), fp) != NULL)
    {
        if (strncmp(line, "TU\t", 3u) == 0)
        {
            if (tb.tu.tu_id != 0u)
            {
                process_tu(&tb, &agg, skip_fp, conservative_data_roots);
                tubuf_reset(&tb);
            }
            unsigned tu_id = 0u, is_u = 0u, pre_r = 0u, text_u = 0u;
            unsigned long long msb = 0, lb = 0, sib = 0, rtok = 0, itok = 0, iid = 0, etok = 0, me = 0, mops = 0;
            unsigned long long ist = 0, dct = 0, tl = 0, ti = 0, tp = 0, ts = 0, tfs = 0, tfb = 0, te = 0;
            if (sscanf(line, "TU\t%u\t%511[^\t]\t%u\t%u\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%u\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu",
                       &tu_id, tb.tu.path, &is_u, &pre_r, &msb, &lb, &sib, &rtok, &itok, &iid, &etok, &me, &mops, &text_u,
                       &ist, &dct, &tl, &ti, &tp, &ts, &tfs, &tfb, &te) == 23)
            {
                tb.tu.tu_id = tu_id; tb.tu.is_unity = is_u; tb.tu.pre_restored = pre_r;
                tb.tu.main_src_bytes = msb; tb.tu.lexed_bytes = lb; tb.tu.skipped_if_bytes = sib;
                tb.tu.raw_toks = rtok; tb.tu.intern_toks = itok; tb.tu.intern_idents = iid;
                tb.tu.exp_toks = etok; tb.tu.mac_exps = me; tb.tu.total_mops = mops; tb.tu.text_used = text_u;
                tb.tu.inl_store_tsc = ist; tb.tu.defer_cold_tsc = dct;
                tb.tu.tsc_lex = tl; tb.tu.tsc_intern = ti; tb.tu.tsc_pp = tp; tb.tu.tsc_struct = ts;
                tb.tu.tsc_file_scope = tfs; tb.tu.tsc_func_body = tfb; tb.tu.tsc_encode = te;
            }
        }
        else if (strncmp(line, "FN\t", 3u) == 0)
        {
            if (tb.fn_cnt >= tb.fn_cap)
            {
                tb.fn_cap *= 2u;
                tb.fns = (FnRec*)realloc(tb.fns, tb.fn_cap * sizeof(FnRec));
            }
            FnRec* const f = &tb.fns[tb.fn_cnt];
            memset(f, 0, sizeof(*f));
            unsigned tu_id = 0, fidx = 0;
            unsigned ist = 0, iin = 0, iwk = 0, ikp = 0, hal = 0, wdf = 0, wlw = 0, mgc = 0;
            unsigned bfm = 0, smf = 0, iinc = 0, fhdr = 0;
            unsigned wok = 0, rhh = 0, rhlh = 0, rhum = 0, rhc = 0, rhp = 0, rhd = 0, rhs = 0, ebd = 0;
            unsigned long long dtsc = 0, istsc = 0, ltsc = 0, fmops = 0;
            if (sscanf(line,
                       "FN\t%u\t%u\t%159[^\t]"
                       "\t%u\t%u\t%u\t%u\t%u"
                       "\t%u\t%u\t%u"
                       "\t%u\t%u\t%u\t%u"
                       "\t%u\t%u\t%u\t%u"
                       "\t%u\t%u\t%u\t%u\t%u"
                       "\t%u\t%u\t%u\t%u"
                       "\t%u\t%u\t%u\t%u"
                       "\t%u\t%u"
                       "\t%u\t%u\t%u"
                       "\t%u"
                       "\t%u\t%u\t%u\t%u"
                       "\t%llu\t%llu\t%llu\t%llu\t%255[^\n]",
                       &tu_id, &fidx, f->name,
                       &ist, &iin, &iwk, &ikp, &hal,
                       &wdf, &wlw, &mgc,
                       &f->body_exp_toks, &f->raw_bytes, &bfm, &smf,
                       &iinc, &fhdr, &f->file_rel_start, &f->file_rel_end,
                       &f->n_dir_define, &f->n_dir_undef, &f->n_dir_include, &f->n_dir_if, &f->n_dir_other,
                       &wok, &rhh, &rhlh, &rhum,
                       &rhc, &rhp, &rhd, &rhs,
                       &f->raw_tok_cnt, &f->raw_ident_cnt,
                       &f->raw_active_obj_macs, &f->raw_active_fn_macs_call, &f->raw_active_fn_macs_nocall,
                       &f->actual_mac_exps,
                       &f->sym_idx, &f->text_off, &f->text_size, &ebd,
                       &dtsc, &istsc, &ltsc, &fmops, f->file_path) == 47)
            {
                f->fn_idx = fidx;
                f->is_static = (uint8_t)ist; f->is_inline = (uint8_t)iin; f->is_weak = (uint8_t)iwk;
                f->is_keep = (uint8_t)ikp; f->has_alias = (uint8_t)hal;
                f->was_deferred = (uint8_t)wdf; f->was_lowered = (uint8_t)wlw; f->mac_gen_changed = (uint8_t)mgc;
                f->brace_from_macro = (uint8_t)bfm; f->same_file = (uint8_t)smf;
                f->in_include = (uint8_t)iinc; f->file_is_hdr = (uint8_t)fhdr;
                f->warp_ok = (uint8_t)wok; f->raw_has_hash = (uint8_t)rhh; f->raw_has_line_hash = (uint8_t)rhlh;
                f->raw_has_unbal_mac = (uint8_t)rhum; f->raw_has_counter = (uint8_t)rhc;
                f->raw_has_pragma_op = (uint8_t)rhp; f->raw_has_digraph = (uint8_t)rhd; f->raw_has_splice = (uint8_t)rhs;
                f->elf_bind = (uint8_t)ebd;
                f->defer_tsc = dtsc; f->inl_store_tsc = istsc; f->lower_tsc = ltsc; f->fn_mops = fmops;
                tb.fn_cnt += 1u;
            }
        }
        else if (strncmp(line, "SYM\t", 4u) == 0)
        {
            if (tb.sym_cnt >= tb.sym_cap)
            {
                tb.sym_cap *= 2u;
                tb.syms = (SymRec*)realloc(tb.syms, tb.sym_cap * sizeof(SymRec));
            }
            SymRec* const s = &tb.syms[tb.sym_cnt];
            unsigned tu_id = 0, b = 0, t = 0, sh = 0;
            if (sscanf(line, "SYM\t%u\t%u\t%191[^\t]\t%u\t%u\t%u\t%u\t%u",
                       &tu_id, &s->sym_idx, s->name, &b, &t, &sh, &s->value, &s->size) == 8)
            {
                s->bind = (uint8_t)b; s->type = (uint8_t)t; s->shndx = (uint16_t)sh;
                tb.sym_cnt += 1u;
            }
        }
        else if (strncmp(line, "ALIAS\t", 6u) == 0)
        {
            if (tb.al_cnt >= tb.al_cap)
            {
                tb.al_cap *= 2u;
                tb.als = (AliasRec*)realloc(tb.als, tb.al_cap * sizeof(AliasRec));
            }
            unsigned tu_id = 0, as = 0, ts = 0, b = 0;
            char an[192], tn[192];
            if (sscanf(line, "ALIAS\t%u\t%u\t%191[^\t]\t%u\t%191[^\t]\t%u", &tu_id, &as, an, &ts, tn, &b) == 6)
            {
                tb.als[tb.al_cnt++] = (AliasRec){ .asym = as, .tsym = ts, .bind = (uint8_t)b };
            }
        }
        else if (strncmp(line, "RT\t", 3u) == 0)
        {
            if (tb.rt_cnt >= tb.rt_cap)
            {
                tb.rt_cap *= 2u;
                tb.rts = (RelRec*)realloc(tb.rts, tb.rt_cap * sizeof(RelRec));
            }
            unsigned tu_id = 0, off = 0, tsym = 0, rt = 0;
            int add = 0;
            char tn[192];
            if (sscanf(line, "RT\t%u\t%u\t%u\t%191[^\t]\t%d\t%u", &tu_id, &off, &tsym, tn, &add, &rt) == 6)
            {
                tb.rts[tb.rt_cnt++] = (RelRec){ .offset = off, .target_sym = tsym, .addend = add, .rtype = rt, .owner_fn = -1 };
            }
        }
        else if (strncmp(line, "RD\t", 3u) == 0)
        {
            if (tb.rd_cnt >= tb.rd_cap)
            {
                tb.rd_cap *= 2u;
                tb.rds = (RelRec*)realloc(tb.rds, tb.rd_cap * sizeof(RelRec));
            }
            unsigned tu_id = 0, off = 0, tsym = 0, rt = 0;
            int add = 0, ofn = -1;
            char tn[192];
            if (sscanf(line, "RD\t%u\t%u\t%u\t%191[^\t]\t%d\t%u\t%d", &tu_id, &off, &tsym, tn, &add, &rt, &ofn) == 7)
            {
                tb.rds[tb.rd_cnt++] = (RelRec){ .offset = off, .target_sym = tsym, .addend = add, .rtype = rt, .owner_fn = ofn };
            }
        }
    }
    if (tb.tu.tu_id != 0u)
    {
        process_tu(&tb, &agg, skip_fp, conservative_data_roots);
    }
    fclose(fp);
    if (skip_fp != NULL)
    {
        fclose(skip_fp);
    }

    const double lex_b_pct = agg.total_lexed_bytes > 0u ? (100.0 * (double)agg.skip_bytes / (double)agg.total_lexed_bytes) : 0.0;
    const double exp_t_pct = agg.total_exp_toks > 0u ? (100.0 * (double)agg.skip_exp_toks / (double)agg.total_exp_toks) : 0.0;
    const double raw_t_pct = agg.total_raw_toks > 0u ? (100.0 * (double)agg.skip_raw_toks / (double)agg.total_raw_toks) : 0.0;
    const double id_pct = agg.total_intern_idents > 0u ? (100.0 * (double)agg.skip_raw_idents / (double)agg.total_intern_idents) : 0.0;
    const double mac_pct = agg.total_mac_exps > 0u ? (100.0 * (double)agg.skip_mac_exps / (double)agg.total_mac_exps) : 0.0;
    const double strict_b_pct = agg.total_lexed_bytes > 0u ? (100.0 * (double)agg.strict_bytes / (double)agg.total_lexed_bytes) : 0.0;
    const double strict_t_pct = agg.total_exp_toks > 0u ? (100.0 * (double)agg.strict_exp_toks / (double)agg.total_exp_toks) : 0.0;
    const double hdr_skip_b_pct = agg.total_lexed_bytes > 0u ? (100.0 * (double)agg.skip_hdr_bytes / (double)agg.total_lexed_bytes) : 0.0;

    printf("=== #5213 CENSUS: %s (TUs=%llu unity=%llu pre_restored=%llu) ===\n",
           label, (unsigned long long)agg.tu_count, (unsigned long long)agg.unity_tus, (unsigned long long)agg.pre_restored_tus);
    printf("  totals: lexed_B=%llu skip_if_B=%llu raw_toks=%llu intern_idents=%llu exp_toks=%llu mac_exps=%llu mops=%llu text_B=%llu\n",
           (unsigned long long)agg.total_lexed_bytes, (unsigned long long)agg.total_skipped_if_bytes,
           (unsigned long long)agg.total_raw_toks, (unsigned long long)agg.total_intern_idents,
           (unsigned long long)agg.total_exp_toks, (unsigned long long)agg.total_mac_exps,
           (unsigned long long)agg.total_mops, (unsigned long long)agg.total_text_bytes);
    printf("  fn_defs: total=%llu static_all=%llu (plain=%llu inline=%llu | hdr=%llu/%lluB .c=%llu/%lluB)\n",
           (unsigned long long)agg.total_fns, (unsigned long long)agg.static_all_cnt,
           (unsigned long long)agg.static_plain_cnt, (unsigned long long)agg.static_inl_cnt,
           (unsigned long long)agg.static_hdr_cnt, (unsigned long long)agg.static_hdr_bytes,
           (unsigned long long)agg.static_c_cnt, (unsigned long long)agg.static_c_bytes);
    printf("  ref_static: cnt=%llu bytes=%llu exp_toks=%llu | ref_deferred=%llu mac_gen_changed=%llu\n",
           (unsigned long long)agg.ref_static_cnt, (unsigned long long)agg.ref_static_bytes,
           (unsigned long long)agg.ref_static_exp_toks,
           (unsigned long long)agg.ref_deferred_cnt, (unsigned long long)agg.ref_deferred_mac_gen_chg);
    printf("  unref_static: cnt=%llu (plain=%llu inl=%llu | hdr=%llu .c=%llu | stock_unemit=%llu stock_lowered=%llu)\n",
           (unsigned long long)agg.unref_cnt, (unsigned long long)agg.unref_plain_cnt, (unsigned long long)agg.unref_inl_cnt,
           (unsigned long long)agg.unref_hdr_cnt, (unsigned long long)agg.unref_c_cnt,
           (unsigned long long)agg.unref_already_unemit_cnt, (unsigned long long)agg.unref_stock_lowered_cnt);
    printf("  unref_work: bytes=%llu exp_toks=%llu raw_toks=%llu raw_idents=%llu mac_exps=%llu text_B=%llu\n",
           (unsigned long long)agg.unref_bytes, (unsigned long long)agg.unref_exp_toks,
           (unsigned long long)agg.unref_raw_toks, (unsigned long long)agg.unref_raw_idents,
           (unsigned long long)agg.unref_mac_exps, (unsigned long long)agg.unref_text_bytes);
    printf("  blocked_unref: active_dir=%llu (%lluB: #define=%llu #undef=%llu #include=%llu #if=%llu other=%llu) inactive_line_hash=%llu\n",
           (unsigned long long)agg.blk_active_dir_cnt, (unsigned long long)agg.blk_active_dir_bytes,
           (unsigned long long)agg.blk_dir_define, (unsigned long long)agg.blk_dir_undef,
           (unsigned long long)agg.blk_dir_include, (unsigned long long)agg.blk_dir_if,
           (unsigned long long)agg.blk_dir_other, (unsigned long long)agg.blk_raw_line_hash_only);
    printf("  blocked_brace: total=%llu (%lluB: macro_brace=%llu unbal_mac_exp=%llu warp_fail=%llu cross_file=%llu)\n",
           (unsigned long long)agg.blk_unbal_or_macro_brace_cnt, (unsigned long long)agg.blk_unbal_or_macro_brace_bytes,
           (unsigned long long)agg.blk_brace_from_macro, (unsigned long long)agg.blk_unbal_mac_exp,
           (unsigned long long)agg.blk_warp_fail, (unsigned long long)agg.blk_cross_file);
    printf("  SKIPPABLE(dir-free+balanced): cnt=%llu (plain=%llu inl=%llu | hdr=%llu/%lluB .c=%llu/%lluB | unemit=%llu lowered=%llu)\n",
           (unsigned long long)agg.skip_cnt, (unsigned long long)agg.skip_plain_cnt, (unsigned long long)agg.skip_inl_cnt,
           (unsigned long long)agg.skip_hdr_cnt, (unsigned long long)agg.skip_hdr_bytes,
           (unsigned long long)agg.skip_c_cnt, (unsigned long long)agg.skip_c_bytes,
           (unsigned long long)agg.skip_already_unemit_cnt, (unsigned long long)agg.skip_stock_lowered_cnt);
    printf("  SKIPPABLE_SHARES: bytes=%llu (%.2f%% lexed) exp_toks=%llu (%.2f%%) raw_toks=%llu (%.2f%%) idents=%llu (%.2f%%) mac_exps=%llu (%.2f%%) hdr_bytes=%.2f%%\n",
           (unsigned long long)agg.skip_bytes, lex_b_pct,
           (unsigned long long)agg.skip_exp_toks, exp_t_pct,
           (unsigned long long)agg.skip_raw_toks, raw_t_pct,
           (unsigned long long)agg.skip_raw_idents, id_pct,
           (unsigned long long)agg.skip_mac_exps, mac_pct, hdr_skip_b_pct);
    printf("  STRICT_SOUND(no# + no_active_mac): cnt=%llu bytes=%llu (%.2f%%) exp_toks=%llu (%.2f%%) | hdr=%llu/%lluB | fail(mac=%llu hash=%llu splice=%llu other=%llu) fn_nocall_saved=%llu\n",
           (unsigned long long)agg.strict_cnt, (unsigned long long)agg.strict_bytes, strict_b_pct,
           (unsigned long long)agg.strict_exp_toks, strict_t_pct,
           (unsigned long long)agg.strict_hdr_cnt, (unsigned long long)agg.strict_hdr_bytes,
           (unsigned long long)agg.strict_fail_active_mac_cnt, (unsigned long long)agg.strict_fail_hash_cnt,
           (unsigned long long)agg.strict_fail_splice_cnt, (unsigned long long)agg.strict_fail_other_cnt,
           (unsigned long long)agg.strict_fn_nocall_saved_cnt);
    printf("  TSC_3.8GHz(M): lex=%.3f intern=%.3f pp=%.3f struct=%.3f fs=%.3f fb=%.3f enc=%.3f | inl_store_all=%.3f defer_all=%.3f | skip_inl_store=%.3f skip_defer=%.3f skip_lower=%.3f (mops=%llu text_B=%llu)\n",
           (double)agg.tsc_lex / 1e6, (double)agg.tsc_intern / 1e6, (double)agg.tsc_pp / 1e6,
           (double)agg.tsc_struct / 1e6, (double)agg.tsc_file_scope / 1e6,
           (double)agg.tsc_func_body / 1e6, (double)agg.tsc_encode / 1e6,
           (double)agg.total_inl_store_tsc / 1e6, (double)agg.total_defer_cold_tsc / 1e6,
           (double)agg.skip_inl_store_tsc / 1e6, (double)agg.skip_defer_tsc / 1e6,
           (double)agg.skip_lower_tsc / 1e6, (unsigned long long)agg.skip_mops, (unsigned long long)agg.skip_text_bytes);

    free(tb.fns); free(tb.syms); free(tb.rts); free(tb.rds); free(tb.als);
    return 0;
}
