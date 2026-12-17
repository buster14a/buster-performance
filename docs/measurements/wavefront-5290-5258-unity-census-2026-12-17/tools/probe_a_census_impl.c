#include "probe_a_census.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern const char* wf_pc_ident_str(const WfEngine* eng, uint32_t id, uint32_t* out_len);
extern uint32_t wf_pc_lookup_ident_ro(const WfEngine* eng, const uint8_t* name, uint32_t len);
extern bool wf_pc_get_sym_elf(const WfEngine* eng, uint32_t id, uint8_t* out_bind, uint16_t* out_shndx);
extern uint32_t wf_pc_get_inc_depth(const WfEngine* eng);
extern uint16_t wf_pc_get_inc_fnode(const WfEngine* eng, uint32_t depth);

#define PC_MAX_NODES   16384u
#define PC_MAX_IDENTS  131072u
#define PC_MAX_STRUCTS 32768u
#define PC_EDGE_CAP    65536u
#define PC_SREF_CAP    262144u

typedef struct PcIncNode {
    uint16_t node_id;
    int16_t  parent_id;
    uint16_t top_node_id;
    uint16_t leaf_node_id;
    uint16_t depth;
    uint32_t seq;
    uint8_t  status;
    uint8_t  ext_kind;   // 0=root, 1=h, 2=c, 3=inc, 4=other
    uint8_t  is_c_shard; // 1 if top_node is .c/.inc or ROOT_TAIL
    uint8_t  h_after_c;  // 1 if .h include appeared after first .c shard
    uint8_t  mapped_64k;
    uint32_t raw_bytes;
    uint32_t dir_idx;
    uint32_t brace_depth;
    uint64_t lex_toks;
    uint64_t exp_toks;
    char     req_name[256];
    char     resolved_path[512];
} PcIncNode;

typedef struct PcEdge {
    uint8_t  kind;     // macro or sym edge kind
    uint8_t  subop;    // mut_op / is_static
    uint16_t def_fnode;
    uint16_t decl_fnode;
    uint16_t use_fnode;
    uint32_t id;       // ident_id or tag_id
    uint32_t count;
} PcEdge;

typedef struct PcStaticRef {
    uint32_t id;
    uint16_t use_fnode;
    uint8_t  is_fn;
} PcStaticRef;

static PcIncNode* g_nodes;
static uint32_t   g_node_cnt;
static uint32_t   g_seq_cnt;
static bool       g_seen_top_c;
static uint16_t   g_root_tail_fnode;

// Macro tracking per ident_id
static uint16_t*  g_mac_last_fnode;   // 0xFFFF = predef/none
static uint8_t*   g_mac_last_op;      // 0=none, 1=DEF, 2=UNDEF, 3=REDEF_H, 4=UNDEF_H
static uint8_t*   g_mac_in_h;         // 1 if defined in .h preamble (or predef)
static uint8_t*   g_mac_c_live;       // 1 if current state differs from .h preamble due to a .c shard
static uint16_t*  g_mac_h_fnode;      // original .h/predef fnode

static uint64_t   g_cnt_h_defs;
static uint64_t   g_cnt_h_undefs;
static uint64_t   g_cnt_c_defs;
static uint64_t   g_cnt_c_undefs;
static uint64_t   g_cnt_c_local_clean;
static uint64_t   g_cnt_c_redef_h;
static uint64_t   g_cnt_c_undef_h;

// Ordinary symbol tracking per ident_id
static uint16_t*  g_ord_first_fnode;  // 0xFFFF = none
static uint16_t*  g_ord_def_fnode;    // 0xFFFF = none
static uint8_t*   g_ord_kind;         // 0=none, 1=TYPEDEF, 2=ENUM_CONST, 3=FUNC, 4=VAR
static uint8_t*   g_ord_decl_in_h;    // 1 if first declared in .h preamble
static uint8_t*   g_ord_is_static;    // 1 if defined static
static uint16_t*  g_ord_c_def_cnt;    // distinct .c shard defs

// Tag / struct tracking
static uint16_t*  g_tag_decl_fnode;   // 0xFFFF = none
static uint8_t*   g_tag_decl_in_h;
static uint16_t*  g_enum_tag_fnode;   // 0xFFFF = none
static uint8_t*   g_enum_tag_in_h;
static uint16_t*  g_struct_def_fnode; // per sid (0..PC_MAX_STRUCTS-1)
static uint8_t*   g_struct_def_in_h;
static uint32_t*  g_struct_tid;       // tag ident_id for sid (0 if anon)

// Edge hash tables (deduped)
static PcEdge*    g_mac_edges;
static uint32_t   g_mac_edge_cnt;
static PcEdge*    g_sym_edges;
static uint32_t   g_sym_edge_cnt;
static PcStaticRef* g_srefs;
static uint32_t   g_sref_cnt;

// Sym edge kinds
#define SYM_E_TYPEDEF       1u
#define SYM_E_ENUM_CONST    2u
#define SYM_E_TAG_DECL      3u
#define SYM_E_STRUCT_DEF    4u
#define SYM_E_ENUM_TAG      5u
#define SYM_E_FN_UNDECL_H   6u
#define SYM_E_VAR_UNDECL_H  7u
#define SYM_E_FN_STATIC_LK  8u
#define SYM_E_VAR_STATIC_LK 9u
#define SYM_E_DUP_DEF       10u
#define SYM_E_UNDEF_C_MAC   11u // logged in macro edges too

