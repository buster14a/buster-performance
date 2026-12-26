#define _GNU_SOURCE
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <sys/stat.h>

#define BUSTER_WF_MAX_PARAMS 64u

typedef struct {
    uint32_t magic, version, n_units, n_funcs, n_syms, n_structs, n_fields;
    uint32_t n_toks, n_events, n_i64s, n_f64s, n_idents, n_types;
} WfRecFileHeader;

typedef struct {
    uint32_t unit_id, ident_id, ty, aux;
    int64_t val;
    uint8_t kind, pad[3];
    uint32_t code;
} WfRecSym;

typedef struct {
    uint32_t unit_id, sid, size, align, first_field, field_count;
    uint8_t is_union, is_vector;
    uint16_t pad;
} WfRecStruct;

typedef struct {
    uint32_t ident_id, byte_off, ty;
    uint8_t bf_pos, bf_width;
    uint16_t code;
} WfRecField;

typedef struct {
    uint32_t unit_id, fn_id, ret_ty, tok_start, tok_count, ev_start, ev_count;
    uint32_t mop_count, frame_size, i64_base, f64_base;
    uint16_t nparams, nlocals;
    uint32_t flags;
    uint32_t param_ids[BUSTER_WF_MAX_PARAMS];
    uint32_t param_tys[BUSTER_WF_MAX_PARAMS];
    uint16_t param_codes[BUSTER_WF_MAX_PARAMS];
} WfRecFunc;

typedef struct {
    uint8_t kind, tok_len, bdepth, pdepth;
    uint32_t data;
} WfRecTok;

typedef struct {
    uint8_t ev_kind, op_tok, res_ty_cls, lhs_form, rhs_form, lhs_ty_cls, rhs_ty_cls, flags;
    uint32_t tok_rel, aux;
} WfRecEvent;

enum {
    T_EOF=0, T_IDENT=1, T_INT=2, T_STR=3, T_CHAR=4, T_INT64=5, T_FLOAT=6, T_SPELL=7,
    T_LPAREN=16, T_RPAREN=17, T_LBRACE=18, T_RBRACE=19, T_LBRACKET=20, T_RBRACKET=21,
    T_SEMI=22, T_COMMA=23, T_COLON=24, T_QUESTION=25, T_DOT=26, T_ARROW=27, T_BITNOT=28,
    T_ASSIGN=32, T_ADD_ASSIGN=33, T_SHR_ASSIGN=42, T_LOR=43, T_LAND=44,
    T_BITOR=45, T_PERCENT=60, T_LNOT=61, T_DEC=62, T_INC=63,
    T_KW_BASE=64, T_KW_VOID=65, T_KW_CHAR=66, T_KW_SHORT=67, T_KW_INT=68, T_KW_LONG=69,
    T_KW_UNSIGNED=70, T_KW_SIGNED=71, T_KW_STRUCT=72, T_KW_UNION=73, T_KW_ENUM=74,
    T_KW_TYPEDEF=75, T_KW_STATIC=76, T_KW_EXTERN=77, T_KW_CONST=78, T_KW_VOLATILE=79,
    T_KW_INLINE=80, T_KW_RESTRICT=81, T_KW_RETURN=82, T_KW_IF=83, T_KW_ELSE=84,
    T_KW_WHILE=85, T_KW_FOR=86, T_KW_DO=87, T_KW_BREAK=88, T_KW_CONTINUE=89,
    T_KW_SWITCH=90, T_KW_CASE=91, T_KW_DEFAULT=92, T_KW_SIZEOF=93, T_KW_GOTO=94,
    T_KW_BOOL=95, T_KW_FLOAT=96, T_KW_DOUBLE=97, T_KW_ASM=105,
};

static uint64_t fnv1a_u8(uint64_t h, uint8_t b) { return (h ^ b) * UINT64_C(1099511628211); }

typedef struct { uint64_t key; uint32_t count; uint32_t toks; } SkelEntry;
static int cmp_skel(const void *a, const void *b) {
    const SkelEntry *x = a, *y = b;
    if (y->toks != x->toks) return (y->toks > x->toks) ? 1 : -1;
    return 0;
}

static bool is_type_kw(uint8_t k) {
    return (k >= T_KW_BASE && k <= T_KW_RESTRICT) || k == T_KW_BOOL || k == T_KW_FLOAT || k == T_KW_DOUBLE || k == 106 || k == 107;
}

