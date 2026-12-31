# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Apply only to src/buster/compiler/lower_c17.c in the candidate tree.
/attr->target_id = wf_attr_str_arg_cold(eng, next + 1u, limit);/i\
            const uint32_t prior = eng->ident_count;
/attr->target_id = wf_attr_str_arg_cold(eng, next + 1u, limit);/a\
            if (eng->ident_count != prior)\
                fprintf(stderr, "target_record %u %u %u %u %.*s\\n", wf_opt_stored_functions(eng), prior, eng->ident_count, attr->target_id, (int)eng->ident_str_len[attr->target_id], (const char*)wf_ident_ptr(eng, attr->target_id));