static uint8_t classify_ext(const char* path)
{
    if (!path || !path[0]) return 4u;
    const size_t n = strlen(path);
    if (n >= 2 && path[n - 2] == '.' && (path[n - 1] == 'h' || path[n - 1] == 'H')) return 1u;
    if (n >= 2 && path[n - 2] == '.' && (path[n - 1] == 'c' || path[n - 1] == 'C')) return 2u;
    if (n >= 4 && strcmp(path + n - 4, ".inc") == 0) return 3u;
    if (n >= 4 && strcmp(path + n - 4, ".inl") == 0) return 3u;
    if (n >= 4 && strcmp(path + n - 4, ".def") == 0) return 3u;
    if (n >= 4 && strcmp(path + n - 4, ".hpp") == 0) return 1u;
    return 4u;
}

static bool fnode_is_c(uint16_t fn)
{
    if (fn >= g_node_cnt) return false;
    return g_nodes[fn].is_c_shard != 0u;
}

static uint16_t fnode_top(uint16_t fn)
{
    if (fn >= g_node_cnt) return 0u;
    return g_nodes[fn].top_node_id;
}

static uint16_t fnode_leaf(uint16_t fn)
{
    if (fn >= g_node_cnt) return 0u;
    return g_nodes[fn].leaf_node_id;
}

static void add_edge(PcEdge* arr, uint32_t* cnt, uint8_t kind, uint8_t subop,
                     uint16_t def_fn, uint16_t decl_fn, uint16_t use_fn, uint32_t id)
{
    uint32_t n = *cnt;
    // Linear scan tail or full? Edge count for cross-shard coupling is small (hundreds to few thousand),
    // but let's guard cleanly with cap.
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        if (arr[i].kind == kind && arr[i].id == id && arr[i].def_fnode == def_fn &&
            arr[i].use_fnode == use_fn && arr[i].subop == subop)
        {
            arr[i].count += 1u;
            return;
        }
    }
    if (n < PC_EDGE_CAP)
    {
        arr[n] = (PcEdge){
            .kind = kind,
            .subop = subop,
            .def_fnode = def_fn,
            .decl_fnode = decl_fn,
            .use_fnode = use_fn,
            .id = id,
            .count = 1u,
        };
        *cnt = n + 1u;
    }
}

void wf_pc_init(const char* root_path, uint32_t root_bytes)
{
    if (!g_nodes)
    {
        g_nodes = (PcIncNode*)calloc(PC_MAX_NODES, sizeof(PcIncNode));
        g_mac_last_fnode = (uint16_t*)malloc(PC_MAX_IDENTS * sizeof(uint16_t));
        g_mac_last_op = (uint8_t*)calloc(PC_MAX_IDENTS, 1u);
        g_mac_in_h = (uint8_t*)calloc(PC_MAX_IDENTS, 1u);
        g_mac_c_live = (uint8_t*)calloc(PC_MAX_IDENTS, 1u);
        g_mac_h_fnode = (uint16_t*)malloc(PC_MAX_IDENTS * sizeof(uint16_t));
        g_ord_first_fnode = (uint16_t*)malloc(PC_MAX_IDENTS * sizeof(uint16_t));
        g_ord_def_fnode = (uint16_t*)malloc(PC_MAX_IDENTS * sizeof(uint16_t));
        g_ord_kind = (uint8_t*)calloc(PC_MAX_IDENTS, 1u);
        g_ord_decl_in_h = (uint8_t*)calloc(PC_MAX_IDENTS, 1u);
        g_ord_is_static = (uint8_t*)calloc(PC_MAX_IDENTS, 1u);
        g_ord_c_def_cnt = (uint16_t*)calloc(PC_MAX_IDENTS, sizeof(uint16_t));
        g_tag_decl_fnode = (uint16_t*)malloc(PC_MAX_IDENTS * sizeof(uint16_t));
        g_tag_decl_in_h = (uint8_t*)calloc(PC_MAX_IDENTS, 1u);
        g_enum_tag_fnode = (uint16_t*)malloc(PC_MAX_IDENTS * sizeof(uint16_t));
        g_enum_tag_in_h = (uint8_t*)calloc(PC_MAX_IDENTS, 1u);
        g_struct_def_fnode = (uint16_t*)malloc(PC_MAX_STRUCTS * sizeof(uint16_t));
        g_struct_def_in_h = (uint8_t*)calloc(PC_MAX_STRUCTS, 1u);
        g_struct_tid = (uint32_t*)calloc(PC_MAX_STRUCTS, sizeof(uint32_t));
        g_mac_edges = (PcEdge*)calloc(PC_EDGE_CAP, sizeof(PcEdge));
        g_sym_edges = (PcEdge*)calloc(PC_EDGE_CAP, sizeof(PcEdge));
        g_srefs = (PcStaticRef*)calloc(PC_SREF_CAP, sizeof(PcStaticRef));
    }
    memset(g_nodes, 0, PC_MAX_NODES * sizeof(PcIncNode));
    memset(g_mac_last_fnode, 0xFF, PC_MAX_IDENTS * sizeof(uint16_t));
    memset(g_mac_last_op, 0, PC_MAX_IDENTS);
    memset(g_mac_in_h, 0, PC_MAX_IDENTS);
    memset(g_mac_c_live, 0, PC_MAX_IDENTS);
    memset(g_mac_h_fnode, 0xFF, PC_MAX_IDENTS * sizeof(uint16_t));
    memset(g_ord_first_fnode, 0xFF, PC_MAX_IDENTS * sizeof(uint16_t));
    memset(g_ord_def_fnode, 0xFF, PC_MAX_IDENTS * sizeof(uint16_t));
    memset(g_ord_kind, 0, PC_MAX_IDENTS);
    memset(g_ord_decl_in_h, 0, PC_MAX_IDENTS);
    memset(g_ord_is_static, 0, PC_MAX_IDENTS);
    memset(g_ord_c_def_cnt, 0, PC_MAX_IDENTS * sizeof(uint16_t));
    memset(g_tag_decl_fnode, 0xFF, PC_MAX_IDENTS * sizeof(uint16_t));
    memset(g_tag_decl_in_h, 0, PC_MAX_IDENTS);
    memset(g_enum_tag_fnode, 0xFF, PC_MAX_IDENTS * sizeof(uint16_t));
    memset(g_enum_tag_in_h, 0, PC_MAX_IDENTS);
    memset(g_struct_def_fnode, 0xFF, PC_MAX_STRUCTS * sizeof(uint16_t));
    memset(g_struct_def_in_h, 0, PC_MAX_STRUCTS);
    memset(g_struct_tid, 0, PC_MAX_STRUCTS * sizeof(uint32_t));
    g_node_cnt = 1u;
    g_seq_cnt = 1u;
    g_seen_top_c = false;
    g_root_tail_fnode = 0xFFFFu;
    g_mac_edge_cnt = 0u;
    g_sym_edge_cnt = 0u;
    g_sref_cnt = 0u;
    g_cnt_h_defs = g_cnt_h_undefs = g_cnt_c_defs = g_cnt_c_undefs = 0u;
    g_cnt_c_local_clean = g_cnt_c_redef_h = g_cnt_c_undef_h = 0u;

    PcIncNode* r = &g_nodes[0];
    r->node_id = 0u;
    r->parent_id = -1;
    r->top_node_id = 0u;
    r->leaf_node_id = 0u;
    r->depth = 0u;
    r->seq = 0u;
    r->status = WF_PC_INC_ROOT;
    r->ext_kind = 0u;
    r->is_c_shard = 0u;
    r->raw_bytes = root_bytes;
    r->dir_idx = UINT32_MAX;
    snprintf(r->req_name, sizeof(r->req_name), "%s", root_path ? root_path : "<root>");
    snprintf(r->resolved_path, sizeof(r->resolved_path), "%s", root_path ? root_path : "<root>");
}

