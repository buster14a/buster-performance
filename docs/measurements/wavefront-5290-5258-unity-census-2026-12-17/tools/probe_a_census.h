#ifndef PROBE_A_CENSUS_H
#define PROBE_A_CENSUS_H
#include <stdint.h>
#include <stdbool.h>

typedef struct WfEngine WfEngine;

void wf_pc_init(const char* root_path, uint32_t root_bytes);
uint16_t wf_pc_on_include_enter(uint16_t parent_fnode, uint32_t depth, uint8_t status,
                                const char* req_name, const char* resolved_path,
                                uint32_t raw_bytes, bool mapped_64k, uint32_t dir_idx,
                                uint32_t brace_depth);
void wf_pc_on_include_skip(uint16_t parent_fnode, uint32_t depth, uint8_t status,
                           const char* req_name, const char* resolved_path,
                           uint32_t raw_bytes, uint32_t dir_idx, uint32_t brace_depth);
uint16_t wf_pc_active_fnode(const WfEngine* eng, bool is_code_or_dir);
void wf_pc_add_toks(uint16_t fnode, uint32_t lex_toks, uint32_t exp_toks);

// Macro hooks
void wf_pc_on_define(const WfEngine* eng, uint32_t id, uint16_t fnode);
void wf_pc_on_undef(const WfEngine* eng, uint32_t id, uint16_t fnode);
void wf_pc_on_mac_use(const WfEngine* eng, uint32_t id, uint16_t fnode, uint8_t use_kind);
void wf_pc_on_mac_test_name(const WfEngine* eng, const uint8_t* name, uint32_t len, uint16_t fnode, uint8_t use_kind);
void wf_pc_check_undef_ident_tile(const WfEngine* eng, const uint8_t* kinds, const uint32_t* datas, uint32_t start, uint32_t end, uint16_t fnode);

// C declaration / definition / read hooks
void wf_pc_on_set_bind(const WfEngine* eng, uint32_t id, uint64_t val, uint16_t fnode);
void wf_pc_on_fn_def(const WfEngine* eng, uint32_t fn_id, bool is_static, uint16_t fnode);
void wf_pc_on_var_def(const WfEngine* eng, uint32_t var_id, bool is_static, uint16_t fnode);
void wf_pc_on_set_tag(const WfEngine* eng, uint32_t tid, uint32_t val, uint16_t fnode);
void wf_pc_on_struct_def(const WfEngine* eng, uint32_t sid, uint32_t tid, uint16_t fnode);
void wf_pc_on_bind_read(const WfEngine* eng, uint32_t id, uint64_t bv, uint16_t fnode);
void wf_pc_on_tag_read(const WfEngine* eng, uint32_t tid, uint32_t val, uint16_t fnode);
void wf_pc_on_struct_use(const WfEngine* eng, uint32_t sid, uint16_t fnode);

void wf_pc_dump(const WfEngine* eng);

// Status codes for include events
#define WF_PC_INC_ROOT       0u
#define WF_PC_INC_ROOT_TAIL  1u
#define WF_PC_INC_ENTERED    2u
#define WF_PC_INC_REINC      3u
#define WF_PC_INC_SKIP_ONCE  4u
#define WF_PC_INC_SKIP_GUARD 5u

// Macro use kinds
#define WF_PC_MUSE_EXPAND      1u
#define WF_PC_MUSE_IFDEF       2u
#define WF_PC_MUSE_IF_EVAL     3u
#define WF_PC_MUSE_UNDEF_IDENT 4u

#endif