static void analyze_wfr(const char *name, const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) { perror(path); return; }
    WfRecFileHeader hdr;
    if (fread(&hdr, sizeof(hdr), 1, f) != 1) { fclose(f); return; }
    WfRecFunc *funcs = malloc((size_t)hdr.n_funcs * sizeof(WfRecFunc));
    WfRecSym *syms = malloc((size_t)hdr.n_syms * sizeof(WfRecSym));
    WfRecStruct *structs = malloc((size_t)hdr.n_structs * sizeof(WfRecStruct));
    WfRecField *fields = malloc((size_t)hdr.n_fields * sizeof(WfRecField));
    WfRecTok *toks = malloc((size_t)hdr.n_toks * sizeof(WfRecTok));
    WfRecEvent *evs = malloc((size_t)hdr.n_events * sizeof(WfRecEvent));
    if (fread(funcs, sizeof(WfRecFunc), hdr.n_funcs, f) != hdr.n_funcs) {}
    if (fread(syms, sizeof(WfRecSym), hdr.n_syms, f) != hdr.n_syms) {}
    if (fread(structs, sizeof(WfRecStruct), hdr.n_structs, f) != hdr.n_structs) {}
    if (fread(fields, sizeof(WfRecField), hdr.n_fields, f) != hdr.n_fields) {}
    if (fread(toks, sizeof(WfRecTok), hdr.n_toks, f) != hdr.n_toks) {}
    if (fread(evs, sizeof(WfRecEvent), hdr.n_events, f) != hdr.n_events) {}
    fclose(f);

    // Distinct idents per function
    uint32_t max_id = hdr.n_idents + 1024;
    uint32_t *seen_gen = calloc(max_id, sizeof(uint32_t));
    uint64_t fn_id_bins[5] = {0}, fn_tok_bins[5] = {0}; // <=32, <=64, <=128, <=256, >256
    uint64_t total_toks = 0, total_mops = 0;

    // 64-token window packing & tier classification
    uint64_t win_count = 0, win_filled_toks = 0, big_stmt_toks = 0, big_stmts = 0;
    uint64_t stmt_total = 0;
    // Statement feature classes (by tokens):
    // Tier 0: Pure simple expr/assign/return/if/while/break/continue/braces/empty (no calls, no decl, no switch/for/goto/sc/ternary/float/cast/sizeof)
    // Tier 1: + direct calls + simple member/index + compound assign + inc/dec
    // Tier 2: + &&/||/?: + simple casts + sizeof
    // Tier 3: + simple local decls + for headers
    // Tier 4: hard (switch/case/goto/asm/float/va_arg/>64 toks)
    uint64_t tier_toks[5] = {0}, tier_stmts[5] = {0};
    uint64_t tok_ident = 0, tok_int = 0, tok_punct = 0, tok_kw = 0, tok_member_op = 0, tok_call_open = 0;
    uint64_t member_hops[5] = {0}; // 1, 2, 3, 4+

    // Skeleton hash table (open addr 1<<18)
    const uint32_t HCAP = 1u << 18;
    SkelEntry *ht = calloc(HCAP, sizeof(SkelEntry));
    uint32_t n_unique_skel = 0;
    uint64_t stmt_hashes_cap = 262144, stmt_hashes_n = 0;
    uint64_t *stmt_hashes = malloc(stmt_hashes_cap * sizeof(uint64_t));

    // Also count distinct idents per 64-token window
    uint64_t win_ident_sum = 0, win_unique_ident_sum = 0, win_max_unique_ident = 0;
    uint32_t wgen = 1;
    uint32_t *wseen = calloc(max_id, sizeof(uint32_t));

    for (uint32_t fi = 0; fi < hdr.n_funcs; fi++) {
        const WfRecFunc *fn = &funcs[fi];
        uint32_t ts = fn->tok_start, tc = fn->tok_count;
        total_toks += tc;
        total_mops += fn->mop_count;
        uint32_t gen = fi + 1;
        uint32_t uniq = 0;
        for (uint32_t i = 0; i < tc; i++) {
            const WfRecTok *t = &toks[ts + i];
            uint8_t k = t->kind;
            if (k == T_IDENT) {
                tok_ident++;
                if (t->data < max_id && seen_gen[t->data] != gen) {
                    seen_gen[t->data] = gen;
                    uniq++;
                }
                if (i + 1 < tc && toks[ts + i + 1].kind == T_LPAREN) tok_call_open++;
            } else if (k == T_INT || k == T_INT64 || k == T_CHAR || k == T_SPELL) tok_int++;
            else if (k >= T_KW_BASE && k <= 146) tok_kw++;
            else tok_punct++;
            if (k == T_ARROW || k == T_DOT) {
                tok_member_op++;
                // count chain length starting at first hop
                if (i < 2 || (toks[ts + i - 2].kind != T_ARROW && toks[ts + i - 2].kind != T_DOT)) {
                    uint32_t hops = 1;
                    uint32_t j = i + 2;
                    while (j < tc && (toks[ts + j].kind == T_ARROW || toks[ts + j].kind == T_DOT)) {
                        hops++;
                        j += 2;
                    }
                    member_hops[hops >= 4 ? 4 : hops]++;
                }
            }
        }
        int b = (uniq <= 32) ? 0 : (uniq <= 64) ? 1 : (uniq <= 128) ? 2 : (uniq <= 256) ? 3 : 4;
        fn_id_bins[b]++;
        fn_tok_bins[b] += tc;

        // Split function into statement units (ending at `;` at pdepth==0, `{`, `}`, or `if/while/for/switch (...)` header)
        uint32_t cur_win = 0;
        uint32_t win_ids = 0, win_uids = 0;
        wgen++;
        uint32_t p = 0;
        while (p < tc) {
            uint32_t s = p;
            uint8_t k0 = toks[ts + p].kind;
            if (k0 == T_LBRACE || k0 == T_RBRACE || k0 == T_SEMI) {
                p++;
            } else if (k0 == T_KW_ELSE) {
                p++;
            } else if (k0 == T_KW_DO) {
                p++;
            } else if (k0 == T_KW_IF || k0 == T_KW_WHILE || k0 == T_KW_FOR || k0 == T_KW_SWITCH) {
                p++;
                if (p < tc && toks[ts + p].kind == T_LPAREN) {
                    int pd = 0;
                    do {
                        if (toks[ts + p].kind == T_LPAREN) pd++;
                        else if (toks[ts + p].kind == T_RPAREN) pd--;
                        p++;
                    } while (p < tc && pd > 0);
                }
            } else if (k0 == T_KW_CASE || k0 == T_KW_DEFAULT) {
                while (p < tc && toks[ts + p].kind != T_COLON) p++;
                if (p < tc) p++;
            } else if (k0 == T_IDENT && p + 1 < tc && toks[ts + p + 1].kind == T_COLON) {
                p += 2;
            } else {
                // scan to `;` at pdepth==0 and same bdepth (or brace)
                uint8_t bd0 = toks[ts + p].bdepth;
                int pd = 0;
                while (p < tc) {
                    uint8_t k = toks[ts + p].kind;
                    if (k == T_LPAREN) pd++;
                    else if (k == T_RPAREN && pd > 0) pd--;
                    else if (k == T_SEMI && pd == 0 && toks[ts + p].bdepth == bd0) { p++; break; }
                    else if ((k == T_RBRACE) && pd == 0 && toks[ts + p].bdepth < bd0) { break; }
                    p++;
                }
                if (p == s) p++;
            }
            uint32_t slen = p - s;
            stmt_total++;

            // Classify statement tier
            bool has_call = false, has_cmp_assign = false, has_sc = false, has_cast_sz = false;
            bool has_decl = false, has_for = (k0 == T_KW_FOR), has_hard = false;
            if (k0 == T_KW_SWITCH || k0 == T_KW_CASE || k0 == T_KW_DEFAULT || k0 == T_KW_GOTO || k0 == T_KW_ASM || k0 == T_KW_DO)
                has_hard = true;
            if (is_type_kw(k0)) has_decl = true;
            uint64_t sh = UINT64_C(14695981039346656037);
            for (uint32_t j = s; j < p; j++) {
                uint8_t kj = toks[ts + j].kind;
                sh = fnv1a_u8(sh, kj);
                if (kj == T_IDENT && j + 1 < p && toks[ts + j + 1].kind == T_LPAREN) has_call = true;
                if ((kj >= T_ADD_ASSIGN && kj <= T_SHR_ASSIGN) || kj == T_INC || kj == T_DEC) has_cmp_assign = true;
                if (kj == T_LAND || kj == T_LOR || kj == T_QUESTION) has_sc = true;
                if (kj == T_KW_SIZEOF || kj == 100 || kj == 111) has_cast_sz = true;
                if (kj == T_LPAREN && j + 1 < p && is_type_kw(toks[ts + j + 1].kind)) has_cast_sz = true;
                if (kj == T_FLOAT || kj == T_KW_ASM || (kj >= 112 && kj <= 146) || kj == T_KW_FLOAT || kj == T_KW_DOUBLE || kj == 106)
                    has_hard = true;
            }
            int tier = 0;
            if (slen > 64 || has_hard) tier = 4;
            else if (has_decl || has_for) tier = 3;
            else if (has_sc || has_cast_sz) tier = 2;
            else if (has_call || has_cmp_assign) tier = 1;
            else tier = 0;
            tier_toks[tier] += slen;
            tier_stmts[tier]++;

            // Record skeleton hash
            if (slen > 1) {
                if (stmt_hashes_n == stmt_hashes_cap) {
                    stmt_hashes_cap *= 2;
                    stmt_hashes = realloc(stmt_hashes, stmt_hashes_cap * sizeof(uint64_t));
                }
                stmt_hashes[stmt_hashes_n++] = sh;
                uint32_t idx = (uint32_t)(sh & (HCAP - 1));
                while (ht[idx].count != 0 && ht[idx].key != sh) idx = (idx + 1) & (HCAP - 1);
                if (ht[idx].count == 0) { ht[idx].key = sh; n_unique_skel++; }
                ht[idx].count++;
                ht[idx].toks += slen;
            }

            // Pack into 64-token windows
            if (slen > 64) {
                big_stmt_toks += slen;
                big_stmts++;
            } else {
                if (cur_win + slen > 64) {
                    win_count++;
                    win_filled_toks += cur_win;
                    win_ident_sum += win_ids;
                    win_unique_ident_sum += win_uids;
                    if (win_uids > win_max_unique_ident) win_max_unique_ident = win_uids;
                    cur_win = 0; win_ids = 0; win_uids = 0; wgen++;
                }
                cur_win += slen;
                for (uint32_t j = s; j < p; j++) {
                    if (toks[ts + j].kind == T_IDENT) {
                        win_ids++;
                        uint32_t id = toks[ts + j].data;
                        if (id < max_id && wseen[id] != wgen) { wseen[id] = wgen; win_uids++; }
                    }
                }
            }
        }
        if (cur_win > 0) {
            win_count++;
            win_filled_toks += cur_win;
            win_ident_sum += win_ids;
            win_unique_ident_sum += win_uids;
            if (win_uids > win_max_unique_ident) win_max_unique_ident = win_uids;
        }
    }

    // Sort skeletons to find Top-64 / Top-256 / Top-1024 token coverage & transition rate
    SkelEntry *dense = malloc(n_unique_skel * sizeof(SkelEntry));
    uint32_t dn = 0;
    for (uint32_t i = 0; i < HCAP; i++) if (ht[i].count) dense[dn++] = ht[i];
    qsort(dense, dn, sizeof(SkelEntry), cmp_skel);
    uint64_t top64_tok = 0, top256_tok = 0, top1024_tok = 0;
    uint64_t all_multi_tok = 0;
    for (uint32_t i = 0; i < dn; i++) {
        all_multi_tok += dense[i].toks;
        if (i < 64) top64_tok += dense[i].toks;
        if (i < 256) top256_tok += dense[i].toks;
        if (i < 1024) top1024_tok += dense[i].toks;
    }
    // Check hit/miss transition rate for Top-256
    const uint32_t T256 = 1024;
    uint64_t t256_set[1024]; memset(t256_set, 0, sizeof(t256_set));
    for (uint32_t i = 0; i < dn && i < 256; i++) {
        uint32_t idx = (uint32_t)(dense[i].key & (T256 - 1));
        while (t256_set[idx] != 0) idx = (idx + 1) & (T256 - 1);
        t256_set[idx] = dense[i].key;
    }
    uint64_t t256_hits = 0, t256_trans = 0;
    bool prev_hit = false;
    for (uint64_t i = 0; i < stmt_hashes_n; i++) {
        uint64_t k = stmt_hashes[i];
        uint32_t idx = (uint32_t)(k & (T256 - 1));
        bool hit = false;
        while (t256_set[idx] != 0) { if (t256_set[idx] == k) { hit = true; break; } idx = (idx + 1) & (T256 - 1); }
        if (hit) t256_hits++;
        if (i > 0 && hit != prev_hit) t256_trans++;
        prev_hit = hit;
    }

    printf("=== %s (funcs=%u toks=%lu mops=%lu stmts=%lu) ===\n", name, hdr.n_funcs, total_toks, total_mops, stmt_total);
    printf("  Distinct idents/fn (tok share): <=32: %.1f%% (%lu fns) | <=64: %.1f%% | <=128: %.1f%% | <=256: %.1f%% | >256: %.1f%% (%lu fns)\n",
        100.0*fn_tok_bins[0]/total_toks, fn_id_bins[0],
        100.0*(fn_tok_bins[0]+fn_tok_bins[1])/total_toks,
        100.0*(fn_tok_bins[0]+fn_tok_bins[1]+fn_tok_bins[2])/total_toks,
        100.0*(fn_tok_bins[0]+fn_tok_bins[1]+fn_tok_bins[2]+fn_tok_bins[3])/total_toks,
        100.0*fn_tok_bins[4]/total_toks, fn_id_bins[4]);
    printf("  64-tok windows: %lu wins, avg fill=%.1f/64 (%.1f%%), >64-tok stmts=%lu (%.1f%% toks), avg idents/win=%.1f (uniq=%.1f, max=%lu)\n",
        win_count, win_count ? (double)win_filled_toks/win_count : 0.0,
        win_count ? 100.0*win_filled_toks/(win_count*64.0) : 0.0,
        big_stmts, 100.0*big_stmt_toks/total_toks,
        win_count ? (double)win_ident_sum/win_count : 0.0,
        win_count ? (double)win_unique_ident_sum/win_count : 0.0, win_max_unique_ident);
    printf("  Stmt tiers (tok%%): T0(pure)=%.1f%% | T0..1(+call/+=)=%.1f%% | T0..2(+&&/cast)=%.1f%% | T0..3(+decl/for)=%.1f%% | T4(hard/>64)=%.1f%%\n",
        100.0*tier_toks[0]/total_toks,
        100.0*(tier_toks[0]+tier_toks[1])/total_toks,
        100.0*(tier_toks[0]+tier_toks[1]+tier_toks[2])/total_toks,
        100.0*(tier_toks[0]+tier_toks[1]+tier_toks[2]+tier_toks[3])/total_toks,
        100.0*tier_toks[4]/total_toks);
    printf("  Tok mix: ident=%.1f%% int=%.1f%% kw=%.1f%% punct=%.1f%% | calls=%lu member_ops=%lu (hops 1/2/3/4+=%lu/%lu/%lu/%lu)\n",
        100.0*tok_ident/total_toks, 100.0*tok_int/total_toks, 100.0*tok_kw/total_toks, 100.0*tok_punct/total_toks,
        tok_call_open, tok_member_op, member_hops[1], member_hops[2], member_hops[3], member_hops[4]);
    printf("  Stencil skeletons (uniq=%u): Top64=%.1f%% Top256=%.1f%% Top1024=%.1f%% of multi-tok stmt toks; Top256 hit=%.1f%% trans=%.1f%%\n",
        n_unique_skel,
        all_multi_tok ? 100.0*top64_tok/all_multi_tok : 0.0,
        all_multi_tok ? 100.0*top256_tok/all_multi_tok : 0.0,
        all_multi_tok ? 100.0*top1024_tok/all_multi_tok : 0.0,
        stmt_hashes_n ? 100.0*t256_hits/stmt_hashes_n : 0.0,
        stmt_hashes_n ? 100.0*t256_trans/stmt_hashes_n : 0.0);

    free(funcs); free(syms); free(structs); free(fields); free(toks); free(evs);
    free(seen_gen); free(wseen); free(ht); free(dense); free(stmt_hashes);
}

int main(int argc, char **argv) {
    for (int i = 1; i + 1 < argc; i += 2) {
        analyze_wfr(argv[i], argv[i+1]);
    }
    return 0;
}