static uint16_t ensure_root_tail(void)
{
    if (g_root_tail_fnode == 0xFFFFu && g_node_cnt < PC_MAX_NODES)
    {
        uint16_t id = (uint16_t)g_node_cnt++;
        PcIncNode* n = &g_nodes[id];
        n->node_id = id;
        n->parent_id = 0;
        n->top_node_id = id;
        n->leaf_node_id = id;
        n->depth = 1u;
        n->seq = g_seq_cnt++;
        n->status = WF_PC_INC_ROOT_TAIL;
        n->ext_kind = 2u; // .c implementation tail
        n->is_c_shard = 1u;
        n->raw_bytes = 0u;
        n->dir_idx = UINT32_MAX;
        snprintf(n->req_name, sizeof(n->req_name), "<root_tail>");
        snprintf(n->resolved_path, sizeof(n->resolved_path), "%s#<tail>", g_nodes[0].resolved_path);
        g_root_tail_fnode = id;
    }
    return g_root_tail_fnode;
}

uint16_t wf_pc_active_fnode(const WfEngine* eng, bool is_code_or_dir)
{
    const uint32_t d = wf_pc_get_inc_depth(eng);
    if (d == 0u)
    {
        if (g_seen_top_c && is_code_or_dir)
        {
            return ensure_root_tail();
        }
        return 0u;
    }
    return wf_pc_get_inc_fnode(eng, d);
}

static uint16_t alloc_inc_node(uint16_t parent_fnode, uint32_t depth, uint8_t status,
                               const char* req_name, const char* resolved_path,
                               uint32_t raw_bytes, bool mapped_64k, uint32_t dir_idx,
                               uint32_t brace_depth)
{
    if (g_node_cnt >= PC_MAX_NODES) return parent_fnode;
    // Normalize parent: top-level includes always attach to node 0
    if (depth == 1u) parent_fnode = 0u;
    uint16_t id = (uint16_t)g_node_cnt++;
    PcIncNode* n = &g_nodes[id];
    n->node_id = id;
    n->parent_id = (int16_t)parent_fnode;
    n->depth = (uint16_t)depth;
    n->seq = g_seq_cnt++;
    n->status = status;
    n->ext_kind = classify_ext(resolved_path && resolved_path[0] ? resolved_path : req_name);
    n->mapped_64k = mapped_64k ? 1u : 0u;
    n->raw_bytes = raw_bytes;
    n->dir_idx = dir_idx;
    n->brace_depth = brace_depth;
    snprintf(n->req_name, sizeof(n->req_name), "%s", req_name ? req_name : "");
    snprintf(n->resolved_path, sizeof(n->resolved_path), "%s", resolved_path ? resolved_path : "");

    if (depth == 1u)
    {
        n->top_node_id = id;
        n->is_c_shard = (n->ext_kind == 2u || n->ext_kind == 3u) ? 1u : 0u;
        if (n->is_c_shard)
        {
            g_seen_top_c = true;
            n->leaf_node_id = id;
        }
        else
        {
            n->h_after_c = g_seen_top_c ? 1u : 0u;
            n->leaf_node_id = 0u;
        }
    }
    else
    {
        const PcIncNode* p = (parent_fnode < g_node_cnt) ? &g_nodes[parent_fnode] : &g_nodes[0];
        n->top_node_id = p->top_node_id;
        n->is_c_shard = p->is_c_shard;
        n->h_after_c = p->h_after_c;
        if (n->is_c_shard)
        {
            if (n->ext_kind == 2u && brace_depth == 0u)
            {
                n->leaf_node_id = id;
            }
            else
            {
                n->leaf_node_id = p->leaf_node_id;
            }
        }
        else
        {
            n->leaf_node_id = 0u;
        }
    }
    return id;
}

