// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Diagnose a difference between two of the released kit's .live streams.
// Compare ordered columns first. Also recover their permutation and test each bit.
#define main b2_runner_main
#include <tests/compiler/opt/b2.c>
#undef main

static bool equal_part(FILE* a, FILE* b, size_t n)
{
    char x[8192];
    char y[8192];
    bool ok = true;
    while (n && ok)
    {
        const size_t k = n > sizeof(x) ? sizeof(x) : n;
        ok = fread(x, 1, k, a) == k && fread(y, 1, k, b) == k && memcmp(x, y, k) == 0;
        n -= k;
    }
    return ok;
}

static bool check_rows(FILE* file, const WfOptB2FuncOut* out, unsigned fn, size_t* diffs)
{
    const size_t n = out->live_in_xbb_count;
    const size_t w = out->live_in_stride_u64;
    uint32_t* const inverse = malloc(out->val_count * sizeof(uint32_t));
    uint32_t* const to = malloc(n * sizeof(uint32_t));
    uint64_t* const row = malloc(w * sizeof(uint64_t));
    bool ok = inverse && to && row;
    size_t mismatch = 0;
    for (size_t i = 0; i < out->val_count && ok; i += 1)
    {
        inverse[i] = UINT32_MAX;
    }
    for (size_t i = 0; i < n && ok; i += 1)
    {
        const uint32_t v = out->live_in_xbb_val[i];
        ok = v < out->val_count && inverse[v] == UINT32_MAX;
        if (ok)
        {
            inverse[v] = (uint32_t)i;
        }
    }
    for (size_t i = 0; i < n && ok; i += 1)
    {
        uint32_t v;
        ok = fread(&v, 4, 1, file) == 1 && v < out->val_count && inverse[v] != UINT32_MAX;
        if (ok)
        {
            to[i] = inverse[v];
            inverse[v] = UINT32_MAX;
            if (i != to[i] && mismatch++ == 0)
            {
                printf("fn %u first slot %zu expected %u observed %u\n", fn, i, out->live_in_xbb_val[i], v);
            }
        }
    }
    for (size_t r = 0; r < out->rpo_count && ok; r += 1)
    {
        uint32_t b;
        ok = fread(&b, 4, 1, file) == 1 && b == out->rpo_order[r] && fread(row, 8, w, file) == w;
        for (size_t i = 0; i < n && ok; i += 1)
        {
            const size_t k = to[i];
            ok = ((row[i/64] >> (i%64)) & 1u) == ((out->live_in_bits[b*w + k/64] >> (k%64)) & 1u);
        }
    }
    if (mismatch)
    {
        *diffs += 1;
        printf("fn %u %zu of %zu slots reordered, %u blocks, equal by value %d\n", fn, mismatch, n, out->rpo_count, ok);
    }
    free(inverse);
    free(to);
    free(row);
    return ok;
}

int main(int argc, char** argv)
{
    size_t bytes = 0u;
    char why[256] = "load failed";
    uint8_t* buf = argc == 4 ? b2_read_file(argv[1], &bytes) : NULL;
    WfOptModule mod = { 0 };
    WfOptSoAModule smod = { 0 };
    WfOptB2Work work = { 0 };
    const size_t cap = 512u * 1024u * 1024u;
    const bool ready = buf && wf_opt_mod_init_ex(&mod, cap, 65536u, 16384u, 131072u, 4u * 1024u * 1024u, 32u * 1024u * 1024u, 131072u)
                       && wf_opt_load_bin(buf, bytes, &mod, why, sizeof(why)) && wf_b2_soa_build_from_mod(&mod, &smod, cap)
                       && wf_b2_work_init(&work, cap);
    FILE* const a = ready ? fopen(argv[2], "rb") : NULL;
    FILE* const b = ready ? fopen(argv[3], "rb") : NULL;
    bool ok = a && b;
    size_t diffs = 0;
    size_t baseline = 0;
    for (uint32_t i = 0u; i < smod.func_count && ok; i += 1u)
    {
        const WfOptSoAFunc* const sf = &smod.funcs[i];
        WfOptB2FuncOut out;
        WfB2SoaCtx ctx;
        wf_b2_work_reset_fn(&work);
        ok = wf_b2_soa_live_dce(&work, sf, i, &out, &ctx)
            && equal_part(a, b, 20u + ((out.val_count + 63u) / 64u) * 8u + sf->base_fn->home_write_count + sf->val_count * 4u);
        if (ok && out.live_in_xbb_count)
        {
            ok = check_rows(a, &out, i, &baseline) && check_rows(b, &out, i, &diffs);
        }
        if (!ok)
        {
            fprintf(stderr, "other discrepancy at %u\n", i);
        }
    }
    ok = ok && !baseline && fgetc(a) == EOF && fgetc(b) == EOF && !ferror(a) && !ferror(b);
    printf("%s %zu of %u functions have permutations\n", ok ? "OK" : "FAIL", diffs, smod.func_count);
    return !ok;
}
