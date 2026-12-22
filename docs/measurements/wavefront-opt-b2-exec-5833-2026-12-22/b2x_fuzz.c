// Random functions through B2, each judged twice (#5833): by B2's checker (wf_opt_b2_test --verify's) and by running its
// machine operations beside the IR. From a buster checkout:
//   clang -std=c17 -O2 -march=native -fno-strict-aliasing -Wno-unused-function -Isrc -Itools/wavefront b2x_fuzz.c -lm -o b2x_fuzz
//   ./b2x_fuzz SEED ROUNDS      # 500 functions a round
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <buster/compiler/c_wavefront_opt_ir_text.c>
#include "wf_opt_b2_exec.c"

static void fuzz_helpers(B2xGen* g)
{
    b2x_put(g, "global @buf bss align 64 size 256\nglobal @mid data align 64 size 256 = hex \"");
    for (int i = 0; i < 256; i++)
    {
        b2x_put(g, "%02x", (i * 29 + 3) & 255);
    }
    b2x_put(g, "\"\nfn @h_ints(i64, i64, i64, i64, i64, i64, i64, i64, i64) -> i64 [auto] {\nbb0:\n");
    for (uint32_t k = 0; k < 9; k++)
    {
        b2x_put(g, "  %%%u:i64 = param %u\n", k, k);
    }
    b2x_put(g, "  %%20:i64 = iconst 31\n  %%30:i64 = add %%0, %%20\n");
    for (uint32_t k = 1; k < 9; k++)
    {
        b2x_put(g, "  %%%u:i64 = mul %%%u, %%20\n  %%%u:i64 = add %%%u, %%%u\n", 50 + k, 29 + k, 30 + k, 50 + k, k);
    }
    b2x_put(g, "  ret %%38\n}\n");
}

int main(int argc, char** argv)
{
    const uint32_t seed = argc > 1 ? (uint32_t)atoi(argv[1]) : 1u;
    const uint32_t rounds = argc > 2 ? (uint32_t)atoi(argv[2]) : 1u;
    uint64_t table[2][B2X_VERDICTS] = { { 0 } };
    uint64_t runs = 0;
    int rc = 0;
    for (uint32_t r = 0; r < rounds; r++)
    {
        B2xSuite* const s = (B2xSuite*)calloc(1, sizeof(*s));
        char err[256];
        s->gen.text = (char*)malloc(BUSTER_B2X_TEXT_CAP);
        s->gen.cases = (B2xCase*)calloc(BUSTER_B2X_CASE_CAP, sizeof(B2xCase));
        fuzz_helpers(&s->gen);
        for (uint32_t n = 0; n < 500; n++)
        {
            b2x_gen_random(&s->gen, seed * 1000000u + r * 500u + n);
        }
        if (s->gen.failed || !wf_opt_mod_init_ex(&s->mod, 512u << 20, 16384u, 16384u, 65536u, 1u << 20, 1u << 20, 1024u) ||
            !wf_opt_parse_ir(s->gen.text, s->gen.used, &s->mod, err, sizeof(err)))
        {
            printf("cannot generate\n");
            return 2;
        }
        (void)b2x_compile(&s->code, &s->mod);
        wf_interp_open(&s->fresh, &s->mod, 0u, &s->fresh_res);
        s->globals = s->fresh.obj_count;
        b2x_open(&s->pair, &s->mod, &s->code, BUSTER_B2X_STEPS);
        for (uint32_t i = 0; i < s->gen.count; i++)
        {
            const enum B2xVerdict v = b2x_run_case(s, &s->gen.cases[i], BUSTER_B2X_RUN_CAP, NULL, &runs);
            const bool rejects = b2x_checker_rejects(s, s->mod.syms[b2x_symbol(s, s->gen.cases[i].name)].func_idx);
            table[rejects ? 1 : 0][v] += 1;
            if (!rejects && v != B2X_MATCH)
            {
                printf("accepted, but %s %s: %s\n", s->gen.cases[i].name, b2x_verdict_names[v], s->pair.why);
                rc = 1;
            }
        }
        b2x_suite_close(s);
        free(s);
    }
    printf("checker accepts: %llu match, %llu do not; checker rejects or B2 gives up: %llu match, %llu differ, %llu not compiled; %llu runs\n",
           (unsigned long long)table[0][B2X_MATCH], (unsigned long long)(table[0][B2X_MISMATCH] + table[0][B2X_REFUSED] + table[0][B2X_IR_STOPPED] + table[0][B2X_GIVEN_UP]),
           (unsigned long long)table[1][B2X_MATCH], (unsigned long long)table[1][B2X_MISMATCH], (unsigned long long)table[1][B2X_GIVEN_UP], (unsigned long long)runs);
    return rc;
}