uint16_t wf_pc_on_include_enter(uint16_t parent_fnode, uint32_t depth, uint8_t status,
                                const char* req_name, const char* resolved_path,
                                uint32_t raw_bytes, bool mapped_64k, uint32_t dir_idx,
                                uint32_t brace_depth)
{
    return alloc_inc_node(parent_fnode, depth, status, req_name, resolved_path, raw_bytes, mapped_64k, dir_idx, brace_depth);
}

void wf_pc_on_include_skip(uint16_t parent_fnode, uint32_t depth, uint8_t status,
                           const char* req_name, const char* resolved_path,
                           uint32_t raw_bytes, uint32_t dir_idx, uint32_t brace_depth)
{
    (void)alloc_inc_node(parent_fnode, depth, status, req_name, resolved_path, raw_bytes, false, dir_idx, brace_depth);
}

void wf_pc_add_toks(uint16_t fnode, uint32_t lex_toks, uint32_t exp_toks)
{
    if (fnode < g_node_cnt)
    {
        g_nodes[fnode].lex_toks += lex_toks;
        g_nodes[fnode].exp_toks += exp_toks;
    }
}

void wf_pc_on_define(const WfEngine* eng, uint32_t id, uint16_t fnode)
{
    (void)eng;
    if (id == 0u || id >= PC_MAX_IDENTS) return;
    if (fnode == 0xFFFFu || !fnode_is_c(fnode))
    {
        g_cnt_h_defs += 1u;
        g_mac_in_h[id] = 1u;
        g_mac_h_fnode[id] = fnode;
        // If an interleaved .h group in lnk.c redefines/restores a macro, it is now owned by .h again
        g_mac_c_live[id] = 0u;
        g_mac_last_fnode[id] = fnode;
        g_mac_last_op[id] = 1u;
    }
    else
    {
        g_cnt_c_defs += 1u;
        if (g_mac_in_h[id])
        {
            g_cnt_c_redef_h += 1u;
            g_mac_last_op[id] = 3u; // REDEF_H
        }
        else
        {
            g_mac_last_op[id] = 1u; // DEF
        }
        g_mac_last_fnode[id] = fnode;
        g_mac_c_live[id] = 1u;
    }
}

void wf_pc_on_undef(const WfEngine* eng, uint32_t id, uint16_t fnode)
{
    (void)eng;
    if (id == 0u || id >= PC_MAX_IDENTS) return;
    if (fnode == 0xFFFFu || !fnode_is_c(fnode))
    {
        g_cnt_h_undefs += 1u;
        g_mac_in_h[id] = 0u;
        g_mac_c_live[id] = 0u;
        g_mac_last_fnode[id] = fnode;
        g_mac_last_op[id] = 2u;
    }
    else
    {
        g_cnt_c_undefs += 1u;
        if (g_mac_in_h[id])
        {
            g_cnt_c_undef_h += 1u;
            g_mac_last_fnode[id] = fnode;
            g_mac_last_op[id] = 4u; // UNDEF_H
            g_mac_c_live[id] = 1u;
        }
        else if (g_mac_c_live[id])
        {
            const uint16_t prev = g_mac_last_fnode[id];
            if (fnode_leaf(prev) == fnode_leaf(fnode))
            {
                g_cnt_c_local_clean += 1u;
            }
            else
            {
                // Shard B undef'd a macro defined by Shard A!
                add_edge(g_mac_edges, &g_mac_edge_cnt, 5u, g_mac_last_op[id], prev, prev, fnode, id);
            }
            g_mac_c_live[id] = 0u;
            g_mac_last_fnode[id] = fnode;
            g_mac_last_op[id] = 2u;
        }
    }
}

void wf_pc_on_mac_use(const WfEngine* eng, uint32_t id, uint16_t fnode, uint8_t use_kind)
{
    (void)eng;
    if (id == 0u || id >= PC_MAX_IDENTS || fnode >= g_node_cnt) return;
    if (!g_mac_c_live[id]) return;
    const uint16_t def_fn = g_mac_last_fnode[id];
    if (def_fn >= g_node_cnt || !fnode_is_c(def_fn)) return;
    // Cross-shard if leaf_shard differs OR use is a later .h group after .c!
    if (fnode_leaf(def_fn) != fnode_leaf(fnode) || !fnode_is_c(fnode))
    {
        add_edge(g_mac_edges, &g_mac_edge_cnt, use_kind, g_mac_last_op[id], def_fn, def_fn, fnode, id);
    }
}

void wf_pc_on_mac_test_name(const WfEngine* eng, const uint8_t* name, uint32_t len, uint16_t fnode, uint8_t use_kind)
{
    if (!name || len == 0u) return;
    const uint32_t id = wf_pc_lookup_ident_ro(eng, name, len);
    if (id != 0u)
    {
        wf_pc_on_mac_use(eng, id, fnode, use_kind);
    }
}

void wf_pc_check_undef_ident_tile(const WfEngine* eng, const uint8_t* kinds, const uint32_t* datas, uint32_t start, uint32_t end, uint16_t fnode)
{
    // WF_TOK_IDENT == 1u in c_wavefront_base.h
    for (uint32_t i = start; i < end; i += 1u)
    {
        if (kinds[i] == 1u)
        {
            const uint32_t id = datas[i];
            if (id < PC_MAX_IDENTS && g_mac_c_live[id] && g_mac_last_op[id] == 4u)
            {
                wf_pc_on_mac_use(eng, id, fnode, WF_PC_MUSE_UNDEF_IDENT);
            }
        }
    }
}

