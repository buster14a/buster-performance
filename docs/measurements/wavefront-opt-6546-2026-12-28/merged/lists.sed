# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Apply only to the four disposable compiler files listed in METHOD.md.
/wf_parse_fn_params_cold(eng, base, rp_pos + 2u, lp.ret_type, \&pr);/a\
                fprintf(stderr, "wf_list P %u %u %u\\n", name_id, lp.tok_off, lp.tok_len);
/wf_read_kept_list_cold(eng, name_id, base, rp_pos + 2u, lp.ret_type, \&pr);/a\
                fprintf(stderr, "wf_list K %u %u %u\\n", name_id, lp.tok_off, lp.tok_len);
/wf_read_kept_list_cold(eng, d->name_id, base, rp + 2u, ret, \&pr);/a\
            fprintf(stderr, "wf_list A %u %u %u\\n", d->name_id, d->param_off, list);
/wf_read_kept_list_cold(eng, d->name_id, p_start, p_limit, d->ret_ty, \&pr);/a\
            fprintf(stderr, "wf_list I %u %u %u\\n", d->name_id, d->param_off, plen);
/wf_read_kept_list_cold(eng, fn->name_id, 1u, bpos, fn->wf_ret_ty, \&pr);/a\
    fprintf(stderr, "wf_list B %u %u %u\\n", fn->name_id, fn->param_off, plen);
