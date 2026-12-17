#ifndef PROBE_A_TIMING_H
#define PROBE_A_TIMING_H
#include <stdint.h>
#include <stdbool.h>

typedef struct WfEngine WfEngine;

void wf_pt_mark_proc_start(const char* const* envp);
uint64_t wf_pt_get_proc_start(void);
bool wf_pt_has_out(void);
void wf_pt_init(const char* root_path, uint32_t root_bytes);
bool wf_pt_needs_brace_depth(uint16_t parent_shard, uint32_t depth, const char* resolved_path);
uint16_t wf_pt_on_include_enter(uint16_t parent_shard, uint32_t depth,
                                const char* resolved_path, uint32_t raw_bytes,
                                uint32_t brace_depth);
uint16_t wf_pt_active_shard(const WfEngine* eng, bool is_code);

void wf_pt_add_open_read(uint16_t shard, uint64_t tsc);
void wf_pt_add_lex_pure(uint16_t shard, uint64_t tsc, uint32_t raw_toks);
void wf_pt_add_intern(uint16_t shard, uint64_t tsc);
void wf_pt_add_pp(uint16_t shard, uint64_t tsc, uint32_t exp_toks);
void wf_pt_add_struct(uint16_t shard, uint64_t tsc);
void wf_pt_add_file_scope(uint16_t shard, uint64_t tsc);
void wf_pt_add_func_body(uint16_t shard, uint64_t tsc, bool deferred, uint32_t mops);
void wf_pt_add_encode(uint16_t shard, uint64_t tsc, bool deferred);
void wf_pt_add_unity_pop(uint64_t tsc);
void wf_pt_set_defer_ovh(uint64_t tsc);
void wf_pt_set_elf_write(uint64_t tsc);
void wf_pt_set_init_tsc(uint64_t tsc);
void wf_pt_set_total_tsc(uint64_t tsc);

void wf_pt_note_open(void);
void wf_pt_note_read(uint32_t bytes);
void wf_pt_note_mmap(uint32_t bytes);
void wf_pt_note_vfs_hit(void);
void wf_pt_note_hdr_hit(void);

void wf_pt_dump_fd(uint32_t rep_counter);

#endif