// Binding kinds mirror c_wavefront_base.h
#define PC_VAL_FAST_LOCAL 0x80u
#define PC_VAL_IMM        0x20u
#define PC_SYM_GDATA      3u
#define PC_SYM_GRODATA    4u
#define PC_SYM_GBSS       5u
#define PC_SYM_FUNC       6u
#define PC_SYM_TYPEDEF    7u
#define PC_SYM_ENUM_CONST 8u
#define PC_SYM_TLS        9u

static uint8_t classify_bind(uint64_t val)
{
    if (val == 0u) return 0u;
    if ((val & PC_VAL_FAST_LOCAL) != 0u)
    {
        if ((val & PC_VAL_IMM) != 0u) return 2u; // ENUM_CONST
        return 0u; // local reg/stack
    }
    const uint32_t sk = (uint32_t)(val & 0xfu);
    if (sk == PC_SYM_TYPEDEF) return 1u;
    if (sk == PC_SYM_ENUM_CONST) return 2u;
    if (sk == PC_SYM_FUNC) return 3u;
    if (sk == PC_SYM_GDATA || sk == PC_SYM_GRODATA || sk == PC_SYM_GBSS || sk == PC_SYM_TLS) return 4u;
    return 0u;
}

void wf_pc_on_set_bind(const WfEngine* eng, uint32_t id, uint64_t val, uint16_t fnode)
{
    (void)eng;
    if (id == 0u || id >= PC_MAX_IDENTS || fnode >= g_node_cnt) return;
    const uint8_t k = classify_bind(val);
    if (k == 0u) return;
    if (g_ord_first_fnode[id] == 0xFFFFu)
    {
        g_ord_first_fnode[id] = fnode;
        g_ord_kind[id] = k;
        g_ord_decl_in_h[id] = fnode_is_c(fnode) ? 0u : 1u;
    }
    else if (!fnode_is_c(fnode) && !g_ord_decl_in_h[id])
    {
        // Later .h redeclared it (e.g. lnk.c interleaved .h)
        g_ord_decl_in_h[id] = 1u;
    }
    if (k == 1u || k == 2u)
    {
        // Typedef and enum const are definitions immediately
        if (g_ord_def_fnode[id] == 0xFFFFu)
        {
            g_ord_def_fnode[id] = fnode;
        }
    }
}

void wf_pc_on_fn_def(const WfEngine* eng, uint32_t fn_id, bool is_static, uint16_t fnode)
{
    (void)eng;
    if (fn_id == 0u || fn_id >= PC_MAX_IDENTS || fnode >= g_node_cnt) return;
    if (g_ord_first_fnode[fn_id] == 0xFFFFu)
    {
        g_ord_first_fnode[fn_id] = fnode;
        g_ord_kind[fn_id] = 3u;
        g_ord_decl_in_h[fn_id] = fnode_is_c(fnode) ? 0u : 1u;
    }
    if (is_static) g_ord_is_static[fn_id] = 1u;
    if (g_ord_def_fnode[fn_id] != 0xFFFFu && fnode_is_c(g_ord_def_fnode[fn_id]) && fnode_is_c(fnode) &&
        fnode_leaf(g_ord_def_fnode[fn_id]) != fnode_leaf(fnode))
    {
        g_ord_c_def_cnt[fn_id] += 1u;
        add_edge(g_sym_edges, &g_sym_edge_cnt, SYM_E_DUP_DEF, is_static ? 1u : 0u, g_ord_def_fnode[fn_id], g_ord_first_fnode[fn_id], fnode, fn_id);
    }
    else
    {
        g_ord_def_fnode[fn_id] = fnode;
        if (fnode_is_c(fnode)) g_ord_c_def_cnt[fn_id] = 1u;
    }
}

void wf_pc_on_var_def(const WfEngine* eng, uint32_t var_id, bool is_static, uint16_t fnode)
{
    (void)eng;
    if (var_id == 0u || var_id >= PC_MAX_IDENTS || fnode >= g_node_cnt) return;
    if (g_ord_first_fnode[var_id] == 0xFFFFu)
    {
        g_ord_first_fnode[var_id] = fnode;
        g_ord_kind[var_id] = 4u;
        g_ord_decl_in_h[var_id] = fnode_is_c(fnode) ? 0u : 1u;
    }
    if (is_static) g_ord_is_static[var_id] = 1u;
    if (g_ord_def_fnode[var_id] != 0xFFFFu && fnode_is_c(g_ord_def_fnode[var_id]) && fnode_is_c(fnode) &&
        fnode_leaf(g_ord_def_fnode[var_id]) != fnode_leaf(fnode))
    {
        g_ord_c_def_cnt[var_id] += 1u;
        add_edge(g_sym_edges, &g_sym_edge_cnt, SYM_E_DUP_DEF, is_static ? 3u : 2u, g_ord_def_fnode[var_id], g_ord_first_fnode[var_id], fnode, var_id);
    }
    else if (g_ord_def_fnode[var_id] == 0xFFFFu)
    {
        g_ord_def_fnode[var_id] = fnode;
        if (fnode_is_c(fnode)) g_ord_c_def_cnt[var_id] = 1u;
    }
}

