// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Instrument a disposable compiler source file. Each compilation has its own stderr log.
// Identity within a TU is (name_id, lazy token offset, token length).
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

int main(int argc, char** argv)
{
    const char* const source = argc == 2 ? argv[1] : "";
    const bool body = strcmp(source, "b1_sink.c") == 0;
    const bool fallback = strcmp(source, "capture.c") == 0;
    const bool call = strcmp(source, "lower.c") == 0;
    const bool expand = strcmp(source, "lower_always_inline.c") == 0;
    const char* const needle = call ? "wf_parse_fn_params_cold(eng, base, rp_pos + 2u, lp.ret_type, &pr);" :
                                expand ? "wf_parse_fn_params_cold(eng, base, rp + 2u, ret, &pr);" :
                                         "wf_parse_fn_params_cold(eng, 1u, bpos, fn->wf_ret_ty, &pr);";
    const char* const args = call ? "name_id, lp.tok_off, lp.tok_len" :
                              expand ? "d->name_id, d->param_off, list" : "fn->name_id, fn->param_off, plen";
    const char reader = call ? 'P' : body ? 'S' : fallback ? 'F' : 'A';
    char line[8192];
    unsigned sites = 0u;
    while (fgets(line, sizeof(line), stdin) != NULL)
    {
        fputs(line, stdout);
        if (strstr(line, needle) != NULL)
        {
            printf("    fprintf(stderr, \"wf_list %c %%u %%u %%u\\n\", %s);\n", reader, args);
            sites += 1u;
        }
    }
    fprintf(stderr, "%s: %u\n", source, sites);
    const bool ok = (call || body || fallback || expand) && sites <= 1u && (!call || sites == 1u);
    return ok && !ferror(stdin) && !ferror(stdout) ? 0 : 1;
}
