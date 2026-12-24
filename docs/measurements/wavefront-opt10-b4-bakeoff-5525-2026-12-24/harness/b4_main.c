// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Bake-Off B4 (#5525 Opt-10.2) driver: builds as separate arm binaries (-DB4_ARM=1|2|3) over the frozen
// three-part corpus (WFO0, WFENC1, WFEVEX1) with encode-relax, encode-only, setup-only modes, per-func
// and whole-unit granularities, optional ELF64 ET_REL output for wf_opt_corpus_test --compare, and timing.

#define _GNU_SOURCE

#ifndef B4_ARM
#define B4_ARM 1
#endif

#if B4_ARM == 1
#include "b4_arm1.c"
typedef B4Arm1Work B4Work;
#define b4_work_init b4_arm1_work_init
#define b4_work_free b4_arm1_work_free
#define b4_encode b4_arm1_encode
#elif B4_ARM == 2
#include "b4_arm2.c"
typedef B4Arm2Work B4Work;
#define b4_work_init b4_arm2_work_init
#define b4_work_free b4_arm2_work_free
#define b4_encode b4_arm2_encode
#elif B4_ARM == 3
#include "b4_arm3.c"
typedef B4Arm3Work B4Work;
#define b4_work_init b4_arm3_work_init
#define b4_work_free b4_arm3_work_free
#define b4_encode b4_arm3_encode
#else
#error "B4_ARM must be 1, 2, or 3"
#endif

static void b4_usage(void)
{
    fprintf(stderr,
            "usage: b4_arm%d (--part1 WFO0 | --part2 WFENC1 | --part3 WFEVEX1)\n"
            "               [--mode encode-relax|encode-only|setup-only]\n"
            "               [--granularity func|unit] [--iters N] [--repeat R]\n"
            "               [--out OBJ.o] [--quiet]\n",
            B4_ARM);
}

