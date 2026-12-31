// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Account for the initial reservation in wf_opt_init_cold on either revision.
// Compare totals against the immediate sizes in each uninstrumented assembly.
#define main embedded_opt_test
#include "opt.c"
#undef main

static size_t used;

static void row(const char *name, size_t cap, size_t entry)
{
    size_t bytes = (cap * entry + 4095u) & ~(size_t)4095u;
    used += bytes;
    printf("%s\t%zu\t%zu\t%zu\t%zu\n", name, cap, entry, bytes, used);
}

int main(void)
{
    printf("part\tcapacity\tentry_bytes\treserved_bytes\tend_offset\n");
    row("tokens", BUSTER_WF_OPT_TOK_CAP_DEFAULT, 5u);
    row("functions", BUSTER_WF_MAX_IDENTS, sizeof(WfOptFnDesc));
    row("parameters", BUSTER_WF_OPT_MAX_PARAMS, (PARENT ? 3u : 2u) * sizeof(uint32_t));
#if PARENT
    row("parameter_notes", 0u, 0u);
#else
    row("parameter_notes", BUSTER_WF_OPT_MAX_PARAMS, sizeof(WfParamNote));
#endif
    row("line_spans", BUSTER_WF_OPT_MAX_LINE_SPANS, sizeof(WfOptLineSpan));
    row("name_log", BUSTER_WF_OPT_MAX_NAME_LOG, sizeof(WfOptNameLog));
    row("name_is", BUSTER_WF_MAX_IDENTS + 1u, 1u);
    row("struct_from", BUSTER_WF_MAX_STRUCTS, sizeof(uint32_t));
    row("fallback_refs", BUSTER_WF_OPT_MAX_FALLBACK_REFS, sizeof(uint32_t));
    row("types", BUSTER_WF_OPT_MAX_TYPES, sizeof(WfOptType));
    row("type_hash", BUSTER_WF_OPT_TYPE_HASH_CAP, sizeof(uint32_t));
    row("signatures", BUSTER_WF_OPT_MAX_FN_SIGS, sizeof(WfOptFnSig));
#if PARENT
    row("signature_params", BUSTER_WF_OPT_MAX_SIG_PARAMS, sizeof(WfOptTypeId));
    row("attributes", BUSTER_WF_OPT_MAX_ATTRS, sizeof(WfOptDeclAttr));
    row("strings", BUSTER_WF_OPT_MAX_STR_POOL, 1u);
#else
    row("signature_params", BUSTER_WF_OPT_MAX_SIG_PARAMS, sizeof(WfOptParamQual));
    row("attributes", BUSTER_WF_OPT_MAX_ATTRS, sizeof(WfDeclAttr));
    row("strings", 0u, 0u);
#endif
    row("ident_meta", BUSTER_WF_MAX_IDENTS, sizeof(WfOptIdentMeta));
    row("struct_meta", BUSTER_WF_MAX_STRUCTS, sizeof(WfOptStructMeta));
    row("field_meta", 262144u, sizeof(WfOptFieldMeta));
    row("dirty_idents", BUSTER_WF_MAX_IDENTS, sizeof(uint32_t));
    row("dirty_structs", BUSTER_WF_MAX_STRUCTS, sizeof(uint32_t));
    row("dirty_fields", 262144u, sizeof(uint32_t));
    row("symbol_seen", BUSTER_WF_MAX_SYMS, sizeof(uint32_t));
#if PARENT
    row("pending_heads", BUSTER_WF_MAX_IDENTS, sizeof(uint32_t));
    row("pending_decls", BUSTER_WF_OPT_MAX_PENDING_DECLS, sizeof(WfOptPendingDecl));
    row("projection_steps", 0u, 0u);
#else
    row("pending_heads", 0u, 0u);
    row("pending_decls", 0u, 0u);
    row("projection_steps", BUSTER_WF_OPT_MAX_TYPES, sizeof(WfOptTypeStep));
#endif
    row("alignment", 1u, 2097152u);
    return 0;
}