void wf_pc_on_set_tag(const WfEngine* eng, uint32_t tid, uint32_t val, uint16_t fnode)
{
    (void)eng;
    if (tid == 0u || tid >= PC_MAX_IDENTS || fnode >= g_node_cnt) return;
    if ((val & 0xC0000000u) != 0u)
    {
        // enum tag
        if (g_enum_tag_fnode[tid] == 0xFFFFu)
        {
            g_enum_tag_fnode[tid] = fnode;
            g_enum_tag_in_h[tid] = fnode_is_c(fnode) ? 0u : 1u;
        }
    }
    else if (val != 0u && val < PC_MAX_STRUCTS)
    {
        if (g_tag_decl_fnode[tid] == 0xFFFFu)
        {
            g_tag_decl_fnode[tid] = fnode;
            g_tag_decl_in_h[tid] = fnode_is_c(fnode) ? 0u : 1u;
        }
        if (g_struct_tid[val] == 0u) g_struct_tid[val] = tid;
    }
}

void wf_pc_on_struct_def(const WfEngine* eng, uint32_t sid, uint32_t tid, uint16_t fnode)
{
    (void)eng;
    if (sid == 0u || sid >= PC_MAX_STRUCTS || fnode >= g_node_cnt) return;
    if (tid != 0u && g_struct_tid[sid] == 0u) g_struct_tid[sid] = tid;
    if (g_struct_def_fnode[sid] == 0xFFFFu)
    {
        g_struct_def_fnode[sid] = fnode;
        g_struct_def_in_h[sid] = fnode_is_c(fnode) ? 0u : 1u;
    }
}

void wf_pc_on_bind_read(const WfEngine* eng, uint32_t id, uint64_t bv, uint16_t fnode)
{
    (void)eng;
    if (id == 0u || id >= PC_MAX_IDENTS || fnode >= g_node_cnt) return;
    const uint8_t k = classify_bind(bv);
    if (k == 0u) return;
    const uint16_t decl_fn = g_ord_first_fnode[id];
    if (decl_fn == 0xFFFFu || decl_fn >= g_node_cnt) return;
    if (!g_ord_decl_in_h[id] && fnode_is_c(decl_fn))
    {
        // Declared ONLY inside a .c shard (not in .h preamble!)
        if (fnode_leaf(decl_fn) != fnode_leaf(fnode) || !fnode_is_c(fnode))
        {
            uint8_t ek = 0u;
            if (k == 1u) ek = SYM_E_TYPEDEF;
            else if (k == 2u) ek = SYM_E_ENUM_CONST;
            else if (k == 3u) ek = SYM_E_FN_UNDECL_H;
            else if (k == 4u) ek = SYM_E_VAR_UNDECL_H;
            if (ek != 0u)
            {
                const uint16_t dfn = (g_ord_def_fnode[id] != 0xFFFFu) ? g_ord_def_fnode[id] : decl_fn;
                add_edge(g_sym_edges, &g_sym_edge_cnt, ek, g_ord_is_static[id], dfn, decl_fn, fnode, id);
            }
        }
    }
    else if ((k == 3u || k == 4u) && fnode_is_c(fnode))
    {
        // Declared in .h; record reference to resolve static link-time edges at EOF
        if (g_sref_cnt < PC_SREF_CAP)
        {
            g_srefs[g_sref_cnt++] = (PcStaticRef){ .id = id, .use_fnode = fnode, .is_fn = (k == 3u) ? 1u : 0u };
        }
    }
}

void wf_pc_on_tag_read(const WfEngine* eng, uint32_t tid, uint32_t val, uint16_t fnode)
{
    (void)eng;
    if (tid == 0u || tid >= PC_MAX_IDENTS || fnode >= g_node_cnt) return;
    if ((val & 0xC0000000u) != 0u)
    {
        const uint16_t dfn = g_enum_tag_fnode[tid];
        if (dfn != 0xFFFFu && !g_enum_tag_in_h[tid] && fnode_is_c(dfn) &&
            (fnode_leaf(dfn) != fnode_leaf(fnode) || !fnode_is_c(fnode)))
        {
            add_edge(g_sym_edges, &g_sym_edge_cnt, SYM_E_ENUM_TAG, 0u, dfn, dfn, fnode, tid);
        }
    }
    else if (val != 0u)
    {
        const uint16_t dfn = g_tag_decl_fnode[tid];
        if (dfn != 0xFFFFu && !g_tag_decl_in_h[tid] && fnode_is_c(dfn) &&
            (fnode_leaf(dfn) != fnode_leaf(fnode) || !fnode_is_c(fnode)))
        {
            add_edge(g_sym_edges, &g_sym_edge_cnt, SYM_E_TAG_DECL, 0u, dfn, dfn, fnode, tid);
        }
    }
}

void wf_pc_on_struct_use(const WfEngine* eng, uint32_t sid, uint16_t fnode)
{
    (void)eng;
    if (sid == 0u || sid >= PC_MAX_STRUCTS || fnode >= g_node_cnt) return;
    const uint16_t dfn = g_struct_def_fnode[sid];
    if (dfn != 0xFFFFu && !g_struct_def_in_h[sid] && fnode_is_c(dfn) &&
        (fnode_leaf(dfn) != fnode_leaf(fnode) || !fnode_is_c(fnode)))
    {
        const uint32_t tid = g_struct_tid[sid];
        add_edge(g_sym_edges, &g_sym_edge_cnt, SYM_E_STRUCT_DEF, 0u, dfn, dfn, fnode, tid != 0u ? tid : sid);
    }
}

