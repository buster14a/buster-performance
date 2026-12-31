# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Run under GNU sed on both otherwise unmodified snapshots.
s/wf_opt_name_changes(WfEngine\* eng, uint32_t id)/wf_opt_name_changes(WfEngine* eng, uint32_t id, const char* from)/
s/wf_opt_log_name_cold(WfEngine\* eng, uint32_t id)/wf_opt_log_name_cold(WfEngine* eng, uint32_t id, const char* from)/
s/wf_opt_name_changes(eng, \([a-z_]*\));/wf_opt_name_changes(eng, \1, __func__);/
/static inline void wf_opt_name_changes(/,/^}/s/wf_opt_log_name_cold(eng, id);/wf_opt_log_name_cold(eng, id, from);/
s/wf_opt_log_name_cold(eng, id);/wf_opt_log_name_cold(eng, id, __func__);/
/s->name_count += 1u;/i\
        fprintf(stderr, "recorded %s %u %u %u %u %.*s\\n", from, s->name_count, wf_bind_sym_kind(eng->binds[id]), s->fn_count, id, (int)eng->ident_str_len[id], (const char*)wf_ident_ptr(eng, id));
/Finalize capture telemetry stats/a\
        fprintf(stderr, "front %u %u %u %u\\n", eng->lazy_tok_used, s->name_count, s->param_used, s->fn_count);