int main(int argc, char** argv)
{
    int exit_code = 1;
    uint32_t part = 0u;
    const char* input_path = NULL;
    const char* out_path = NULL;
    const char* ref_elf_path = NULL;
    const char* mode_str = "encode-relax";
    const char* gran_str = NULL;
    uint32_t iters = 1u;
    uint32_t repeat = 1u;
    bool quiet = false;
    bool args_ok = true;

    for (int i = 1; i < argc && args_ok; i += 1)
    {
        if (strcmp(argv[i], "--part1") == 0 && i + 1 < argc)
        {
            part = 1u;
            input_path = argv[++i];
        }
        else if (strcmp(argv[i], "--part2") == 0 && i + 1 < argc)
        {
            part = 2u;
            input_path = argv[++i];
        }
        else if (strcmp(argv[i], "--part3") == 0 && i + 1 < argc)
        {
            part = 3u;
            input_path = argv[++i];
        }
        else if (strcmp(argv[i], "--mode") == 0 && i + 1 < argc)
        {
            mode_str = argv[++i];
        }
        else if (strcmp(argv[i], "--granularity") == 0 && i + 1 < argc)
        {
            gran_str = argv[++i];
        }
        else if (strcmp(argv[i], "--iters") == 0 && i + 1 < argc)
        {
            iters = (uint32_t)strtoul(argv[++i], NULL, 10);
        }
        else if (strcmp(argv[i], "--repeat") == 0 && i + 1 < argc)
        {
            repeat = (uint32_t)strtoul(argv[++i], NULL, 10);
        }
        else if (strcmp(argv[i], "--out") == 0 && i + 1 < argc)
        {
            out_path = argv[++i];
        }
        else if (strcmp(argv[i], "--ref-elf") == 0 && i + 1 < argc)
        {
            ref_elf_path = argv[++i];
        }
        else if (strcmp(argv[i], "--quiet") == 0)
        {
            quiet = true;
        }
        else
        {
            args_ok = false;
        }
    }

    const bool mode_relax = strcmp(mode_str, "encode-relax") == 0;
    const bool mode_only = strcmp(mode_str, "encode-only") == 0;
    const bool mode_setup = strcmp(mode_str, "setup-only") == 0;
    if (!args_ok || part == 0u || input_path == NULL || (!mode_relax && !mode_only && !mode_setup) || iters == 0u)
    {
        b4_usage();
    }
    else
    {
        if (gran_str == NULL)
        {
            gran_str = (part == 2u) ? "func" : "unit";
        }
        const bool per_func = (part == 2u) && strcmp(gran_str, "func") == 0;

        const uint64_t t0 = b4_now_ns();
        B4Unit u;
        bool loaded = false;
        if (part == 1u)
        {
            loaded = b4_load_part1(input_path, &u);
        }
        else if (part == 2u)
        {
            loaded = b4_load_part2(input_path, per_func, &u);
        }
        else
        {
            loaded = b4_load_part3(input_path, repeat, &u);
        }

        if (loaded)
        {
            // Determine max per-job instruction capacity
            uint32_t max_job_insns = u.insn_count;
            if (per_func)
            {
                max_job_insns = 0u;
                for (uint32_t f = 0u; f < u.func_count; f += 1u)
                {
                    if (u.funcs[f].insn_count > max_job_insns)
                    {
                        max_job_insns = u.funcs[f].insn_count;
                    }
                }
            }

            uint32_t* table_first = (uint32_t*)calloc((size_t)u.table_count + 1u, sizeof(uint32_t));
            for (uint32_t t = 0u; t < u.table_count; t += 1u)
            {
                table_first[t] = u.tables[t].entry_first;
            }

            const uint32_t out_cap = u.insn_count * 16u + 4096u;
            const uint32_t reloc_cap = u.insn_count + 1024u;
            uint8_t* const out_buf = (uint8_t*)b4_alloc_aligned(out_cap);
            B4Reloc* const reloc_buf = (B4Reloc*)b4_alloc_aligned((size_t)reloc_cap * sizeof(B4Reloc));
            uint32_t* const label_off = (uint32_t*)b4_alloc_aligned(((size_t)u.label_count + 64u) * sizeof(uint32_t));
            uint32_t* const fn_starts = (uint32_t*)calloc((size_t)u.func_count + 1u, sizeof(uint32_t));
            uint32_t* const fn_sizes = (uint32_t*)calloc((size_t)u.func_count + 1u, sizeof(uint32_t));
            uint32_t* const fn_ops = (uint32_t*)calloc(((size_t)u.func_count * 2u) + 2u, sizeof(uint32_t));
            uint32_t* const fn_offs = (uint32_t*)calloc(((size_t)u.func_count * 2u) + 2u, sizeof(uint32_t));
            B4Work work;
            const bool alloc_ok = table_first != NULL && out_buf != NULL && reloc_buf != NULL && label_off != NULL &&
                                  fn_starts != NULL && fn_sizes != NULL && fn_ops != NULL && fn_offs != NULL &&
                                  b4_work_init(&work, max_job_insns + 64u);
            if (alloc_ok)
            {
                // Prepare function boundary op array for whole-unit ELF output (outside timed encode loop)
                for (uint32_t f = 0u; f < u.func_count; f += 1u)
                {
                    fn_ops[2u * f] = u.funcs[f].insn_first;
                    fn_ops[2u * f + 1u] = u.funcs[f].insn_first + u.funcs[f].insn_count;
                }
                // Pre-fault output and work buffers identically across all arms & modes so cycles:k measures only encoder
                memset(out_buf, 0, out_cap);
                memset(reloc_buf, 0, (size_t)reloc_cap * sizeof(B4Reloc));
                memset(label_off, 0, ((size_t)u.label_count + 64u) * sizeof(uint32_t));

                const uint64_t t1 = b4_now_ns();
                uint64_t t2 = t1;
                uint32_t total_bytes = 0u;
                uint32_t total_relocs = 0u;
                uint32_t total_branches = 0u;
                uint32_t total_long = 0u;
                uint32_t total_rounds = 0u;
                uint32_t total_side = 0u;
                uint32_t total_overflows = 0u;
                bool enc_ok = true;

                if (!mode_setup)
                {
                    for (uint32_t it = 0u; it < iters && enc_ok; it += 1u)
                    {
                        const bool last_iter = (it + 1u == iters);
                        const bool need_fn_off = last_iter && out_path != NULL;
                        total_bytes = 0u;
                        total_relocs = 0u;
                        total_branches = 0u;
                        total_long = 0u;
                        total_rounds = 0u;
                        total_side = 0u;
                        total_overflows = 0u;

                        if (per_func)
                        {
                            for (uint32_t f = 0u; f < u.func_count && enc_ok; f += 1u)
                            {
                                const B4Func fn = u.funcs[f];
                                const uint32_t text_at = total_bytes;
                                const B4Job job = {
                                    .insns = u.insns + fn.insn_first,
                                    .insn_count = fn.insn_count,
                                    .label_op = u.label_op + fn.label_first,
                                    .label_count = fn.label_count,
                                    .label_off = label_off + fn.label_first,
                                    .out = out_buf + text_at,
                                    .out_cap = out_cap - text_at,
                                    .text_base = text_at,
                                    .relocs = reloc_buf + total_relocs,
                                    .reloc_cap = reloc_cap - total_relocs,
                                    .table_entry_first = table_first,
                                    .table_count = u.table_count,
                                    .rodata_sym_idx = B4_SYM_RODATA,
                                    .isa_mask = u.isa_mask,
                                    .relax = mode_relax,
                                };
                                const B4Result r = b4_encode(&job, &work);
                                if (r.status != 0u)
                                {
                                    fprintf(stderr, "b4_arm%d: encode error status=%u func=%u op=%u\n", B4_ARM, r.status, f, r.fail_op);
                                    enc_ok = false;
                                }
                                else
                                {
                                    // Convert per-function label_off to section-relative for .rodata jump tables
                                    if (need_fn_off && fn.label_count != 0u)
                                    {
                                        for (uint32_t l = 0u; l < fn.label_count; l += 1u)
                                        {
                                            label_off[fn.label_first + l] += text_at;
                                        }
                                    }
                                    fn_starts[f] = text_at;
                                    fn_sizes[f] = r.bytes;
                                    total_bytes += r.bytes;
                                    total_relocs += r.reloc_count;
                                    total_branches += r.branch_count;
                                    total_long += r.long_branches;
                                    total_rounds += r.relax_rounds;
                                    total_overflows += r.lane_overflows;
#if B4_ARM == 2
                                    total_side += work.side_used;
#endif
                                }
                            }
                        }
                        else
                        {
                            const B4Job job = {
                                .insns = u.insns,
                                .insn_count = u.insn_count,
                                .label_op = u.label_op,
                                .label_count = u.label_count,
                                .label_off = u.label_count != 0u ? label_off : NULL,
                                .out = out_buf,
                                .out_cap = out_cap,
                                .text_base = 0u,
                                .relocs = reloc_buf,
                                .reloc_cap = reloc_cap,
                                .table_entry_first = table_first,
                                .table_count = u.table_count,
                                .rodata_sym_idx = B4_SYM_RODATA,
                                .fn_op = need_fn_off ? fn_ops : NULL,
                                .fn_off = need_fn_off ? fn_offs : NULL,
                                .fn_off_count = need_fn_off ? u.func_count * 2u : 0u,
                                .isa_mask = u.isa_mask,
                                .relax = mode_relax,
                            };
                            const B4Result r = b4_encode(&job, &work);
                            if (r.status != 0u)
                            {
                                fprintf(stderr, "b4_arm%d: encode error status=%u op=%u\n", B4_ARM, r.status, r.fail_op);
                                enc_ok = false;
                            }
                            else
                            {
                                total_bytes = r.bytes;
                                total_relocs = r.reloc_count;
                                total_branches = r.branch_count;
                                total_long = r.long_branches;
                                total_rounds = r.relax_rounds;
                                total_overflows = r.lane_overflows;
#if B4_ARM == 2
                                total_side = work.side_used;
#endif
                                if (need_fn_off)
                                {
                                    for (uint32_t f = 0u; f < u.func_count; f += 1u)
                                    {
                                        fn_starts[f] = fn_offs[2u * f];
                                        fn_sizes[f] = fn_offs[2u * f + 1u] - fn_offs[2u * f];
                                    }
                                }
                            }
                        }
                    }
                    t2 = b4_now_ns();
                }

                if (enc_ok)
                {
                    bool wrote_ok = true;
                    if (out_path != NULL && !mode_setup)
                    {
                        if (ref_elf_path != NULL)
                        {
                            wrote_ok = b4_write_elf_transplant(out_path, ref_elf_path, &u, out_buf, total_bytes,
                                                               reloc_buf, total_relocs, fn_starts, fn_sizes);
                        }
                        else
                        {
                            wrote_ok = b4_write_elf(out_path, &u, out_buf, total_bytes, reloc_buf, total_relocs,
                                                    fn_starts, fn_sizes, label_off);
                        }
                        if (!wrote_ok)
                        {
                            fprintf(stderr, "b4_arm%d: failed to write ELF '%s'\n", B4_ARM, out_path);
                        }
                    }
                    if (wrote_ok)
                    {
                        if (!quiet)
                        {
                            printf("arm=%d part=%u mode=%s gran=%s iters=%u insns=%u orig_mops=%u funcs=%u bytes=%u "
                                   "relocs=%u branches=%u long_br=%u rounds=%u side_batches=%u overflows=%u "
                                   "ns_setup=%llu ns_enc=%llu\n",
                                   B4_ARM, part, mode_str, gran_str, iters, u.insn_count, u.orig_mop_count, u.func_count,
                                   total_bytes, total_relocs, total_branches, total_long, total_rounds, total_side,
                                   total_overflows, (unsigned long long)(t1 - t0), (unsigned long long)(t2 - t1));
                        }
                        exit_code = 0;
                    }
                }
            }
            b4_work_free(&work);
            free(table_first);
            free(out_buf);
            free(reloc_buf);
            free(label_off);
            free(fn_starts);
            free(fn_sizes);
            free(fn_ops);
            free(fn_offs);
            b4_unit_free(&u);
        }
    }
    return exit_code;
}