static const char* status_name(uint8_t s)
{
    switch (s)
    {
        case WF_PC_INC_ROOT:       return "ROOT";
        case WF_PC_INC_ROOT_TAIL:  return "ROOT_TAIL";
        case WF_PC_INC_ENTERED:    return "ENTERED";
        case WF_PC_INC_REINC:      return "REINC";
        case WF_PC_INC_SKIP_ONCE:  return "SKIP_ONCE";
        case WF_PC_INC_SKIP_GUARD: return "SKIP_GUARD";
        default:                   return "OTHER";
    }
}

static const char* ext_name(uint8_t e)
{
    switch (e)
    {
        case 0u: return "root";
        case 1u: return "h";
        case 2u: return "c";
        case 3u: return "inc";
        default: return "other";
    }
}

static const char* mac_op_name(uint8_t op)
{
    switch (op)
    {
        case 1u: return "DEF";
        case 2u: return "UNDEF";
        case 3u: return "REDEF_H";
        case 4u: return "UNDEF_H";
        default: return "NONE";
    }
}

static const char* mac_use_name(uint8_t k)
{
    switch (k)
    {
        case WF_PC_MUSE_EXPAND:      return "EXPAND";
        case WF_PC_MUSE_IFDEF:       return "IFDEF";
        case WF_PC_MUSE_IF_EVAL:     return "IF_EVAL";
        case WF_PC_MUSE_UNDEF_IDENT: return "UNDEF_IDENT";
        case 5u:                     return "CROSS_UNDEF";
        default:                     return "OTHER";
    }
}

static const char* sym_edge_name(uint8_t k)
{
    switch (k)
    {
        case SYM_E_TYPEDEF:       return "TYPEDEF";
        case SYM_E_ENUM_CONST:    return "ENUM_CONST";
        case SYM_E_TAG_DECL:      return "TAG_DECL";
        case SYM_E_STRUCT_DEF:    return "STRUCT_DEF";
        case SYM_E_ENUM_TAG:      return "ENUM_TAG";
        case SYM_E_FN_UNDECL_H:   return "FN_UNDECL_H";
        case SYM_E_VAR_UNDECL_H:  return "VAR_UNDECL_H";
        case SYM_E_FN_STATIC_LK:  return "FN_STATIC_LINK";
        case SYM_E_VAR_STATIC_LK: return "VAR_STATIC_LINK";
        case SYM_E_DUP_DEF:       return "DUP_DEF";
        default:                  return "OTHER";
    }
}

void wf_pc_dump(const WfEngine* eng)
{
    const char* prefix = getenv("WF_CENSUS_OUT_PREFIX");
    if (!prefix || !prefix[0]) return;

    // Resolve static link-time edges at EOF using ELF binding + def_fnode
    for (uint32_t i = 0u; i < g_sref_cnt; i += 1u)
    {
        const PcStaticRef r = g_srefs[i];
        const uint16_t dfn = g_ord_def_fnode[r.id];
        if (dfn == 0xFFFFu || !fnode_is_c(dfn)) continue;
        if (fnode_leaf(dfn) == fnode_leaf(r.use_fnode)) continue;
        uint8_t bind = 0u;
        uint16_t shndx = 0u;
        bool is_loc = (g_ord_is_static[r.id] != 0u);
        if (wf_pc_get_sym_elf(eng, r.id, &bind, &shndx))
        {
            if (bind == 0u && shndx != 0u) is_loc = true; // STB_LOCAL == 0
        }
        if (is_loc)
        {
            add_edge(g_sym_edges, &g_sym_edge_cnt,
                     r.is_fn ? SYM_E_FN_STATIC_LK : SYM_E_VAR_STATIC_LK,
                     1u, dfn, g_ord_first_fnode[r.id], r.use_fnode, r.id);
        }
    }

    char path[1024];

    // 1. inc_tree.tsv
    snprintf(path, sizeof(path), "%s_inc_tree.tsv", prefix);
    FILE* f = fopen(path, "w");
    if (f)
    {
        fprintf(f, "node_id\tparent_id\tdepth\tseq\tstatus\text\ttop_node\tleaf_node\tis_c_shard\th_after_c\tmapped_64k\traw_bytes\tdir_idx\tbrace_depth\tlex_toks\texp_toks\treq_name\tresolved_path\n");
        for (uint32_t i = 0u; i < g_node_cnt; i += 1u)
        {
            const PcIncNode* n = &g_nodes[i];
            fprintf(f, "%u\t%d\t%u\t%u\t%s\t%s\t%u\t%u\t%u\t%u\t%u\t%u\t%d\t%u\t%llu\t%llu\t%s\t%s\n",
                    n->node_id, n->parent_id, n->depth, n->seq, status_name(n->status), ext_name(n->ext_kind),
                    n->top_node_id, n->leaf_node_id, n->is_c_shard, n->h_after_c, n->mapped_64k,
                    n->raw_bytes, (int32_t)n->dir_idx, n->brace_depth,
                    (unsigned long long)n->lex_toks, (unsigned long long)n->exp_toks,
                    n->req_name, n->resolved_path);
        }
        fclose(f);
    }

    // 2. macro_edges.tsv
    snprintf(path, sizeof(path), "%s_macro_edges.tsv", prefix);
    f = fopen(path, "w");
    if (f)
    {
        fprintf(f, "use_kind\tmut_op\tcross_top\tcross_leaf\tuse_is_h\tname\tdef_fnode\tdef_top\tdef_leaf\tdef_path\tuse_fnode\tuse_top\tuse_leaf\tuse_path\tcount\n");
        for (uint32_t i = 0u; i < g_mac_edge_cnt; i += 1u)
        {
            const PcEdge* e = &g_mac_edges[i];
            uint32_t nlen = 0u;
            const char* nm = wf_pc_ident_str(eng, e->id, &nlen);
            const uint16_t dt = fnode_top(e->def_fnode), ut = fnode_top(e->use_fnode);
            const uint16_t dl = fnode_leaf(e->def_fnode), ul = fnode_leaf(e->use_fnode);
            const int cross_top = (dt != ut) ? 1 : 0;
            const int cross_leaf = (dl != ul) ? 1 : 0;
            const int use_is_h = fnode_is_c(e->use_fnode) ? 0 : 1;
            fprintf(f, "%s\t%s\t%d\t%d\t%d\t%.*s\t%u\t%u\t%u\t%s\t%u\t%u\t%u\t%s\t%u\n",
                    mac_use_name(e->kind), mac_op_name(e->subop), cross_top, cross_leaf, use_is_h,
                    (int)nlen, nm ? nm : "<anon>",
                    e->def_fnode, dt, dl, g_nodes[e->def_fnode].resolved_path,
                    e->use_fnode, ut, ul, g_nodes[e->use_fnode].resolved_path, e->count);
        }
        fclose(f);
    }

    // 3. sym_edges.tsv
    snprintf(path, sizeof(path), "%s_sym_edges.tsv", prefix);
    f = fopen(path, "w");
    if (f)
    {
        fprintf(f, "kind\tis_static\tcross_top\tcross_leaf\tuse_is_h\tname\tdecl_fnode\tdef_fnode\tdef_top\tdef_leaf\tdef_path\tuse_fnode\tuse_top\tuse_leaf\tuse_path\tcount\n");
        for (uint32_t i = 0u; i < g_sym_edge_cnt; i += 1u)
        {
            const PcEdge* e = &g_sym_edges[i];
            uint32_t nlen = 0u;
            const char* nm = (e->id < PC_MAX_IDENTS) ? wf_pc_ident_str(eng, e->id, &nlen) : NULL;
            const uint16_t dt = fnode_top(e->def_fnode), ut = fnode_top(e->use_fnode);
            const uint16_t dl = fnode_leaf(e->def_fnode), ul = fnode_leaf(e->use_fnode);
            const int cross_top = (dt != ut) ? 1 : 0;
            const int cross_leaf = (dl != ul) ? 1 : 0;
            const int use_is_h = fnode_is_c(e->use_fnode) ? 0 : 1;
            fprintf(f, "%s\t%u\t%d\t%d\t%d\t%.*s\t%u\t%u\t%u\t%u\t%s\t%u\t%u\t%u\t%s\t%u\n",
                    sym_edge_name(e->kind), e->subop, cross_top, cross_leaf, use_is_h,
                    (int)nlen, nm ? nm : "<anon>",
                    e->decl_fnode, e->def_fnode, dt, dl, g_nodes[e->def_fnode].resolved_path,
                    e->use_fnode, ut, ul, g_nodes[e->use_fnode].resolved_path, e->count);
        }
        fclose(f);
    }

    // 4. summary.txt
    snprintf(path, sizeof(path), "%s_summary.txt", prefix);
    f = fopen(path, "w");
    if (f)
    {
        uint32_t live_c_macros = 0u;
        uint32_t c_only_typedefs = 0u, c_only_enums = 0u, c_only_fns = 0u, c_only_vars = 0u;
        uint32_t c_only_tags = 0u, c_only_structs = 0u;
        for (uint32_t id = 1u; id < PC_MAX_IDENTS; id += 1u)
        {
            if (g_mac_c_live[id]) live_c_macros += 1u;
            if (g_ord_first_fnode[id] != 0xFFFFu && !g_ord_decl_in_h[id] && fnode_is_c(g_ord_first_fnode[id]))
            {
                if (g_ord_kind[id] == 1u) c_only_typedefs += 1u;
                else if (g_ord_kind[id] == 2u) c_only_enums += 1u;
                else if (g_ord_kind[id] == 3u) c_only_fns += 1u;
                else if (g_ord_kind[id] == 4u) c_only_vars += 1u;
            }
            if (g_tag_decl_fnode[id] != 0xFFFFu && !g_tag_decl_in_h[id] && fnode_is_c(g_tag_decl_fnode[id])) c_only_tags += 1u;
        }
        for (uint32_t sid = 1u; sid < PC_MAX_STRUCTS; sid += 1u)
        {
            if (g_struct_def_fnode[sid] != 0xFFFFu && !g_struct_def_in_h[sid] && fnode_is_c(g_struct_def_fnode[sid])) c_only_structs += 1u;
        }
        fprintf(f, "nodes=%u\n", g_node_cnt);
        fprintf(f, "macros_h_defs=%llu macros_h_undefs=%llu macros_c_defs=%llu macros_c_undefs=%llu macros_c_local_clean=%llu macros_c_redef_h=%llu macros_c_undef_h=%llu macros_c_live_eof=%u\n",
                (unsigned long long)g_cnt_h_defs, (unsigned long long)g_cnt_h_undefs,
                (unsigned long long)g_cnt_c_defs, (unsigned long long)g_cnt_c_undefs,
                (unsigned long long)g_cnt_c_local_clean, (unsigned long long)g_cnt_c_redef_h,
                (unsigned long long)g_cnt_c_undef_h, live_c_macros);
        fprintf(f, "c_only_decls: typedefs=%u enum_consts=%u tags=%u struct_defs=%u funcs=%u vars=%u\n",
                c_only_typedefs, c_only_enums, c_only_tags, c_only_structs, c_only_fns, c_only_vars);
        fprintf(f, "macro_edges=%u sym_edges=%u static_refs_scanned=%u\n", g_mac_edge_cnt, g_sym_edge_cnt, g_sref_cnt);
        fclose(f);
    }
}
